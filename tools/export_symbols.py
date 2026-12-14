"""Generate reports/engine-symbols.json from RTTI classes and corroborated static probes."""

from __future__ import annotations

import json
import re
from collections import defaultdict
from pathlib import Path
from typing import Any


def parse_rtti_namespace(mangled: str) -> tuple[str, str]:
    """Extract namespace and class name from MSVC mangled RTTI descriptor (.?AV...@@)."""
    core = mangled
    if core.startswith(".?AV") or core.startswith(".?AU"):
        core = core[4:]
    if core.endswith("@@"):
        core = core[:-2]
    parts = core.split("@")
    if len(parts) >= 2 and parts[-1]:
        return parts[-1], "::".join(reversed(parts))
    return "global", parts[0] if parts else mangled


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    exe_strings = json.loads(
        (repo_root / "research" / "binaries" / "SantaClausInTrouble.exe.strings.json").read_text(encoding="utf-8")
    )
    sm_strings = json.loads(
        (repo_root / "research" / "binaries" / "shaderMagic.dll.strings.json").read_text(encoding="utf-8")
    )

    by_ns: dict[str, list[str]] = defaultdict(list)
    for cls in exe_strings["rtti_classes"]:
        ns, readable = parse_rtti_namespace(cls)
        by_ns[ns].append(readable)

    sm_classes = [parse_rtti_namespace(c)[1] for c in sm_strings["rtti_classes"]]

    output: dict[str, Any] = {
        "binary": "SantaClausInTrouble.exe",
        "image_base": "0x00400000",
        "note": "All addresses are preferred ImageBase VAs (ASLR enabled at runtime; use RVA = VA - 0x400000).",
        "verified_locations": [
            {
                "name": "WinMain_SteamAPI_Init_site",
                "va": "0x005de034",
                "rva": "0x001de034",
                "confidence": "confirmed",
                "evidence": "Direct call to IAT SteamAPI_Init (0x6425c4) followed by MessageBox error on failure.",
            },
            {
                "name": "Direct3DCreate9_thunk",
                "va": "0x00519c56",
                "rva": "0x00119c56",
                "confidence": "confirmed",
                "evidence": "jmp dword ptr [0x642450] (Direct3DCreate9 IAT slot) adjacent to dsp::CMainDX9 init.",
            },
            {
                "name": "CApplication_FrameUpdate_DeltaClamp",
                "va": "0x00422900",
                "rva": "0x00022900",
                "confidence": "confirmed",
                "evidence": "Clamps incoming float dt at 0x422943 between [0x69510c]=1/150 (0.00666667f) and [0x695114]=1/60 (0.01666667f); maintains 30-sample FPS ring buffer.",
            },
            {
                "name": "HighResTimer_Step",
                "va": "0x004b1c00",
                "rva": "0x000b1c00",
                "confidence": "confirmed",
                "evidence": "Calls QueryPerformanceCounter (0x64218c) and multiplies delta by double [esi+0x18] (1/freq).",
            },
            {
                "name": "HighResTimer_GetRawQPC",
                "va": "0x004b1e60",
                "rva": "0x000b1e60",
                "confidence": "confirmed",
                "evidence": "Calls QueryPerformanceCounter (0x64218c) and returns 64-bit QPC in EAX:EDX.",
            },
            {
                "name": "base_Sleep_wrapper",
                "va": "0x0047a390",
                "rva": "0x0007a390",
                "confidence": "confirmed",
                "evidence": "Forwards arg0 to KERNEL32!Sleep (0x6421c0). Called from 0x420266, 0x420736, 0x42170f, 0x44318f.",
            },
            {
                "name": "CPak_Open_LogSite",
                "va": "0x004726ea",
                "rva": "0x000726ea",
                "confidence": "confirmed",
                "evidence": "Pushes 'Successfully opened  pak %s (size %I64u)' (0x6448c0).",
            },
            {
                "name": "ConfigTable_System_Display_Audio",
                "va": "0x006726e8",
                "rva": "0x002726e8",
                "confidence": "confirmed",
                "evidence": "0x84-byte stride config descriptor table in .rdata/.data containing use_pakfile, force_dev_mode, wait_vsynch, debug_framerate, d3dthreaded, enable_fastload, etc.",
            },
        ],
        "rtti_namespaces": {ns: sorted(set(items)) for ns, items in sorted(by_ns.items())},
        "shaderMagic_rtti": sorted(set(sm_classes)),
    }

    out_path = repo_root / "reports" / "engine-symbols.json"
    out_path.write_text(json.dumps(output, indent=2), encoding="utf-8")
    print(f"Wrote {out_path} ({len(by_ns)} namespaces)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
