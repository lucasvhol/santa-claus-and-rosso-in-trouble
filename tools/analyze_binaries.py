"""Static PE, RTTI, version, debug, and string analysis for Santa Claus in Trouble (HD)."""

from __future__ import annotations

import datetime
import json
import re
import struct
from pathlib import Path
from typing import Any

import pefile

TARGET_BINARIES = [
    "SantaClausInTrouble.exe",
    "shaderMagic.dll",
    "PhysX_32.dll",
    "PhysXCommon_32.dll",
    "PhysXCooking_32.dll",
    "PhysXFoundation_32.dll",
    "PhysXDevice.dll",
    "fmod.dll",
    "fmodstudio.dll",
    "steam_api.dll",
]


def extract_version_info(pe: pefile.PE) -> dict[str, str]:
    """Extract VS_VERSION_INFO StringFileInfo entries."""
    info: dict[str, str] = {}
    if not hasattr(pe, "FileInfo"):
        return info
    for fi_list in pe.FileInfo:
        for entry in fi_list:
            if hasattr(entry, "StringTable"):
                for st in entry.StringTable:
                    for k, v in st.entries.items():
                        key = k.decode("utf-8", errors="replace") if isinstance(k, bytes) else str(k)
                        val = v.decode("utf-8", errors="replace") if isinstance(v, bytes) else str(v)
                        info[key] = val
    return info


def extract_debug_info(pe: pefile.PE) -> list[dict[str, Any]]:
    """Extract CodeView / PDB debug directory entries."""
    entries: list[dict[str, Any]] = []
    if not hasattr(pe, "DIRECTORY_ENTRY_DEBUG"):
        return entries
    for dbg in pe.DIRECTORY_ENTRY_DEBUG:
        item: dict[str, Any] = {
            "type": pefile.DEBUG_TYPE.get(dbg.struct.Type, str(dbg.struct.Type)),
            "timestamp": dbg.struct.TimeDateStamp,
        }
        if dbg.entry is not None and hasattr(dbg.entry, "PdbFileName"):
            pdb = dbg.entry.PdbFileName
            if isinstance(pdb, bytes):
                pdb = pdb.rstrip(b"\x00").decode("utf-8", errors="replace")
            item["pdb_path"] = pdb
            if hasattr(dbg.entry, "Age"):
                item["age"] = dbg.entry.Age
        entries.append(item)
    return entries


def extract_rich_header(pe: pefile.PE) -> list[dict[str, int]]:
    """Extract MSVC Rich header compiler/linker build IDs."""
    rich = pe.parse_rich_header()
    if not rich or "values" not in rich:
        return []
    values = rich["values"]
    records: list[dict[str, int]] = []
    for i in range(0, len(values), 2):
        comp_id = values[i]
        count = values[i + 1]
        prod_id = (comp_id >> 16) & 0xFFFF
        build_num = comp_id & 0xFFFF
        records.append({"prod_id": prod_id, "build": build_num, "count": count})
    return records


def extract_imports(pe: pefile.PE) -> dict[str, list[str]]:
    """Extract imported DLLs and their imported function names/ordinals."""
    imports: dict[str, list[str]] = {}
    if not hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
        return imports
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        dll_name = entry.dll.decode("ascii", errors="replace")
        funcs: list[str] = []
        for imp in entry.imports:
            if imp.name:
                funcs.append(imp.name.decode("ascii", errors="replace"))
            else:
                funcs.append(f"ordinal:{imp.ordinal}")
        imports[dll_name] = funcs
    return imports


def extract_exports(pe: pefile.PE) -> list[dict[str, Any]]:
    """Extract exported symbols."""
    exports: list[dict[str, Any]] = []
    if not hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
        return exports
    for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        name = sym.name.decode("ascii", errors="replace") if sym.name else None
        exports.append(
            {
                "ordinal": sym.ordinal,
                "name": name,
                "rva": hex(sym.address),
            }
        )
    return exports


def extract_strings_and_rtti(data: bytes) -> dict[str, Any]:
    """Scan binary for ASCII/UTF-16 strings and MSVC RTTI class names."""
    ascii_strings = [m.group(0).decode("ascii", errors="replace") for m in re.finditer(rb"[\x20-\x7e]{4,}", data)]
    utf16_strings = [
        m.group(0).decode("utf-16le", errors="replace")
        for m in re.finditer(rb"(?:[\x20-\x7e]\x00){4,}", data)
    ]

    rtti_classes = sorted(set(s for s in ascii_strings if s.startswith(".?AV") or s.startswith(".?AU")))

    source_paths = sorted(
        set(
            s
            for s in ascii_strings
            if (".cpp" in s.lower() or ".c" in s.lower() or ".h" in s.lower() or "c:\\" in s.lower() or "d:\\" in s.lower())
            and len(s) < 260
        )
    )

    interesting_keywords = (
        "fps",
        "vsync",
        "vsynch",
        "pak",
        "config",
        "fullscreen",
        "window",
        "borderless",
        "fov",
        "camera",
        "physx",
        "fmod",
        "steam",
        "d3d",
        "shader",
        "assert",
        "error",
        "warn",
        "debug",
        "command",
        "arg",
        "save",
        "checkpoint",
        "present",
        "santa",
        "level",
        "xinput",
        "dinput",
        "joy",
        "leaderboard",
        "achieve",
        "useroptions",
        "gsdj",
        "oudj",
        "pkbe",
    )
    categorized: dict[str, list[str]] = {k: [] for k in interesting_keywords}
    for s in ascii_strings:
        low = s.lower()
        for k in interesting_keywords:
            if k in low and len(categorized[k]) < 150:
                categorized[k].append(s)

    return {
        "ascii_count": len(ascii_strings),
        "utf16_count": len(utf16_strings),
        "rtti_classes": rtti_classes,
        "source_paths": source_paths[:200],
        "categorized_strings": categorized,
        "utf16_sample": [s for s in utf16_strings if len(s) >= 5][:200],
    }


def analyze_binary(path: Path) -> dict[str, Any]:
    """Perform full static metadata extraction on a single PE binary."""
    raw = path.read_bytes()
    pe = pefile.PE(data=raw)
    ts = pe.FILE_HEADER.TimeDateStamp
    ts_iso = datetime.datetime.fromtimestamp(ts, tz=datetime.timezone.utc).isoformat()

    result = {
        "filename": path.name,
        "size": len(raw),
        "timestamp_unix": ts,
        "timestamp_utc": ts_iso,
        "machine": hex(pe.FILE_HEADER.Machine),
        "linker_version": f"{pe.OPTIONAL_HEADER.MajorLinkerVersion}.{pe.OPTIONAL_HEADER.MinorLinkerVersion}",
        "image_base": hex(pe.OPTIONAL_HEADER.ImageBase),
        "entry_point_rva": hex(pe.OPTIONAL_HEADER.AddressOfEntryPoint),
        "dll_characteristics": hex(pe.OPTIONAL_HEADER.DllCharacteristics),
        "version_info": extract_version_info(pe),
        "debug_info": extract_debug_info(pe),
        "rich_header": extract_rich_header(pe),
        "imports": extract_imports(pe),
        "exports": extract_exports(pe),
    }
    pe.close()
    return result


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    game_dir = repo_root.parent
    out_bin_dir = repo_root / "research" / "binaries"
    out_reports_dir = repo_root / "reports"
    out_bin_dir.mkdir(parents=True, exist_ok=True)
    out_reports_dir.mkdir(parents=True, exist_ok=True)

    all_imports: dict[str, Any] = {}
    all_meta: dict[str, Any] = {}

    for name in TARGET_BINARIES:
        fpath = game_dir / name
        if not fpath.is_file():
            continue
        meta = analyze_binary(fpath)
        all_meta[name] = meta
        all_imports[name] = meta["imports"]

    (out_reports_dir / "binary-imports.json").write_text(
        json.dumps(all_imports, indent=2), encoding="utf-8"
    )
    (out_bin_dir / "binary-metadata.json").write_text(
        json.dumps(all_meta, indent=2), encoding="utf-8"
    )

    for primary in ("SantaClausInTrouble.exe", "shaderMagic.dll"):
        fpath = game_dir / primary
        if fpath.is_file():
            strings_info = extract_strings_and_rtti(fpath.read_bytes())
            (out_bin_dir / f"{primary}.strings.json").write_text(
                json.dumps(strings_info, indent=2), encoding="utf-8"
            )
            print(
                f"{primary}: {strings_info['ascii_count']} ASCII, "
                f"{strings_info['utf16_count']} UTF-16, "
                f"{len(strings_info['rtti_classes'])} RTTI classes, "
                f"{len(all_meta[primary]['exports'])} exports"
            )

    print("Static binary analysis complete.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
