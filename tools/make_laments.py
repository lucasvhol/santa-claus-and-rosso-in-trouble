"""Writes the "Winter" versions of the carols: the same old tunes as tools/make_carols.py, arranged to sound sad and far
away and still like Christmas. Slow, in the minor (a tune in the major is moved into its own minor: its third, sixth and
seventh a half step lower), a music box or celesta high above long low strings and voices, each note answered by a
quiet echo, a slow harp, a single bell. No drums. Every piece has its own key, pace, voices and manner, so two places
do not sound alike.

Run it from the repository's root: python tools/make_laments.py [folder]   (default assets/carols, beside the others)
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_carols as mc

TPQ, EIGHTH = mc.TPQ, mc.EIGHTH
MUSICBOX, CELESTA, GLOCK, VIBES, HARP, CHOIR, STRINGS, FLUTE = 10, 8, 9, 11, 46, 52, 48, 73
SLOWSTR, VOICE_OOH, TUBULAR, PAD_WARM, PAD_HALO, PAD_BOWED, CELLO, OBOE, PICCOLO_BOX, RECORDER = 49, 53, 14, 89, 94, 92, 42, 68, 10, 74
TONIC = {"C": 0, "G": 7, "D": 2, "F": 5, "Em": 4}

# file name, tune, quarter notes a minute, half steps moved, (first voice, second voice), pad, manner
#   manner: "box" a music box with its echo and a slow harp; "choir" voices carry it, bells answer; "bells" a ring of
#   bells over a held floor; "solo" one low instrument alone, the rest hardly there
#   v80: the six "solo" pieces (oboe, recorder, cello) are "bells" now, in the manner of Carol of the Bells: the user
#   likes that one's mysterious, far-away ring best and found the plain solo tone beside it too warm.
PIECES = [
    ("Winter 01 - The First Noel", "The First Noel", 54, -2, (MUSICBOX, VOICE_OOH), SLOWSTR, "box"),
    ("Winter 02 - O Come O Come Emmanuel", "O Come O Come Emmanuel", 52, -4, (VOICE_OOH, CELESTA), PAD_WARM, "choir"),
    ("Winter 03 - Carol of the Bells", "Carol of the Bells", 76, -2, (CELESTA, GLOCK), SLOWSTR, "bells"),
    ("Winter 04 - Silent Night", "Silent Night", 46, 0, (CELESTA, MUSICBOX), PAD_HALO, "bells"),
    ("Winter 05 - Greensleeves", "Greensleeves", 60, -5, (GLOCK, CELESTA), SLOWSTR, "bells"),
    ("Winter 06 - God Rest Ye Merry Gentlemen", "God Rest Ye Merry Gentlemen", 58, -3, (CELESTA, VOICE_OOH), PAD_BOWED, "box"),
    ("Winter 07 - We Three Kings", "We Three Kings", 66, -1, (CELESTA, VIBES), SLOWSTR, "bells"),
    ("Winter 08 - Away in a Manger", "Away in a Manger", 50, 2, (MUSICBOX, CELESTA), PAD_HALO, "box"),
    ("Winter 09 - Angels We Have Heard on High", "Angels We Have Heard on High", 56, -3, (VOICE_OOH, GLOCK), SLOWSTR, "choir"),
    ("Winter 10 - O Come All Ye Faithful", "O Come All Ye Faithful", 52, -5, (VIBES, GLOCK), PAD_BOWED, "bells"),
    ("Winter 11 - Hark the Herald Angels Sing", "Hark the Herald Angels Sing", 50, -2, (CELESTA, VIBES), PAD_BOWED, "bells"),
    ("Winter 12 - Auld Lang Syne", "Auld Lang Syne", 48, -4, (MUSICBOX, CELLO), SLOWSTR, "box"),
    ("Winter 13 - Good King Wenceslas", "Good King Wenceslas", 56, -2, (RECORDER, CELESTA), PAD_HALO, "choir"),
    ("Winter 14 - While Shepherds Watched", "While Shepherds Watched", 50, 0, (VOICE_OOH, HARP), PAD_WARM, "choir"),
    ("Winter 15 - O Christmas Tree", "O Christmas Tree", 48, -3, (CELESTA, CELLO), SLOWSTR, "box"),
    ("Winter 16 - I Saw Three Ships", "I Saw Three Ships", 56, -4, (VOICE_OOH, CELESTA), PAD_BOWED, "choir"),
    ("Winter 17 - Joy to the World", "Joy to the World", 44, -2, (MUSICBOX, CELESTA), PAD_HALO, "bells"),
    ("Winter 18 - We Wish You a Merry Christmas", "We Wish You a Merry Christmas", 58, -5, (MUSICBOX, VIBES), SLOWSTR, "box"),
    ("Winter 19 - Jingle Bells", "Jingle Bells", 47, -3, (CELESTA, VOICE_OOH), PAD_WARM, "choir"),
    ("Winter 20 - Deck the Halls", "Deck the Halls", 53, -1, (MUSICBOX, CELESTA), SLOWSTR, "box"),
    ("Winter 21 - Jolly Old Saint Nicholas", "Jolly Old Saint Nicholas", 48, -4, (CELESTA, CELLO), PAD_WARM, "solo"),
    ("Winter 22 - Santa Comes Tomorrow", "Santa Comes Tomorrow", 50, -2, (VOICE_OOH, MUSICBOX), PAD_HALO, "choir"),
]


def to_minor(pitch, tonic):
    """A tune in the major, moved into its own minor."""
    d = (pitch - tonic) % 12
    return pitch - 1 if d in (4, 9, 11) else pitch


def arrange(piece):
    file, tune, bpm, move, (first, second), pad, manner = piece
    name, key, bar, _, _, _, parts = next(s for s in mc.SONGS if s[0] == tune)
    major = not key.endswith("m")
    tonic = TONIC[key]
    B = bar * EIGHTH
    fix = (lambda p: to_minor(p, tonic) + move) if major else (lambda p: p + move)

    def fix_chord(root, tones):
        if not major:
            return (root + move) % 12, [(t + move) % 12 for t in tones[:3]]
        r = to_minor(60 + (root - tonic) % 12 + tonic, tonic)          # the root itself may move (vi, vii, iii)
        ts = [to_minor(60 + (t - tonic) % 12 + tonic, tonic) for t in tones[:3]]
        return (r + move) % 12, [(t + move) % 12 for t in ts]

    tr = {k: [] for k in ("lead", "echo", "pad", "bass", "harp", "bell")}
    home = (tonic + move) % 12
    at = 0
    # Before the tune: the floor alone, and one bell.
    intro = 2 * B
    for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45)):
        tr["pad"].append((0, intro - 30, p, 46))
    tr["bell"].append((B, 2 * TPQ, mc.near(home, 72), 50))
    at = intro
    verses = 2
    for verse in range(verses):
        for abc, ch in parts:
            mel, length = mc.parse(abc, key, bar)
            cs = mc.chords_of(ch, bar)
            lead_up = 12 if (first if verse == 0 else second) in (MUSICBOX, CELESTA, GLOCK, VIBES) else (-12 if (first if verse == 0 else second) == CELLO else 0)
            for s, l, p in mel:
                q = fix(p)
                soft = 6 if s % B == 0 else 0
                if file[7:9] in ("16","19","20","21","22"):
                    soft -= (6 if verse == 0 else 10) + (4 if s % B else 0)
                held = int(l * (1.0 if manner in ("choir", "solo") else 0.96))
                tr["lead" if verse == 0 else "echo"].append((at + s, held, q + lead_up, (84 if verse == 0 else 74) + soft))
                if manner in ("box", "bells") and l >= EIGHTH:          # each note answered, later and quieter and higher
                    tr["echo" if verse == 0 else "lead"].append((at + s + 3 * EIGHTH, int(l * 0.9), q + (24 if lead_up <= 0 else 12), 30 if verse == 0 else 26))
                if manner == "choir" and verse == 1 and s % (2 * EIGHTH) == 0 and l >= 2 * EIGHTH:
                    tr["bell"].append((at + s, l, q + 24, 34))          # bells over the voices
            for s, l, root, tones in cs:
                r, ts = fix_chord(root, tones)
                low = mc.near(r, 38 if manner != "bells" else 43)
                fifth = mc.near(ts[2], low + 7)
                third = mc.near(ts[1], 62)
                # The floor: root and fifth, long; the third only in the second verse (hollow at first).
                tr["bass"].append((at + s, l - 20, low, 50))
                tr["pad"].append((at + s, l - 20, fifth, 40))
                tr["pad"].append((at + s, l - 20, mc.near(r, 57), 34))
                if verse == 1:
                    tr["pad"].append((at + s, l - 20, third, 34))
                steps = l // EIGHTH
                ladder = sorted({mc.near(t, c) for t in ts for c in (52, 64, 76)})
                if manner in ("box", "choir"):                          # a slow harp: one note a quarter, up and over
                    for i in range(0, steps, 2):
                        k = ((s // EIGHTH + i) // 2) % (2 * len(ladder) - 2)
                        k = k if k < len(ladder) else 2 * len(ladder) - 2 - k
                        tr["harp"].append((at + s + i * EIGHTH, 3 * EIGHTH, ladder[k], 36 if verse == 0 else 42))
                elif manner == "bells" and s % B == 0:                   # the bar's first beat: a bell on the chord's fifth
                    tr["bell"].append((at + s, min(l, B), mc.near(ts[2], 79), 30))
                elif manner == "solo" and s % B == 0:                    # hardly anything: two harp notes a bar
                    tr["harp"].append((at + s, B // 2, mc.near(r, 55), 38))
                    tr["harp"].append((at + s + B // 2, B // 2, mc.near(ts[2], 62), 30))
            if verse == 1 or len(parts) == 1:
                tr["bell"].append((at, 2 * TPQ, mc.near(home, 60), 40))  # the bell again where the tune comes back
            at += length
        if verse == 0:                                                   # between the verses the floor alone, one bar
            for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45), mc.near(home, 57)):
                tr["pad"].append((at, B - 30, p, 40))
            at += B
    # The end: root and fifth only, long, and the bell.
    for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45), mc.near(home, 57), mc.near((home + 7) % 12, 64), mc.near(home, 76)):
        tr["pad"].append((at, 6 * TPQ, p, 42))
    tr["bell"].append((at, 6 * TPQ, mc.near(home, 72), 46))
    tr["harp"].append((at + TPQ, 5 * TPQ, mc.near(home, 84), 30))
    progs = dict(lead=first, echo=second, pad=pad, bass=CELLO if manner == "solo" else STRINGS, harp=HARP, bell=TUBULAR)
    return tr, progs, at + 7 * TPQ, bpm, name, {8: 4, 6: 3, 4: 2}[bar]


def midi(piece):
    tr, progs, end, bpm, name, num = arrange(piece)

    def chunk(events):
        body, now = b"", 0
        for t, _, data in sorted(events, key=lambda e: (e[0], e[1])):
            body += mc.varlen(t - now) + data
            now = t
        body += mc.varlen(max(0, end - now)) + b"\xff\x2f\x00"
        return b"MTrk" + struct.pack(">I", len(body)) + body

    def text(kind, s):
        s = s.encode("ascii", "replace")
        return (0, 0, bytes([0xFF, kind, len(s)]) + s)

    head = [text(3, piece[0]), text(2, mc.CREDITS.get(name, "Traditional") + ". Arranged for the mod, MIT licence"),
            (0, 0, b"\xff\x51\x03" + (60000000 // bpm).to_bytes(3, "big")), (0, 0, bytes([0xFF, 0x58, 4, num, 2, 24, 8]))]
    chunks = [chunk(head)]
    #            channel, volume, pan, reverb
    mix = dict(lead=(0, 118, 64, 127), echo=(1, 100, 40, 127), pad=(2, 96, 64, 110), bass=(3, 100, 64, 90), harp=(4, 92, 92, 127), bell=(5, 88, 30, 127))
    for part, notes in tr.items():
        ch, vol, pan, rev = mix[part]
        ev = [(0, 0, bytes([0xB0 | ch, 7, vol])), (0, 0, bytes([0xB0 | ch, 11, 127])), (0, 0, bytes([0xB0 | ch, 10, pan])), (0, 0, bytes([0xB0 | ch, 91, rev])),
              (0, 0, bytes([0xB0 | ch, 93, 50])), (0, 1, bytes([0xC0 | ch, progs[part]]))]
        for t, l, p, v in notes:
            p = min(108, max(24, p))
            ev += [(t, 3, bytes([0x90 | ch, p, v])), (t + max(l, 30), 2, bytes([0x80 | ch, p, 0]))]
        chunks.append(chunk(ev))
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), TPQ) + b"".join(chunks), end / TPQ * 60 / bpm


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    only = sys.argv[2:]
    out.mkdir(parents=True, exist_ok=True)
    for piece in PIECES:
        if only and not any(o.lower() in piece[0].lower() for o in only):
            continue
        data, seconds = midi(piece)
        (out / f"{piece[0]}.mid").write_bytes(data)
        print(f"{piece[0]:46} {len(data):6} bytes  {int(seconds) // 60}:{int(seconds) % 60:02}")


if __name__ == "__main__":
    main()
