"""Automated tests for Phase 0/1 research utilities."""

from __future__ import annotations

import struct
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent.parent / "tools"
sys.path.insert(0, str(TOOLS_DIR))

from inventory import parse_vdf_kv  # noqa: E402
from pak_inspector import parse_pkbe  # noqa: E402
from pkbe_tool import extract_archive, pack_directory, parse_and_validate  # noqa: E402


class TestResearchTools(unittest.TestCase):
    def test_parse_vdf_kv(self) -> None:
        sample = '"AppState"\n{\n\t"appid"\t\t"1431350"\n\t"name"\t\t"Santa Claus in Trouble"\n}\n'
        kv = parse_vdf_kv(sample)
        self.assertEqual(kv["appid"], "1431350")
        self.assertEqual(kv["name"], "Santa Claus in Trouble")

    def test_parse_pkbe_synthetic(self) -> None:
        dir_name = b"\\bin_win32\\test\\\x00"
        file_name = b"hello.txt\x00"
        payload = b"HELLO_PKBE"

        dir_entry = struct.pack(">IIII", 1, len(dir_name), 1, 0) + dir_name
        data_offset = 24 + len(dir_entry) + 28 + len(file_name)
        file_entry = struct.pack(">IQQII", len(file_name), len(payload), data_offset, 0x12345678, 0) + file_name
        header = struct.pack(">4sIQII", b"PKBE", 1, data_offset, 1, 0)

        blob = header + dir_entry + file_entry + payload
        with tempfile.TemporaryDirectory() as tmp:
            pak_path = Path(tmp) / "test.pak"
            pak_path.write_bytes(blob)
            parsed = parse_pkbe(pak_path)
            self.assertEqual(parsed.magic, "PKBE")
            self.assertEqual(parsed.entries[0].full_path, "\\bin_win32\\test\\hello.txt")

    def test_pkbe_roundtrip_and_validation(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / "src"
            (src / "settings").mkdir(parents=True)
            (src / "settings" / "a.txt").write_bytes(b"alpha=1\n")
            (src / "settings" / "b.txt").write_bytes(b"beta=2\n")

            pak1 = root / "out1.pak"
            pak2 = root / "out2.pak"
            count = pack_directory(src, pak1)
            pack_directory(src, pak2)
            self.assertEqual(count, 2)
            self.assertEqual(pak1.read_bytes(), pak2.read_bytes())

            arc = parse_and_validate(pak1, verify_crc=True)
            self.assertEqual(len(arc.entries), 2)

            ext = root / "extracted"
            extract_archive(pak1, ext, verify_crc=True)
            self.assertEqual((ext / "settings" / "a.txt").read_bytes(), b"alpha=1\n")
            self.assertEqual((ext / "settings" / "b.txt").read_bytes(), b"beta=2\n")

    def test_pkbe_rejects_malformed(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "bad.pak"
            bad.write_bytes(b"NOPE" + b"\x00" * 32)
            with self.assertRaises(ValueError):
                parse_and_validate(bad)


if __name__ == "__main__":
    unittest.main()
