"""Capstone + pefile static cross-reference and disassembly probe for SantaClausInTrouble.exe."""

from __future__ import annotations

import json
import struct
from pathlib import Path
from typing import Any

import capstone
import pefile


def rva_to_va(image_base: int, rva: int) -> int:
    return image_base + rva


def find_string_vas(pe: pefile.PE, raw: bytes, targets: list[str]) -> dict[str, list[int]]:
    """Find virtual addresses of exact ASCII strings in PE sections."""
    image_base = pe.OPTIONAL_HEADER.ImageBase
    results: dict[str, list[int]] = {t: [] for t in targets}
    for t in targets:
        needle = t.encode("ascii") + b"\x00"
        start = 0
        while True:
            idx = raw.find(needle, start)
            if idx == -1:
                break
            try:
                rva = pe.get_rva_from_offset(idx)
                results[t].append(image_base + rva)
            except pefile.PEFormatError:
                pass
            start = idx + 1
    return results


def find_push_imm32_xrefs(pe: pefile.PE, raw: bytes, target_va: int) -> list[int]:
    """Find x86 `push imm32` (0x68 <imm32>) or `mov reg, imm32` references to target_va."""
    text_sec = next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".text")
    text_start = text_sec.PointerToRawData
    text_end = text_start + text_sec.SizeOfRawData
    text_bytes = raw[text_start:text_end]
    image_base = pe.OPTIONAL_HEADER.ImageBase

    packed = struct.pack("<I", target_va)
    xrefs: list[int] = []
    pos = 0
    while True:
        idx = text_bytes.find(packed, pos)
        if idx == -1:
            break
        # Check if preceded by 0x68 (push imm32) or 0xb8..0xbf (mov r32, imm32) or 0xc7 (mov [mem], imm32)
        if idx > 0 and text_bytes[idx - 1] in (0x68, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF):
            rva = text_sec.VirtualAddress + (idx - 1)
            xrefs.append(image_base + rva)
        pos = idx + 1
    return xrefs


def find_iat_slots(pe: pefile.PE, func_names: set[str]) -> dict[str, int]:
    """Map imported function names to their IAT virtual addresses."""
    slots: dict[str, int] = {}
    if not hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
        return slots
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        for imp in entry.imports:
            if imp.name:
                name = imp.name.decode("ascii", errors="replace")
                if name in func_names:
                    slots[name] = imp.address
    return slots


def find_call_mem_xrefs(pe: pefile.PE, raw: bytes, iat_va: int) -> list[int]:
    """Find `call dword ptr [iat_va]` (FF 15 <imm32>) or `jmp dword ptr [iat_va]` (FF 25 <imm32>)."""
    text_sec = next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".text")
    text_bytes = raw[text_sec.PointerToRawData : text_sec.PointerToRawData + text_sec.SizeOfRawData]
    image_base = pe.OPTIONAL_HEADER.ImageBase

    xrefs: list[int] = []
    for opcode in (b"\xff\x15", b"\xff\x25"):
        pattern = opcode + struct.pack("<I", iat_va)
        pos = 0
        while True:
            idx = text_bytes.find(pattern, pos)
            if idx == -1:
                break
            xrefs.append(image_base + text_sec.VirtualAddress + idx)
            pos = idx + 1
    return xrefs


def disasm_window(pe: pefile.PE, raw: bytes, center_va: int, before: int = 48, after: int = 96) -> list[str]:
    """Disassemble x86-32 instructions around center_va."""
    image_base = pe.OPTIONAL_HEADER.ImageBase
    start_va = max(image_base, center_va - before)
    start_rva = start_va - image_base
    off = pe.get_offset_from_rva(start_rva)
    chunk = raw[off : off + before + after]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    lines: list[str] = []
    for insn in md.disasm(chunk, start_va):
        marker = " <--" if insn.address == center_va else ""
        lines.append(f"0x{insn.address:08x}: {insn.mnemonic} {insn.op_str}{marker}")
    return lines


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    exe_path = repo_root.parent / "SantaClausInTrouble.exe"
    raw = exe_path.read_bytes()
    pe = pefile.PE(data=raw)

    target_strings = [
        "use_pakfile",
        "force_dev_mode",
        "wait_vsynch",
        "fullscreen",
        "CameraFOV",
        "Fullscreen parameter: %dx%d px / %dHz",
        "savegame%4.4d.bin",
        "useroptions.bin",
        "CPak: could not open pak file for caching",
        "JumpGroundContactReleaseTime",
    ]
    str_vas = find_string_vas(pe, raw, target_strings)

    iat_targets = {
        "Direct3DCreate9",
        "QueryPerformanceCounter",
        "QueryPerformanceFrequency",
        "Sleep",
        "timeGetTime",
        "GetCommandLineA",
        "GetCommandLineW",
        "SteamAPI_Init",
        "SteamAPI_RunCallbacks",
    }
    iat_slots = find_iat_slots(pe, iat_targets)

    report: dict[str, Any] = {
        "image_base": hex(pe.OPTIONAL_HEADER.ImageBase),
        "string_xrefs": {},
        "iat_xrefs": {},
    }

    for s, vas in str_vas.items():
        all_xrefs: list[dict[str, Any]] = []
        for va in vas:
            refs = find_push_imm32_xrefs(pe, raw, va)
            for r in refs[:5]:
                all_xrefs.append({"string_va": hex(va), "ref_va": hex(r)})
        report["string_xrefs"][s] = all_xrefs
        print(f"String '{s}': {len(vas)} VAs, {len(all_xrefs)} xrefs")

    for name, slot in sorted(iat_slots.items()):
        refs = find_call_mem_xrefs(pe, raw, slot)
        report["iat_xrefs"][name] = {
            "iat_va": hex(slot),
            "count": len(refs),
            "refs": [hex(r) for r in refs[:15]],
        }
        print(f"IAT '{name}' ({hex(slot)}): {len(refs)} call/jmp xrefs")

    # Also check float constants 150.0f (0x43160000), 1/150 (0x3bda740e), 0.00666667 (0x3bda740e),
    # and double 1/150 (0x3f7b4e81b4e81b4f) in .rdata
    rdata_sec = next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".rdata")
    rdata = raw[rdata_sec.PointerToRawData : rdata_sec.PointerToRawData + rdata_sec.SizeOfRawData]
    image_base = pe.OPTIONAL_HEADER.ImageBase
    const_hits: dict[str, list[str]] = {}
    for label, pattern in [
        ("float_150.0", struct.pack("<f", 150.0)),
        ("float_1_over_150", struct.pack("<f", 1.0 / 150.0)),
        ("double_1_over_150", struct.pack("<d", 1.0 / 150.0)),
        ("float_6.66667ms", struct.pack("<f", 1000.0 / 150.0)),
        ("double_150.0", struct.pack("<d", 150.0)),
    ]:
        hits = []
        pos = 0
        while True:
            idx = rdata.find(pattern, pos)
            if idx == -1:
                break
            va = image_base + rdata_sec.VirtualAddress + idx
            hits.append(hex(va))
            pos = idx + 1
        const_hits[label] = hits[:10]
    report["timing_constants_in_rdata"] = const_hits
    print("Timing constants in .rdata:", const_hits)

    # Disassemble around Direct3DCreate9 and GetCommandLineA/W
    samples: dict[str, list[str]] = {}
    for fn in ("Direct3DCreate9", "GetCommandLineA", "GetCommandLineW", "SteamAPI_Init"):
        if fn in iat_slots:
            refs = find_call_mem_xrefs(pe, raw, iat_slots[fn])
            if refs:
                samples[fn] = disasm_window(pe, raw, refs[0], before=32, after=64)
    report["disasm_samples"] = samples

    out_path = repo_root / "research" / "binaries" / "disasm-probes.json"
    out_path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"Saved -> {out_path}")
    pe.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
