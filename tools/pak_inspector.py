"""Read-only parser and inspector for Joymania HD PKBE (.pak) archives."""

from __future__ import annotations

import json
import struct
import sys
from collections import Counter
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any


@dataclass
class PakFileEntry:
    directory: str
    filename: str
    size: int
    offset: int
    crc32: int
    flags: int

    @property
    def full_path(self) -> str:
        return f"{self.directory}{self.filename}"


@dataclass
class PakArchiveInfo:
    pak_name: str
    file_size: int
    magic: str
    version: int
    data_offset: int
    dir_count: int
    header_unk1: int
    entries: list[PakFileEntry]


def parse_pkbe(path: Path) -> PakArchiveInfo:
    """Parse a PKBE v1 archive table of contents."""
    with path.open("rb") as f:
        header = f.read(24)
        if len(header) < 24:
            raise ValueError(f"{path.name}: file too small for PKBE header")
        magic, version, data_offset, dir_count, unk1 = struct.unpack(">4sIQII", header)
        if magic != b"PKBE":
            raise ValueError(f"{path.name}: unexpected magic {magic!r}")

        toc_len = data_offset - 24
        toc = f.read(toc_len)
        if len(toc) != toc_len:
            raise ValueError(f"{path.name}: truncated TOC ({len(toc)} < {toc_len})")

    pos = 0
    entries: list[PakFileEntry] = []

    for _ in range(dir_count):
        _dir_id, dir_name_len, file_count, _dir_unk = struct.unpack_from(">IIII", toc, pos)
        pos += 16
        dir_name = toc[pos : pos + dir_name_len].rstrip(b"\x00").decode("utf-8", errors="replace")
        pos += dir_name_len
        for _ in range(file_count):
            fname_len, size, offset, crc32, flags = struct.unpack_from(">IQQII", toc, pos)
            pos += 28
            fname = toc[pos : pos + fname_len].rstrip(b"\x00").decode("utf-8", errors="replace")
            pos += fname_len
            entries.append(
                PakFileEntry(
                    directory=dir_name,
                    filename=fname,
                    size=size,
                    offset=offset,
                    crc32=crc32,
                    flags=flags,
                )
            )

    return PakArchiveInfo(
        pak_name=path.name,
        file_size=path.stat().st_size,
        magic=magic.decode("ascii"),
        version=version,
        data_offset=data_offset,
        dir_count=dir_count,
        header_unk1=unk1,
        entries=entries,
    )


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    game_dir = repo_root.parent
    out_dir = repo_root / "research" / "formats"
    out_dir.mkdir(parents=True, exist_ok=True)

    paks = sorted(game_dir.glob("*.pak"))
    summary: dict[str, Any] = {}

    for pak_path in paks:
        info = parse_pkbe(pak_path)
        ext_counts = Counter(Path(e.filename).suffix.lower() or "<none>" for e in info.entries)
        flags_counts = Counter(e.flags for e in info.entries)
        dirs = sorted(set(e.directory for e in info.entries))
        max_end = max((e.offset + e.size for e in info.entries), default=0)

        # Read a small sample of the first entry to check compression/magic
        first_magic = ""
        if info.entries:
            with pak_path.open("rb") as f:
                f.seek(info.entries[0].offset)
                sample = f.read(min(64, info.entries[0].size))
                first_magic = sample[:16].hex()

        summary[pak_path.name] = {
            "file_size": info.file_size,
            "version": info.version,
            "data_offset": info.data_offset,
            "dir_count": info.dir_count,
            "entry_count": len(info.entries),
            "max_data_end": max_end,
            "bytes_after_last_entry": info.file_size - max_end,
            "flags_histogram": dict(flags_counts),
            "extensions": dict(ext_counts.most_common()),
            "directories": dirs,
            "first_entry": info.entries[0].full_path if info.entries else None,
            "first_entry_magic_hex": first_magic,
        }
        print(
            f"{pak_path.name}: {len(info.entries)} files in {info.dir_count} dirs, "
            f"data_offset={info.data_offset}, trailing={info.file_size - max_end} bytes, "
            f"exts={dict(ext_counts.most_common(6))}"
        )

        # Save full manifest for each pak (paths/sizes/offsets/crcs only, no copyrighted content)
        manifest_path = out_dir / f"{pak_path.stem}.manifest.json"
        manifest_path.write_text(
            json.dumps([asdict(e) for e in info.entries], indent=2),
            encoding="utf-8",
        )

    (out_dir / "pak-summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
