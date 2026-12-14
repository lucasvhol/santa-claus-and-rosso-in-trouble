"""Strict PKBE v1 archive validator, extractor, and deterministic repacker."""

from __future__ import annotations

import argparse
import binascii
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

MAGIC = b"PKBE"
VERSION = 1


@dataclass(frozen=True)
class PkbeEntry:
    directory: str
    filename: str
    size: int
    offset: int
    crc32: int
    flags: int

    @property
    def normalized_rel_path(self) -> Path:
        raw = (self.directory + self.filename).replace("\\", "/").lstrip("/")
        parts = [p for p in raw.split("/") if p]
        if any(p in (".", "..") for p in parts):
            raise ValueError(f"Unsafe path traversal in archive entry: {raw!r}")
        if not parts:
            raise ValueError("Empty archive entry path")
        return Path(*parts)


@dataclass
class PkbeArchive:
    version: int
    data_offset: int
    dir_count: int
    entries: list[PkbeEntry]


def parse_and_validate(pak_path: Path, verify_crc: bool = False) -> PkbeArchive:
    """Parse a PKBE v1 archive with strict bounds, duplicate, and optional CRC32 checks."""
    file_size = pak_path.stat().st_size
    if file_size < 24:
        raise ValueError(f"{pak_path.name}: file too small ({file_size} bytes)")

    with pak_path.open("rb") as f:
        header = f.read(24)
        magic, version, data_offset, dir_count, _unk1 = struct.unpack(">4sIQII", header)
        if magic != MAGIC:
            raise ValueError(f"{pak_path.name}: invalid magic {magic!r}")
        if version != VERSION:
            raise ValueError(f"{pak_path.name}: unsupported version {version}")
        if data_offset < 24 or data_offset > file_size:
            raise ValueError(f"{pak_path.name}: invalid data_offset {data_offset} (file_size={file_size})")

        toc_len = data_offset - 24
        toc = f.read(toc_len)
        if len(toc) != toc_len:
            raise ValueError(f"{pak_path.name}: truncated TOC")

        pos = 0
        entries: list[PkbeEntry] = []
        seen_paths: set[str] = set()

        for _ in range(dir_count):
            if pos + 16 > toc_len:
                raise ValueError(f"{pak_path.name}: truncated directory header at TOC+{pos}")
            _dir_id, dir_name_len, file_count, _dir_unk = struct.unpack_from(">IIII", toc, pos)
            pos += 16
            if dir_name_len == 0 or pos + dir_name_len > toc_len:
                raise ValueError(f"{pak_path.name}: invalid dir_name_len={dir_name_len}")
            dir_name = toc[pos : pos + dir_name_len].rstrip(b"\x00").decode("utf-8", errors="strict")
            pos += dir_name_len

            for _ in range(file_count):
                if pos + 28 > toc_len:
                    raise ValueError(f"{pak_path.name}: truncated file header at TOC+{pos}")
                fname_len, size, offset, crc32, flags = struct.unpack_from(">IQQII", toc, pos)
                pos += 28
                if fname_len == 0 or pos + fname_len > toc_len:
                    raise ValueError(f"{pak_path.name}: invalid fname_len={fname_len}")
                fname = toc[pos : pos + fname_len].rstrip(b"\x00").decode("utf-8", errors="strict")
                pos += fname_len

                if offset < data_offset or offset + size > file_size:
                    raise ValueError(
                        f"{pak_path.name}: out-of-bounds payload for {dir_name}{fname} "
                        f"(offset={offset}, size={size}, file_size={file_size})"
                    )

                entry = PkbeEntry(
                    directory=dir_name,
                    filename=fname,
                    size=size,
                    offset=offset,
                    crc32=crc32,
                    flags=flags,
                )
                norm = entry.normalized_rel_path.as_posix().lower()
                if norm in seen_paths:
                    raise ValueError(f"{pak_path.name}: duplicate entry path {norm!r}")
                seen_paths.add(norm)

                if verify_crc:
                    f.seek(offset)
                    payload = f.read(size)
                    if len(payload) != size:
                        raise ValueError(f"{pak_path.name}: short read for {norm}")
                    actual_crc = binascii.crc32(payload) & 0xFFFFFFFF
                    if actual_crc != crc32:
                        raise ValueError(
                            f"{pak_path.name}: CRC32 mismatch on {norm} "
                            f"(expected 0x{crc32:08x}, got 0x{actual_crc:08x})"
                        )

                entries.append(entry)

    return PkbeArchive(version=version, data_offset=data_offset, dir_count=dir_count, entries=entries)


def extract_archive(pak_path: Path, out_dir: Path, verify_crc: bool = True) -> int:
    """Safely extract all entries into out_dir, preventing path traversal."""
    arc = parse_and_validate(pak_path, verify_crc=verify_crc)
    out_root = out_dir.resolve()
    out_root.mkdir(parents=True, exist_ok=True)

    with pak_path.open("rb") as f:
        for entry in arc.entries:
            rel = entry.normalized_rel_path
            dest = (out_root / rel).resolve()
            if not dest.is_relative_to(out_root):
                raise ValueError(f"Path traversal blocked: {dest}")
            dest.parent.mkdir(parents=True, exist_ok=True)
            f.seek(entry.offset)
            dest.write_bytes(f.read(entry.size))
    return len(arc.entries)


def pack_directory(src_dir: Path, out_pak: Path) -> int:
    """Deterministically pack a directory tree into a PKBE v1 archive."""
    src_root = src_dir.resolve()
    if not src_root.is_dir():
        raise ValueError(f"Source directory does not exist: {src_root}")

    dirs_map: dict[str, list[tuple[str, Path, bytes]]] = {}
    for path in sorted(src_root.rglob("*")):
        if not path.is_file():
            continue
        rel = path.relative_to(src_root)
        parent_parts = rel.parent.parts
        dir_str = "\\" + "\\".join(parent_parts) + "\\" if parent_parts else "\\"
        dirs_map.setdefault(dir_str, []).append((rel.name, path, path.read_bytes()))

    sorted_dirs = sorted(dirs_map.keys())
    toc_chunks: list[bytes] = []

    # First pass: compute exact TOC size so data_offset is known
    toc_size = 0
    for d in sorted_dirs:
        d_bytes = d.encode("utf-8") + b"\x00"
        toc_size += 16 + len(d_bytes)
        for fname, _, _ in dirs_map[d]:
            f_bytes = fname.encode("utf-8") + b"\x00"
            toc_size += 28 + len(f_bytes)

    data_offset = 24 + toc_size
    cur_offset = data_offset
    payload_chunks: list[bytes] = []

    for dir_idx, d in enumerate(sorted_dirs, start=1):
        files = dirs_map[d]
        d_bytes = d.encode("utf-8") + b"\x00"
        toc_chunks.append(struct.pack(">IIII", dir_idx, len(d_bytes), len(files), 0))
        toc_chunks.append(d_bytes)
        for fname, _, data in files:
            f_bytes = fname.encode("utf-8") + b"\x00"
            crc = binascii.crc32(data) & 0xFFFFFFFF
            toc_chunks.append(struct.pack(">IQQII", len(f_bytes), len(data), cur_offset, crc, 0))
            toc_chunks.append(f_bytes)
            payload_chunks.append(data)
            cur_offset += len(data)

    header = struct.pack(">4sIQII", MAGIC, VERSION, data_offset, len(sorted_dirs), 0)
    out_pak.parent.mkdir(parents=True, exist_ok=True)
    with out_pak.open("wb") as f:
        f.write(header)
        for chunk in toc_chunks:
            f.write(chunk)
        for chunk in payload_chunks:
            f.write(chunk)

    return sum(len(v) for v in dirs_map.values())


def main() -> int:
    parser = argparse.ArgumentParser(description="PKBE v1 Archive Tool")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_val = sub.add_parser("validate", help="Validate a PKBE archive")
    p_val.add_argument("pak", type=Path)
    p_val.add_argument("--crc", action="store_true", help="Verify CRC32 of every entry")

    p_ext = sub.add_parser("extract", help="Extract a PKBE archive safely")
    p_ext.add_argument("pak", type=Path)
    p_ext.add_argument("out_dir", type=Path)

    p_pack = sub.add_parser("pack", help="Deterministically pack a directory into PKBE")
    p_pack.add_argument("src_dir", type=Path)
    p_pack.add_argument("out_pak", type=Path)

    args = parser.parse_args()
    if args.cmd == "validate":
        arc = parse_and_validate(args.pak, verify_crc=args.crc)
        print(f"OK: {args.pak.name} ({len(arc.entries)} entries, {arc.dir_count} dirs)")
    elif args.cmd == "extract":
        count = extract_archive(args.pak, args.out_dir)
        print(f"Extracted {count} entries -> {args.out_dir}")
    elif args.cmd == "pack":
        count = pack_directory(args.src_dir, args.out_pak)
        print(f"Packed {count} entries -> {args.out_pak}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
