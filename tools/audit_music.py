"""Validates all generated MIDI files in assets/carols/ and checks musical diversity & chapter-adjacency rules.

Run from repository root: python tools/audit_music.py [assets/carols]
Exits non-zero on any malformed MIDI, missing tempo/timesig/keysig, or extreme duration.
"""
import re
import struct
import sys
from collections import Counter
from pathlib import Path

KS_MAJ = {-7: "Cb", -6: "Gb", -5: "Db", -4: "Ab", -3: "Eb", -2: "Bb", -1: "F", 0: "C", 1: "G", 2: "D", 3: "A", 4: "E", 5: "B", 6: "F#", 7: "C#"}
KS_MIN = {-7: "Abm", -6: "Ebm", -5: "Bbm", -4: "Fm", -3: "Cm", -2: "Gm", -1: "Dm", 0: "Am", 1: "Em", 2: "Bm", 3: "F#m", 4: "C#m", 5: "G#m", 6: "D#m", 7: "A#m"}


def read_varlen(data, pos):
    val = 0
    while True:
        b = data[pos]
        pos += 1
        val = (val << 7) | (b & 0x7F)
        if not (b & 0x80):
            return val, pos


def inspect_midi(path):
    data = path.read_bytes()
    assert data[:4] == b"MThd", f"{path.name}: missing MThd"
    hdr_len, fmt, ntrks, tpq = struct.unpack(">IHHH", data[4:14])
    pos = 8 + hdr_len
    tempos, timesigs, keysigs = [], [], []
    all_progs, lead_progs, notes = set(), set(), []
    has_drums = False
    max_t = 0
    for ti in range(ntrks):
        assert data[pos:pos + 4] == b"MTrk", f"{path.name}: bad MTrk at track {ti}"
        tlen = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        pos += 8
        end = pos + tlen
        t, running, active = 0, None, {}
        saw_eot = False
        while pos < end:
            dt, pos = read_varlen(data, pos)
            t += dt
            b = data[pos]
            if b == 0xFF:
                pos += 1
                mt = data[pos]
                pos += 1
                ml, pos = read_varlen(data, pos)
                md = data[pos:pos + ml]
                pos += ml
                assert pos <= end, f"{path.name}: meta overrun in track {ti}"
                if mt == 0x51 and ml == 3:
                    tempos.append((t, 60000000 / int.from_bytes(md, "big")))
                elif mt == 0x58 and ml == 4:
                    timesigs.append((t, md[0], 2 ** md[1]))
                elif mt == 0x59 and ml == 2:
                    sf = struct.unpack("b", md[0:1])[0]
                    keysigs.append((sf, md[1]))
                elif mt == 0x2F:
                    saw_eot = True
                    break
            elif b in (0xF0, 0xF7):
                pos += 1
                sl, pos = read_varlen(data, pos)
                pos += sl
            else:
                if b & 0x80:
                    running = b
                    pos += 1
                kind, ch = running & 0xF0, running & 0x0F
                if kind in (0xC0, 0xD0):
                    d1 = data[pos]
                    pos += 1
                    if kind == 0xC0 and ch != 9:
                        all_progs.add(d1)
                        if ch == 0:
                            lead_progs.add(d1)
                else:
                    d1, d2 = data[pos], data[pos + 1]
                    pos += 2
                    if kind == 0x90 and d2 > 0:
                        if ch == 9:
                            has_drums = True
                        active[(ch, d1)] = (t, d2)
                    elif kind == 0x80 or (kind == 0x90 and d2 == 0):
                        if (ch, d1) in active:
                            t0, vel = active.pop((ch, d1))
                            notes.append((ch, d1, vel, t - t0))
        assert saw_eot, f"{path.name}: missing end-of-track in track {ti}"
        pos = end
        max_t = max(max_t, t)
    assert tempos, f"{path.name}: missing tempo event"
    assert timesigs, f"{path.name}: missing time signature event"
    assert keysigs, f"{path.name}: missing key signature event"
    tempos.sort()
    sec = 0.0
    for i, (t0, bpm) in enumerate(tempos):
        t1 = tempos[i + 1][0] if i + 1 < len(tempos) else max_t
        if t1 > t0:
            sec += (t1 - t0) / tpq * (60.0 / bpm)
    mel_vels = [v for ch, p, v, d in notes if ch != 9]
    ks = keysigs[0]
    key_name = (KS_MIN if ks[1] else KS_MAJ).get(ks[0], str(ks))
    return dict(
        name=path.name,
        bytes=len(data),
        sec=sec,
        bpm=round(tempos[0][1], 1),
        key=key_name,
        ts=f"{timesigs[0][1]}/{timesigs[0][2]}",
        notes=len(notes),
        avg_v=sum(mel_vels) / max(len(mel_vels), 1),
        lead=tuple(sorted(lead_progs)),
        progs=tuple(sorted(all_progs)),
        drums=has_drums,
    )


def parse_array(header_text, name):
    m = re.search(rf"{name}\[20\]\s*=\s*\{{(.*?)\}};", header_text, re.S)
    if not m:
        return []
    return re.findall(r'L"([^"]+)"', m.group(1))


def main():
    folder = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    files = sorted(folder.glob("*.mid"))
    assert files, f"No .mid files in {folder}"
    info = {}
    errors = []
    for p in files:
        try:
            r = inspect_midi(p)
            info[p.name] = r
            if r["sec"] < 65 or r["sec"] > 220:
                errors.append(f"duration out of range ({r['sec']:.0f}s): {p.name}")
        except Exception as e:
            errors.append(str(e))

    def group_of(fn):
        if "Machinations" in fn:   # v92
            return "Fireside-Mach" if fn.startswith("Fireside ") else "Nocturne-Mach" if fn.startswith("Winter ") else "Starlight-Mach"
        if fn.startswith("Winter "):
            return "Nocturne"
        if fn.startswith("Fireside "):
            return "Fireside"
        if fn.startswith("Homeward "):
            return "Starlight-Home"
        return "Starlight-Main"

    groups = {}
    for name, r in info.items():
        groups.setdefault(group_of(name), []).append(r)

    for g in ("Starlight-Main", "Starlight-Home", "Nocturne", "Fireside", "Starlight-Mach", "Nocturne-Mach", "Fireside-Mach"):
        rows = groups.get(g, [])
        if not rows:
            continue
        unique_progs = len({r["progs"] for r in rows})
        unique_keys = len({r["key"] for r in rows})
        bpms = [r["bpm"] for r in rows]
        secs = [r["sec"] for r in rows]
        vels = [r["avg_v"] for r in rows]
        print(
            f"{g:16} n={len(rows):2}  keys={unique_keys:2}  progs={unique_progs:2}/{len(rows):2}  "
            f"bpm={min(bpms):5.0f}-{max(bpms):3.0f}  dur={min(secs):4.0f}s-{max(secs):3.0f}s  "
            f"avgV={min(vels):4.1f}-{max(vels):4.1f}"
        )

    # Check consecutive-level collisions in carol_places.hpp if present
    hp = Path("native/audio/carol_places.hpp")
    if hp.exists():
        txt = hp.read_text(encoding="utf-8")
        arrays = ("kCarolLevels", "kCarolHome", "kWinterLevels", "kWinterHome", "kFiresideLevels", "kFiresideHome",
                  "kCarolMachines", "kWinterMachines", "kFiresideMachines")
        for arr in arrays:
            items = parse_array(txt, arr)
            if not items:
                errors.append(f"{arr}: not found in {hp}")
                continue
            missing = [n for n in items if n not in info]
            if missing:
                errors.append(f"{arr}: {len(missing)} files missing, first {missing[0]}")
            for i in range(len(items) - 1):
                if (i + 1) % 4 == 0:
                    continue  # chapter boundary
                a, b = info.get(items[i]), info.get(items[i + 1])
                if not a or not b:
                    continue
                if a["key"] == b["key"]:
                    errors.append(f"{arr}: adjacent same key {a['key']} -> {items[i]} | {items[i+1]}")
                if a["progs"] == b["progs"]:
                    errors.append(f"{arr}: adjacent identical programs -> {items[i]} | {items[i+1]}")

    if errors:
        print("\nISSUES:")
        for e in errors:
            print("  !", e)
        sys.exit(1)
    print(f"\nOK: {len(files)} MIDI files validated with 0 errors and 0 adjacent chapter collisions.")


if __name__ == "__main__":
    main()
