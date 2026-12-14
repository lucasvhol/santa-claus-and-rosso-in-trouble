"""Installation discovery and file inventory tool for Santa Claus in Trouble (HD).

Locates the Steam installation via Windows registry, libraryfolders.vdf, and
appmanifest_1431350.acf, then inventories all installation files without modifying
any original game data.
"""

from __future__ import annotations

import csv
import hashlib
import json
import os
import re
import sys
import winreg
from pathlib import Path
from typing import Any

import pefile

APP_ID = "1431350"
EXCLUDE_DIRS = {"scit-hd-enhanced"}


def query_steam_registry() -> dict[str, str | None]:
    """Query common Windows registry keys for Steam installation paths."""
    results: dict[str, str | None] = {}
    candidates = [
        (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
        (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamExe"),
        (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
        (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath"),
    ]
    for hive, subkey, value_name in candidates:
        hive_name = "HKCU" if hive == winreg.HKEY_CURRENT_USER else "HKLM"
        key_id = f"{hive_name}\\{subkey}\\{value_name}"
        try:
            with winreg.OpenKey(hive, subkey) as key:
                val, _ = winreg.QueryValueEx(key, value_name)
                results[key_id] = str(val)
        except OSError as exc:
            results[key_id] = f"<unavailable: {exc.__class__.__name__}>"
    return results


def parse_vdf_kv(text: str) -> dict[str, str]:
    """Extract simple quoted key-value pairs from a Valve VDF/ACF file."""
    pairs: dict[str, str] = {}
    for match in re.finditer(r'"([^"]+)"\s+"([^"]*)"', text):
        pairs[match.group(1)] = match.group(2)
    return pairs


def discover_steam_app(game_dir: Path) -> dict[str, Any]:
    """Discover Steam library and app manifest metadata for App ID 1431350."""
    reg_info = query_steam_registry()
    steamapps_dir = game_dir.parent.parent
    manifest_path = steamapps_dir / f"appmanifest_{APP_ID}.acf"
    library_vdf_path = steamapps_dir / "libraryfolders.vdf"

    manifest_data: dict[str, str] = {}
    manifest_error: str | None = None
    if manifest_path.is_file():
        try:
            manifest_data = parse_vdf_kv(manifest_path.read_text(encoding="utf-8", errors="replace"))
        except OSError as exc:
            manifest_error = f"{exc.__class__.__name__}: {exc}"

    library_paths: list[str] = []
    library_error: str | None = None
    if library_vdf_path.is_file():
        try:
            vdf_text = library_vdf_path.read_text(encoding="utf-8", errors="replace")
            library_paths = re.findall(r'"path"\s+"([^"]+)"', vdf_text)
        except OSError as exc:
            library_error = f"{exc.__class__.__name__}: {exc}"

    return {
        "app_id": APP_ID,
        "registry": reg_info,
        "steamapps_dir": str(steamapps_dir),
        "manifest_path": str(manifest_path),
        "manifest_exists": manifest_path.is_file(),
        "manifest_error": manifest_error,
        "manifest_kv": manifest_data,
        "libraryfolders_path": str(library_vdf_path),
        "libraryfolders_exists": library_vdf_path.is_file(),
        "library_error": library_error,
        "library_paths": library_paths,
        "resolved_game_dir": str(game_dir),
    }


def sha256_file(path: Path) -> str:
    """Compute SHA-256 hex digest of a file in 1 MiB chunks."""
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        while chunk := handle.read(1024 * 1024):
            digest.update(chunk)
    return digest.hexdigest()


def detect_format_and_pe(path: Path) -> dict[str, Any]:
    """Inspect magic bytes and PE metadata if applicable."""
    with path.open("rb") as handle:
        header = handle.read(64)

    magic_hex = header[:8].hex()
    suffix = path.suffix.lower()

    info: dict[str, Any] = {
        "format": suffix.lstrip(".") or "unknown",
        "magic_hex": magic_hex,
        "architecture": "N/A",
        "dependencies": [],
        "pe_details": None,
    }

    if header[:2] == b"MZ":
        try:
            pe = pefile.PE(str(path), fast_load=True)
            pe.parse_data_directories(
                directories=[
                    pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"],
                    pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"],
                    pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"],
                ]
            )
            machine = pe.FILE_HEADER.Machine
            arch_map = {
                0x014C: "x86 (32-bit)",
                0x8664: "x64 (64-bit)",
            }
            arch = arch_map.get(machine, f"0x{machine:04X}")
            imports: list[str] = []
            if hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
                for entry in pe.DIRECTORY_ENTRY_IMPORT:
                    imports.append(entry.dll.decode("ascii", errors="replace"))

            exports_count = 0
            if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
                exports_count = len(pe.DIRECTORY_ENTRY_EXPORT.symbols)

            info["format"] = "PE32+" if pe.PE_TYPE == pefile.OPTIONAL_HEADER_MAGIC_PE_PLUS else "PE32"
            info["architecture"] = arch
            info["dependencies"] = sorted(set(imports))
            info["pe_details"] = {
                "timestamp": pe.FILE_HEADER.TimeDateStamp,
                "subsystem": pe.OPTIONAL_HEADER.Subsystem,
                "entry_point_rva": hex(pe.OPTIONAL_HEADER.AddressOfEntryPoint),
                "image_base": hex(pe.OPTIONAL_HEADER.ImageBase),
                "dll_characteristics": hex(pe.OPTIONAL_HEADER.DllCharacteristics),
                "sections": [
                    {
                        "name": s.Name.rstrip(b"\x00").decode("ascii", errors="replace"),
                        "virtual_size": s.Misc_VirtualSize,
                        "raw_size": s.SizeOfRawData,
                        "characteristics": hex(s.Characteristics),
                    }
                    for s in pe.sections
                ],
                "import_dlls": sorted(set(imports)),
                "exports_count": exports_count,
            }
            pe.close()
        except pefile.PEFormatError as exc:
            info["format"] = f"PE-parse-error ({exc})"
    elif header[:4] == b"PK\x03\x04":
        info["format"] = "ZIP/PAK (PK\\x03\\x04)"
    elif suffix == ".pak":
        info["format"] = f"Joymania PAK (magic={header[:4].hex()})"
    elif suffix == ".txt":
        info["format"] = "UTF-8/ASCII Text"
    elif suffix == ".bin":
        info["format"] = f"Binary Data (size={path.stat().st_size})"

    return info


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    game_dir = repo_root.parent
    if len(sys.argv) > 1:
        game_dir = Path(sys.argv[1]).resolve()

    discovery = discover_steam_app(game_dir)

    rows: list[dict[str, str]] = []
    pe_summaries: dict[str, Any] = {}

    for root, dirs, files in os.walk(game_dir):
        dirs[:] = [d for d in sorted(dirs) if d not in EXCLUDE_DIRS]
        for fname in sorted(files):
            fpath = Path(root) / fname
            rel = fpath.relative_to(game_dir).as_posix()
            size = fpath.stat().st_size
            digest = sha256_file(fpath)
            meta = detect_format_and_pe(fpath)
            if meta["pe_details"] is not None:
                pe_summaries[rel] = meta["pe_details"]
            rows.append(
                {
                    "relative_path": rel,
                    "size_bytes": str(size),
                    "sha256": digest,
                    "format": meta["format"],
                    "magic_hex": meta["magic_hex"],
                    "architecture": meta["architecture"],
                    "dependencies": "; ".join(meta["dependencies"]),
                }
            )

    reports_dir = repo_root / "reports"
    binaries_dir = repo_root / "research" / "binaries"
    reports_dir.mkdir(parents=True, exist_ok=True)
    binaries_dir.mkdir(parents=True, exist_ok=True)

    csv_path = reports_dir / "file-inventory.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=[
                "relative_path",
                "size_bytes",
                "sha256",
                "format",
                "magic_hex",
                "architecture",
                "dependencies",
            ],
        )
        writer.writeheader()
        writer.writerows(rows)

    discovery_path = binaries_dir / "steam-discovery.json"
    discovery_path.write_text(json.dumps(discovery, indent=2), encoding="utf-8")

    pe_path = binaries_dir / "pe-summary.json"
    pe_path.write_text(json.dumps(pe_summaries, indent=2), encoding="utf-8")

    print(f"Inventoried {len(rows)} files -> {csv_path}")
    print(f"Steam discovery -> {discovery_path}")
    print(f"PE summary ({len(pe_summaries)} binaries) -> {pe_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
