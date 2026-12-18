"""Writes assets/carols/*.mid: old Christmas carols in new, simple arrangements made for this mod (MIT, like the rest).

Only tunes whose writers died long ago. The melodies are typed in below in ABC notation (unit: an eighth note) with a chord
or two per bar; the accompaniment is made from the chords. Run it from the repository's root: python tools/make_carols.py
"""
import re
import struct
import sys
from pathlib import Path

TPQ = 480          # ticks per quarter note
EIGHTH = TPQ // 2
LETTERS = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
KEYS = {"C": "", "G": "F#", "D": "F# C#", "F": "Bb", "Em": "F#"}

# General MIDI programs (from 0)
GLOCK, MUSICBOX, VIBES, GUITAR, BASS, STRINGS, FLUTE, CLARINET, HARP, CELESTA, TRUMPET, PIANO, CHOIR = 9, 10, 11, 24, 32, 48, 73, 71, 46, 8, 56, 0, 52

# name, key, eighths in a bar, quarter notes a minute, lead instruments per verse, feel, [(melody, chords), ...]
SONGS = [
    ("Jingle Bells", "G", 8, 120, (MUSICBOX, CELESTA, FLUTE), "dream", [
        ("D2B2A2G2|D6DD|D2B2A2G2|E8|E2c2B2A2|F8|d2d2c2A2|B8|D2B2A2G2|D8|D2B2A2G2|E6E2|E2c2B2A2|d2d2d2d2|e2d2c2A2|G4d4",
         "G|G|G|C|C|D|D|G|G|G|G|C|C|D|D|G"),
        ("B2B2B4|B2B2B4|B2d2G3A|B8|c2c2c3c|c2B2B2BB|B2A2A2B2|A4d4|B2B2B4|B2B2B4|B2d2G3A|B8|c2c2c3c|c2B2B2BB|d2d2c2A2|G8",
         "G|G|G|G|C|G|A7|D7|G|G|G|G|C|G|D7|G")]),
    ("Deck the Halls", "F", 8, 152, (HARP, FLUTE, GLOCK), "two", [
        ("c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|G3AB2G2|A3Bc2G2|A=Bc2def2|e2d2c4|c3BA2G2|F2G2A2F2|ddddc3B|A2G2F4",
         "F|F|C7 F|C7 F|F|F|C7 F|C7 F|C7|F C7|F|G7 C|F|F|Bb F|C7 F")]),
    ("Joy to the World", "D", 4, 76, (HARP, FLUTE, CHOIR), "dream", [
        ("d2c3/2B/2|A3G|F2E2|D3A|B3B|c3c|d3d|dcBA|A3/2G/2Fd|dcBA|A3/2G/2FF|FFFF/2G/2|A3G/2F/2|EEEE/2F/2|G3F/2E/2|Dd2B|A3/2G/2FG|F2E2|D4",
         "D|D|D A7|D|G|A7|D|D|D|D|D|D|D|A7|A7|D|D|D A7|D")]),
    ("O Christmas Tree", "F", 6, 88, (CELESTA, FLUTE, HARP), "dream", [
        ("z4C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2zc|cAd3c|cBB3B|BGc3B|BAA2C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2z2",
         "F|F|F|C7|F|F|F|C7|F|F|C7|C7|F|F|F|C7|F")]),
    ("Silent Night", "C", 6, 60, (MUSICBOX, CHOIR, CELESTA), "dream", [
        ("G3/2A/2GE3|G3/2A/2GE3|d2dB3|c2cG3|A2Ac3/2B/2A|G3/2A/2GE3|A2Ac3/2B/2A|G3/2A/2GE3|d2df3/2d/2B|c3e3|c3/2G/2EG3/2F/2D|C6",
         "C|C|G7|C|F|C|F|C|G7|C|C G7|C")]),
    ("We Wish You a Merry Christmas", "G", 6, 120, (HARP, FLUTE, CELESTA), "dream", [
        ("z4D2|G2GAGF|E2E2E2|A2ABAG|F2D2D2|B2BcBA|G2E2DD|E2A2F2|G4D2|G2G2G2|F4F2|G2F2E2|D4A2|B2A2G2|d2D2DD|E2A2F2|G4z2",
         "G|G|C|A7|D|B7|Em|C C D7|G|G|D|Em|D|G|G|C C D7|G")]),
    ("God Rest Ye Merry Gentlemen", "Em", 8, 108, (HARP, FLUTE, CHOIR), "dream", [
        ("z6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6B2|c2A2B2c2|d2e2B2A2|G2E2F2G2|A4G2A2|B4c2B2|B2A2G2F2|E4GFE2|A4G2A2|B2c2d2e2|B2A2G2F2|E6z2",
         "Em|Em|Em|C|B|Em|Em|C|B|Am|G|Em|D|G|Em B7|Em|Am|G|Em B7|Em")]),
    ("Angels We Have Heard on High", "F", 8, 100, (FLUTE, CHOIR, CELESTA), "dream", [
        ("A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|c4dcBA|B4cBAG|A4BAGF|G3CC4|F2G2A2B2|A4G4|c4dcBA|B4cBAG|A4BAGF|G3CC4|F2G2A2B2|A4G4|F8",
         "F|C7 F|F|C7 F|F|C7 F|F|C7 F|F Dm|Gm C7|F Dm|C|F|F C7|F Dm|Gm C7|F Dm|C|F|F C7|F")]),
    ("The First Noel", "D", 6, 92, (HARP, FLUTE, CHOIR), "dream", [
        ("z4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4dc|B4B2|A6|d2c2B2|A2B2c2|d2A2G2|F4z2",
         "D|D|A|G|D|G|A7|D|D|D|A|G|D|G|A7|D|D|D|D|G|D|G|A7|D|D")]),
    ("O Come All Ye Faithful", "G", 8, 92, (FLUTE, CHOIR, HARP), "dream", [
        ("z6G2|G4D2G2|A4D4|B2A2B2c2|B4A2G2|G4F2E2|F2G2A2B2|F4E3D|D6z2|d4c2B2|c4B4|A2B2G2A2|F3ED2G2|G2F2G2A2|G4D2B2|B2A2B2c2|B4A2B2|c2B2A2G2|F4G2c2|B4A3G|G6z2",
         "G|G|D|G|G|Em|D|D A7|D|G|C G|D7|D|G|G|G|G|Am|D7|G D7|G")]),
    # v52: more tunes, all long out of copyright (see CREDITS).
    ("Good King Wenceslas", "G", 8, 100, (HARP, FLUTE, CELESTA), "dream", [
        ("G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|d2c2B2A2|B2A2G4|E2D2E2F2|G4G4|D2D2E2F2|G2G2A4|d2c2B2A2|G4c4|G8",
         "G|G|C D|G|G|G|C D|G|G D|Em|C D|G|G|G D|G D|G C|G")]),
    ("Hark the Herald Angels Sing", "G", 8, 92, (CELESTA, CHOIR, FLUTE), "dream", [
        ("D2G2G3F|G2B2B2A2|d2d2d3c|B2A2B4|D2G2G3F|G2B2B2A2|d2A2A3F|F2E2D4|d2d2d2G2|c2B2B2A2|d2d2d2G2|c2B2B2A2|e2e2e2d2|c2B2c4|A2Bcd3G|G2A2B4|e3ee2d2|c2B2c4|A2Bcd3G|G2A2G4",
         "G|G D|G|D G|G|G D|D|A7 D|G|C D|G|C D|C|Am|D G|D G|C|Am|D G|D7 G")]),
    ("We Three Kings", "Em", 6, 120, (FLUTE, HARP, CHOIR), "dream", [
        ("B2AG2E|FGFE3|B2AG2E|FGFE3|G2GA2A|B2BdcB|ABAG2F|E6|F3A3|G2GG2D|G2EG3|G2GG2D|G2EG3|G2GA2B|c2BA2B|G2GG2D|G2EG3",
         "Em|B7 Em|Em|B7 Em|G D|G|Am Em|B7 Em|D7|G|C G|G|C G|G D|C D|G|C G")]),
    ("Jolly Old Saint Nicholas", "G", 8, 100, (MUSICBOX, CELESTA, FLUTE), "dream", [
        ("B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|A8|B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|G8",
         "G|D|Em|G|C|G|D7|D7|G|D|Em|G|C|G|D7|G")]),
    ("Greensleeves", "Em", 6, 108, (FLUTE, HARP, CHOIR), "dream", [
        ("z5E|G2AB3/2^c/2B|A2FD3/2E/2F|G2EE3/2^D/2E|F2^DB,2E|G2AB3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E3E3|d3d3/2^c/2B|A2FD3/2E/2F|G2EE3/2^D/2E|F2^DB,3|d3d3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E6",
         "Em|Em|D|Em|B7|Em|D|Em B7|Em|G|D|Em|B7|G|D|Em B7|Em")]),
    ("I Saw Three Ships", "G", 6, 126, (HARP, FLUTE, CELESTA), "dream", [
        ("z5D|G2GA2B|d2BA2c|B2GG2B|A2FD2D|G2GA2B|d2BA2c|B2GGAB|A3G3",
         "G|G D|G D|G|D|G D|G D|G C|D G")]),
    ("O Come O Come Emmanuel", "Em", 8, 84, (FLUTE, CHOIR, HARP), "dream", [
        ("z6E2|G2B2B2B2|A2c2B2A2|G6A2|B2G2E2G2|A2F2E2D2|E6A2|A2E2E2F2|G4F2E2|D6G2|A2B2B2B2|A2c2B2A2|G6d2|d6B2|B6B2|A2c2B2A2|G6A2|B2G2E2G2|A2F2E2D2|E8",
         "Em|Em|Am D|G|Em|Am B7|Em|Am|Em D|D|G|Am D|G|D|Em|Am D|G|Em|Am B7|Em")]),
    ("Auld Lang Syne", "G", 8, 84, (HARP, FLUTE, CHOIR), "dream", [
        ("z6D2|G3GG2B2|A3GA2B2|G3GB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G6e2|d3BB2G2|A3GA2e2|d3BB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G8",
         "G|G|D7|G|C|G|D7|C D7|G|G|D7|G|C|G|D7|C D7|G")]),
    ("Away in a Manger", "F", 6, 76, (MUSICBOX, FLUTE, CHOIR), "dream", [
        ("z4c2|c3BA2|A2G2F2|F2E2D2|C4C2|C3DC2|C2G2E2|D2C2F2|A4c2|c3BA2|A2G2F2|F2E2D2|C4C2|B3AG2|A2G2F2|G2D2E2|F4z2",
         "F|F|F|Bb|F|C7|C7|Bb F|F|F|F|Bb|F|C7|F|Gm C7|F")]),
    ("While Shepherds Watched", "F", 8, 88, (FLUTE, HARP, CHOIR), "dream", [
        ("z6F2|A2A2G2F2|B2B2A2G2|A2c2c2=B2|c6c2|d2c2B2A2|G2F2E2A2|G2F2F2E2|F6z2",
         "F|F|Bb F|F G7|C|Bb F|C7 F|C7 F|F")]),
    ("Santa Comes Tomorrow", "C", 8, 96, (MUSICBOX, CELESTA, HARP), "dream", [
        ("C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4|G2G2F2F2|E2E2D4|G2G2F2F2|E2E2D4|C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4",
         "C|F C|F C|G7 C|C F|C G7|C F|C G7|C|F C|F C|G7 C")]),
    ("Carol of the Bells", "Em", 6, 132, (CELESTA, HARP, CHOIR), "dream", [
        ("G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2", "Em|Em|D|D|C|C|B7|B7"),
        ("B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2", "Em|Em|D|D|C|C|B7|B7"),
        ("e2deB2|e2deB2|e2deB2|e2deB2|e2d2c2|B2A2G2|F2G2A2|B6", "Em|Em|C|C|Am|Em|B7|B7"),
        ("G2FGE2|G2FGE2|G2FGE2|E6", "Em|D|C B7|Em")]),
]

# Who wrote the tune (the arrangements are the mod's own). Everything is long out of copyright.
CREDITS = {
    "Jingle Bells": "James Pierpont, 1857", "Joy to the World": "Lowell Mason, 1839", "Silent Night": "Franz Xaver Gruber, 1818",
    "O Come All Ye Faithful": "John Francis Wade, about 1743", "Hark the Herald Angels Sing": "Felix Mendelssohn, 1840",
    "We Three Kings": "John Henry Hopkins Jr., 1857", "Away in a Manger": "James R. Murray, 1887",
    "Carol of the Bells": "Mykola Leontovych, 1916, on a Ukrainian folk chant; this short version by the mod",
    "Good King Wenceslas": "Piae Cantiones, 1582", "While Shepherds Watched": "Winchester Old, 1592",
    "O Come O Come Emmanuel": "French, 15th century", "Greensleeves": "English, 16th century",
    "Santa Comes Tomorrow": "French, 18th century (Ah! vous dirai-je, maman; in German: Morgen kommt der Weihnachtsmann)",
    "Jolly Old Saint Nicholas": "American, 19th century",
}

# v52: Homeward's own versions, one for each of its 20 levels: file name, tune, quarter notes a minute, lead instruments, feel.
HOME = [
    ("Homeward 01 - Jingle Bells", "Jingle Bells", 104, (CELESTA, MUSICBOX, CHOIR), "dream"),
    ("Homeward 02 - Deck the Halls", "Deck the Halls", 112, (HARP, FLUTE, CELESTA), "dream"),
    ("Homeward 03 - Good King Wenceslas", "Good King Wenceslas", 88, (FLUTE, CHOIR, HARP), "dream"),
    ("Homeward 04 - We Wish You a Merry Christmas", "We Wish You a Merry Christmas", 104, (MUSICBOX, FLUTE, CHOIR), "dream"),
    ("Homeward 05 - O Christmas Tree", "O Christmas Tree", 76, (MUSICBOX, CELESTA, CHOIR), "dream"),
    ("Homeward 06 - Greensleeves", "Greensleeves", 92, (CELESTA, FLUTE, CHOIR), "dream"),
    ("Homeward 07 - Carol of the Bells", "Carol of the Bells", 112, (MUSICBOX, CELESTA, CHOIR), "dream"),
    ("Homeward 08 - Away in a Manger", "Away in a Manger", 66, (CELESTA, CHOIR, MUSICBOX), "dream"),
    ("Homeward 09 - We Three Kings", "We Three Kings", 104, (CHOIR, FLUTE, HARP), "dream"),
    ("Homeward 10 - God Rest Ye Merry Gentlemen", "God Rest Ye Merry Gentlemen", 92, (FLUTE, CHOIR, CELESTA), "dream"),
    ("Homeward 11 - O Come O Come Emmanuel", "O Come O Come Emmanuel", 76, (CHOIR, FLUTE, HARP), "dream"),
    ("Homeward 12 - Hark the Herald Angels Sing", "Hark the Herald Angels Sing", 84, (FLUTE, CHOIR, HARP), "dream"),
    ("Homeward 13 - Jolly Old Saint Nicholas", "Jolly Old Saint Nicholas", 88, (MUSICBOX, CELESTA, CHOIR), "dream"),
    ("Homeward 14 - Santa Comes Tomorrow", "Santa Comes Tomorrow", 84, (CELESTA, MUSICBOX, FLUTE), "dream"),
    ("Homeward 15 - I Saw Three Ships", "I Saw Three Ships", 108, (MUSICBOX, HARP, FLUTE), "dream"),
    ("Homeward 16 - Angels We Have Heard on High", "Angels We Have Heard on High", 88, (CELESTA, CHOIR, FLUTE), "dream"),
    ("Homeward 17 - Auld Lang Syne", "Auld Lang Syne", 76, (MUSICBOX, FLUTE, CHOIR), "dream"),
    ("Homeward 18 - O Come All Ye Faithful", "O Come All Ye Faithful", 80, (CHOIR, FLUTE, HARP), "dream"),
    ("Homeward 19 - The First Noel", "The First Noel", 84, (MUSICBOX, FLUTE, CHOIR), "dream"),
    ("Homeward 20 - Silent Night", "Silent Night", 56, (CHOIR, MUSICBOX, CELESTA), "dream"),
]


def parse(abc, key, bar):
    """[(start, length, pitch)] in ticks; every bar must have its full length."""
    sharp = {}
    for a in KEYS[key].split():
        sharp[a[0]] = 1 if a[1] == "#" else -1
    out, at = [], 0
    for n, text in enumerate(abc.split("|")):
        here, marks, pos = 0, {}, 0
        for m in re.finditer(r"([_^=]?)([A-Ga-gz])([,']*)(\d*)(?:/(\d+))?", text):
            assert m.start() == pos, (n, text)
            pos = m.end()
            length = EIGHTH * int(m[4] or 1) // int(m[5] or 1)
            if m[2] != "z":
                up = m[2].upper()
                if m[1]:
                    marks[m[2]] = {"_": -1, "^": 1, "=": 0}[m[1]]
                pitch = 60 + LETTERS[up] + (12 if m[2].islower() else 0) + marks.get(m[2], sharp.get(up, 0))
                pitch += 12 * (m[3].count("'") - m[3].count(","))
                out.append((at + here, length, pitch))
            here += length
        assert pos == len(text) and here == bar * EIGHTH, (n, text, here / EIGHTH)
        at += here
    return out, at


def chord(name):
    m = re.fullmatch(r"([A-G])([#b]?)(m?)(7?)", name)
    root = (LETTERS[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]]) % 12
    return root, [root, (root + (3 if m[3] else 4)) % 12, (root + 7) % 12] + ([(root + 10) % 12] if m[4] else [])


def chords_of(text, bar):
    """[(start, length, root, tones)]"""
    out = []
    for n, names in enumerate(text.split("|")):
        names = names.split()
        step = bar * EIGHTH // len(names)
        for i, c in enumerate(names):
            out.append((n * bar * EIGHTH + i * step, step, *chord(c)))
    return out


def near(tone, at):
    """The pitch of this tone nearest to `at`."""
    return min((p for p in range(24, 108) if p % 12 == tone), key=lambda p: abs(p - at))


def arrange(song):
    name, key, bar, bpm, leads, feel, parts = song
    B = bar * EIGHTH
    tracks = {k: [] for k in ("lead", "second", "chords", "bass", "drums", "bells")}
    progs = {"lead": [], "second": [(0, STRINGS)], "chords": [(0, GUITAR)], "bass": [(0, BASS)], "bells": [(0, GLOCK)]}
    dream = feel == "dream"   # v53: harp, a soft pad of strings and voices, no drums; the ethereal sound of the set
    if dream:
        feel = "lullaby"
        progs["second"] = [(0, CHOIR)]
    if feel == "lullaby":
        progs["chords"] = [(0, HARP)]
    at = 0
    # Four bars of introduction: the chords of the ending.
    intro = chords_of(parts[-1][1], bar)
    last = sum(c[1] for c in intro)
    todo = [([], [(s - (last - 4 * B), l, r, t) for s, l, r, t in intro if s >= last - 4 * B], 4 * B, -1)]
    for verse in range(len(leads)):
        for abc, ch in parts:
            mel, length = parse(abc, key, bar)
            cs = chords_of(ch, bar)
            assert sum(c[1] for c in cs) == length, (name, len(cs), length / B)
            todo.append((mel, cs, length, verse))
    for mel, cs, length, verse in todo:
        for s, l, p in mel:
            c = next(c for c in reversed(cs) if c[0] <= s)
            accent = 8 if s % B == 0 else 0
            high = 12 if leads[verse] in (GLOCK, MUSICBOX, CELESTA, FLUTE) else 0
            tracks["lead"].append((at + s, int(l * 0.94), p + high, 108 + accent))
            if dream:
                pass
            elif verse >= 1:   # a second voice: the chord tone below
                low = max((q for q in range(p - 10, p - 2) if q % 12 in c[3]), default=p - 12)
                tracks["second"].append((at + s, int(l * 0.97), low, 56 + accent))
            if verse == 2 and s % (2 * EIGHTH) == 0 and l >= 2 * EIGHTH and leads[verse] != GLOCK:
                tracks["bells"].append((at + s, l, p + 12, 52))
        if verse >= 0:
            progs["lead"].append((at, leads[verse]))
        for s, l, root, tones in cs:
            if dream:   # the pad: the chord held, quietly, a little fuller in later verses
                for p in sorted(near(t, 64) for t in tones[:3])[:(2 if verse < 1 else 3)]:
                    tracks["second"].append((at + s, l - 20, p, 40 + 6 * max(verse, 0)))
            low, mid = near(root, 40), sorted(near(t, 57) for t in tones)
            fifth = near(tones[2], low + 3)
            steps = l // EIGHTH
            for i in range(steps):
                t, beat = at + s + i * EIGHTH, (s // EIGHTH + i) % bar
                if feel == "lullaby":   # a rocking harp
                    tracks["chords"].append((t, 2 * EIGHTH, mid[(0, 1, 2, len(mid) - 1, 2, 1)[beat % 6] % len(mid)], 54))
                    if beat % 6 == 0 or i == 0:
                        tracks["bass"].append((t, min(steps, 6) * EIGHTH - 60, low, 62))
                    continue
                if feel == "six":   # 6/8: two beats of three
                    if beat % 6 == 0 or i == 0:
                        tracks["bass"].append((t, 3 * EIGHTH - 50, low, 78))
                    elif beat % 6 == 3:
                        tracks["bass"].append((t, 3 * EIGHTH - 60, fifth, 64))
                    if beat % 3 == 2:
                        for n, p in enumerate(mid):
                            tracks["chords"].append((t + n * 8, EIGHTH, p, 54))
                    continue
                if i % 2:
                    continue
                q = beat // 2
                strong = q == 0 or i == 0 or (feel != "waltz" and q % 2 == 0)
                if strong:
                    tracks["bass"].append((t, 2 * EIGHTH - 50, low if q == 0 or i == 0 else fifth, 78))
                elif feel == "four":
                    tracks["bass"].append((t, 2 * EIGHTH - 80, low, 60))
                if not strong or feel == "four":
                    for n, p in enumerate(mid):   # strummed
                        tracks["chords"].append((t + n * 8, EIGHTH if feel != "four" else 2 * EIGHTH - 60, p, 58))
        # Sleigh bells from the beginning, drums from the second verse.
        if feel == "six":
            for i in range(length // EIGHTH):
                t, beat = at + i * EIGHTH, i % bar
                if beat % 3 != 1:
                    tracks["drums"].append((t, 60, 54, 46 if beat % 3 == 0 else 26))
                if verse >= 1 and beat % 3 == 0:
                    tracks["drums"].append((t, 60, 36 if beat == 0 else 42, 70 if beat == 0 else 40))
        elif feel != "lullaby":
            for i in range(length // EIGHTH):
                t, beat = at + i * EIGHTH, i % bar
                if beat % 2 == 0 or feel == "two":
                    tracks["drums"].append((t, 60, 54, 46 if beat % 2 == 0 else 28))
                if verse >= 1 and beat % 2 == 0:
                    q = beat // 2
                    if q == 0 or (feel != "waltz" and q == 2):
                        tracks["drums"].append((t, 60, 36, 70))
                    else:
                        tracks["drums"].append((t, 60, 38 if feel != "waltz" else 42, 40))
        at += length
    # The final chord.
    root, tones = chords_of(parts[-1][1], bar)[-1][2:]
    for p in [near(root, 40), near(root, 52)] + [near(t, 62) for t in tones[:3]] + [near(root, 74)]:
        tracks["chords"].append((at, 4 * TPQ, p, 70))
    tracks["drums"].append((at, 60, 81, 60))
    return tracks, progs, at + 4 * TPQ, bpm


def varlen(n):
    out = [n & 127]
    while n := n >> 7:
        out.insert(0, n & 127 | 128)
    return bytes(out)


def midi(song):
    tracks, progs, end, bpm = arrange(song)
    num = {8: 4, 6: 3, 4: 2}[song[2]]

    def chunk(events):
        body, now = b"", 0
        for t, _, data in sorted(events, key=lambda e: (e[0], e[1])):
            body += varlen(t - now) + data
            now = t
        body += varlen(max(0, end - now)) + b"\xff\x2f\x00"
        return b"MTrk" + struct.pack(">I", len(body)) + body

    def text(kind, s):
        return (0, 0, bytes([0xFF, kind, len(s)]) + s.encode("ascii"))

    head = [text(3, song[0]), text(2, (CREDITS.get(song[0], "Traditional") + ". Arranged for SCIT HD Enhanced, MIT licence").encode("ascii", "replace").decode()), (0, 0, b"\xff\x51\x03" + (60000000 // bpm).to_bytes(3, "big")),
            (0, 0, bytes([0xFF, 0x58, 4, 6, 3, 36, 8]) if song[5] == "six" else bytes([0xFF, 0x58, 4, num, 2, 24, 8]))]
    chunks = [chunk(head)]
    mix = dict(lead=(0, 127, 64), second=(1, 92, 44), chords=(2, 104, 84), bass=(3, 112, 64), bells=(4, 80, 90), drums=(9, 84, 70))
    for name, notes in tracks.items():
        ch, vol, pan = mix[name]
        ev = [(0, 0, bytes([0xB0 | ch, 7, vol])), (0, 0, bytes([0xB0 | ch, 11, 127])), (0, 0, bytes([0xB0 | ch, 10, pan])), (0, 0, bytes([0xB0 | ch, 91, 90]))]
        ev += [(t, 1, bytes([0xC0 | ch, p])) for t, p in progs.get(name, [])]
        for t, l, p, v in notes:
            ev += [(t, 3, bytes([0x90 | ch, p, v])), (t + max(l, 30), 2, bytes([0x80 | ch, p, 0]))]
        chunks.append(chunk(ev))
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), TPQ) + b"".join(chunks), end / TPQ * 60 / bpm


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    out.mkdir(parents=True, exist_ok=True)
    by_name = {s[0]: s for s in SONGS}
    todo = [(s[0], s) for s in SONGS]
    for file, tune, bpm, leads, feel in HOME:
        name, key, bar, _, _, _, parts = by_name[tune]
        todo.append((file, (name, key, bar, bpm, leads, feel, parts)))
    for file, song in todo:
        data, seconds = midi(song)
        (out / f"{file}.mid").write_bytes(data)
        print(f"{file:46} {len(data):6} bytes  {int(seconds) // 60}:{int(seconds) % 60:02}")


if __name__ == "__main__":
    main()
