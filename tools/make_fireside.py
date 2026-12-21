"""Writes Fireside Carols (assets/carols/Fireside *.mid): 100% public-domain and original arrangements crafted in the
musical DNA of six classic holiday MIDI arrangements (Option A: MIT-clean, safe for installer distribution).

Six signature archetypes:
  baroque   : Soprano Sax + Flute + Glockenspiel unison over Harpsichord & Strings, no drums (12 Days feel)
  toyshop   : Pizzicato + Piccolo + Glockenspiel + Muted Guitar + crisp rimshot/hi-hat bounce (Two Front Teeth feel)
  rhodes    : Lush stacked Rhodes EP1 7th/9th chords + Synth String bass + high Music Box lead, no drums (Chestnuts feel)
  sparkle   : Crystal FX + Flute + Grand Piano + Jazz Guitar + Tremolo Strings + Tubular Bells + +1 lift (Deck the Halls feel)
  crescendo : Solo Flute/Clarinet/Harp -> Strings/Horn -> full Trumpet/Horn/Trombone/Chimes climax (Do You Hear feel)
  hornwaltz : Sweeping 3/4 French Horn over doubled Strings + Slow Strings, no drums (Midnight Clear feel)

Produces 64 tracks: Menu, Complete, Finale, 20 Main levels, 20 distinct Homeward levels, and (v92) 20 Machinations
stages with their own finale.
Run from repository root: python tools/make_fireside.py [out_dir]
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_carols as mc

TPQ, EIGHTH = mc.TPQ, mc.EIGHTH

# Extra public-domain + original melodies (all verified bar lengths)
EXTRA_SONGS = [
    ("Twelve Days of Christmas", "F", 8, 130, (mc.SOP_SAX, mc.FLUTE, mc.GLOCK), "baroque", [
        ("C2F2F2F2|G2A2B2A2|G2A2B2c2|d2B2A2G2|F6C2|c2d2e2d2|c2B2A2G2|F2G2A2B2|c6c2|d2B2G2c2|A2F2C2c2|B2G2A2F2|G4c4|F6z2",
         "F|F|Bb C7|Bb F|F|F|C7 F|Bb C7|F|Bb C7|F|C7 F|C7|F")]),
    ("It Came Upon a Midnight Clear", "C", 6, 132, (mc.HORN, mc.STRINGS, mc.FLUTE), "hornwaltz", [
        ("z4G2|e4B2|dcA2G2|A2G2F2|E4G2|G4A2|A4G2|G2A2B2|c4G2|e4B2|dcA2G2|A2G2F2|E4G2|A4G2|F4E2|D2E2D2|C4z2",
         "C|C|F C|F G7|C|C|F|G7|C|C|F C|F G7|C|F|C|G7|C")]),
    ("Fireside Glow", "F", 8, 78, (mc.MUSICBOX, mc.EP1, mc.VIBES), "rhodes", [
        ("z2A2c2d2|e4d2c2|A4G2F2|G4A4|B4A2G2|F4E2D2|E4F2G2|A6z2|c4d2e2|f4e2d2|c4B2A2|G4B4|A4G2F2|E4D2C2|D4E2G2|F6z2",
         "F|Dm|Bb|C7|Gm|Dm|C7|F|Am|Dm|Bb|C7|F|Am|Gm C7|F")]),
    ("Tinsel Parade", "G", 8, 120, (mc.PICCOLO, mc.GLOCK, mc.PIZZ), "toyshop", [
        ("B2G2D2G2|A2F2D4|G2B2d2B2|c2A2F4|e2c2A2c2|d2B2G4|A2G2F2E2|D4G4|B2d2B2G2|c2e2c2A2|d2B2G2d2|e2c2A4|d2c2B2A2|G2A2B2c2|d2B2A2F2|G6z2",
         "G|D7|G|D7|C|G|A7|D7|G|C|G|Am D7|G|C|D7|G")]),
]

EXTRA_CREDITS = {
    "Twelve Days of Christmas": "English traditional, 1780",
    "It Came Upon a Midnight Clear": "Richard Storrs Willis, 1850",
    "Fireside Glow": "Original melody for SCIT HD Enhanced (MIT)",
    "Tinsel Parade": "Original melody for SCIT HD Enhanced (MIT)",
}

ALL_SONGS = {s[0]: s for s in mc.SONGS + EXTRA_SONGS}
ALL_CREDITS = {**mc.CREDITS, **EXTRA_CREDITS}

# file, tune, bpm, transpose, archetype, lift_semitones
PLAN = [
    # Special slots
    ("Fireside Menu - It Came Upon a Midnight Clear",  "It Came Upon a Midnight Clear",  130, -2, "hornwaltz", 0),
    ("Fireside Complete - Fireside Glow",              "Fireside Glow",                  80,   0, "rhodes",    0),
    ("Fireside Finale - Deck the Halls",               "Deck the Halls",                 108,  0, "sparkle",   1),

    # Main 20 levels (cycles all 6 archetypes & spreads keys with zero adjacent collisions!)
    ("Fireside 01 - Tinsel Parade",                    "Tinsel Parade",                  122,  0, "toyshop",   0),
    ("Fireside 02 - Twelve Days of Christmas",         "Twelve Days of Christmas",       130,  0, "baroque",   0),
    ("Fireside 03 - Deck the Halls",                   "Deck the Halls",                 106, -3, "sparkle",   1),
    ("Fireside 04 - Fireside Glow",                    "Fireside Glow",                   78, -2, "rhodes",    0),
    ("Fireside 05 - Jolly Old Saint Nicholas",         "Jolly Old Saint Nicholas",       118,  2, "toyshop",   0),
    ("Fireside 06 - It Came Upon a Midnight Clear",    "It Came Upon a Midnight Clear",  134,  2, "hornwaltz", 0),
    ("Fireside 07 - Good King Wenceslas",              "Good King Wenceslas",            122, -3, "baroque",   0),
    ("Fireside 08 - O Come O Come Emmanuel",           "O Come O Come Emmanuel",         104,  0, "crescendo", 0),
    ("Fireside 09 - Jingle Bells",                     "Jingle Bells",                   112, -2, "sparkle",   1),
    ("Fireside 10 - Away in a Manger",                 "Away in a Manger",                78,  3, "rhodes",    0),
    ("Fireside 11 - We Three Kings",                   "We Three Kings",                 128, -2, "hornwaltz", 0),
    ("Fireside 12 - God Rest Ye Merry Gentlemen",      "God Rest Ye Merry Gentlemen",    108,  2, "crescendo", 0),
    ("Fireside 13 - I Saw Three Ships",                "I Saw Three Ships",              126,  4, "toyshop",   0),
    ("Fireside 14 - Angels We Have Heard on High",     "Angels We Have Heard on High",   124, -1, "baroque",   0),
    ("Fireside 15 - We Wish You a Merry Christmas",    "We Wish You a Merry Christmas",  110,  0, "sparkle",   1),
    ("Fireside 16 - O Come All Ye Faithful",           "O Come All Ye Faithful",         104,  2, "crescendo", 1),
    ("Fireside 17 - Greensleeves",                     "Greensleeves",                   124, -3, "hornwaltz", 0),
    ("Fireside 18 - Silent Night",                     "Silent Night",                    74,  2, "rhodes",    0),
    ("Fireside 19 - Hark the Herald Angels Sing",      "Hark the Herald Angels Sing",    112,  3, "crescendo", 1),
    ("Fireside 20 - Joy to the World",                 "Joy to the World",               104, -2, "sparkle",   1),

    # Homeward 20 levels (distinct keys & flipped archetypes from Main!)
    ("Fireside Home 01 - Twelve Days of Christmas",    "Twelve Days of Christmas",       124,  2, "sparkle",   0),
    ("Fireside Home 02 - Auld Lang Syne",              "Auld Lang Syne",                  80, -2, "rhodes",    0),
    ("Fireside Home 03 - Carol of the Bells",          "Carol of the Bells",             112, -2, "crescendo", 0),
    ("Fireside Home 04 - Tinsel Parade",               "Tinsel Parade",                  126, -3, "baroque",   0),
    ("Fireside Home 05 - O Christmas Tree",            "O Christmas Tree",               126,  2, "hornwaltz", 0),
    ("Fireside Home 06 - Santa Comes Tomorrow",        "Santa Comes Tomorrow",           118,  4, "toyshop",   0),
    ("Fireside Home 07 - The First Noel",              "The First Noel",                 104, -3, "crescendo", 0),
    ("Fireside Home 08 - Fireside Glow",               "Fireside Glow",                   76,  3, "rhodes",    0),
    ("Fireside Home 09 - Deck the Halls",              "Deck the Halls",                 126, -2, "baroque",   1),
    ("Fireside Home 10 - While Shepherds Watched",     "While Shepherds Watched",        106,  3, "sparkle",   0),
    ("Fireside Home 11 - It Came Upon a Midnight Clear","It Came Upon a Midnight Clear", 128,  1, "hornwaltz", 0),
    ("Fireside Home 12 - Jolly Old Saint Nicholas",    "Jolly Old Saint Nicholas",       120, -2, "toyshop",   0),
    ("Fireside Home 13 - God Rest Ye Merry Gentlemen", "God Rest Ye Merry Gentlemen",    122, -4, "baroque",   0),
    ("Fireside Home 14 - Away in a Manger",            "Away in a Manger",                76, -2, "rhodes",    0),
    ("Fireside Home 15 - Jingle Bells",                "Jingle Bells",                   122,  3, "toyshop",   0),
    ("Fireside Home 16 - Angels We Have Heard on High","Angels We Have Heard on High",   106,  2, "crescendo", 1),
    ("Fireside Home 17 - Greensleeves",                "Greensleeves",                   104,  3, "sparkle",   0),
    ("Fireside Home 18 - We Three Kings",              "We Three Kings",                 122,  2, "hornwaltz", 0),
    ("Fireside Home 19 - O Come All Ye Faithful",      "O Come All Ye Faithful",          84, -3, "rhodes",    0),
    ("Fireside Home 20 - Silent Night",                "Silent Night",                    96,  2, "crescendo", 0),
]


# v92 Machinations (chapters 51-55): the 20 tunes of make_carols.MACHINE_SONGS. Neighbouring stages never share an
# archetype, so no two in a row have the same instruments; Patapan gets the fife-and-drum toyshop, O Holy Night the full
# crescendo in Adam's own D flat.
MACHINE_PLAN = [
    ("Fireside Machinations 01 - Il Est Ne",                    "Il Est Ne",                    122,  2, "toyshop",   0),
    ("Fireside Machinations 02 - Softly Falls the Snow",        "Softly Falls the Snow",        108, -2, "hornwaltz", 0),
    ("Fireside Machinations 03 - Christmas Is Coming",          "Christmas Is Coming",          116,  0, "baroque",   0),
    ("Fireside Machinations 04 - The Wexford Carol",            "The Wexford Carol",            100, -2, "crescendo", 0),
    ("Fireside Machinations 05 - Patapan",                      "Patapan",                      120,  0, "toyshop",   0),
    ("Fireside Machinations 06 - In Dulci Jubilo",              "In Dulci Jubilo",              112,  0, "baroque",   0),
    ("Fireside Machinations 07 - Unto Us Is Born a Son",        "Unto Us Is Born a Son",        108,  2, "sparkle",   1),
    ("Fireside Machinations 08 - Coventry Carol",               "Coventry Carol",                96, -2, "hornwaltz", 0),
    ("Fireside Machinations 09 - March of the Wooden Soldiers", "March of the Wooden Soldiers", 128,  0, "toyshop",   0),
    ("Fireside Machinations 10 - Ring Little Bell",             "Ring Little Bell",             116,  2, "sparkle",   1),
    ("Fireside Machinations 11 - Gloucestershire Wassail",      "Gloucestershire Wassail",       84,  3, "rhodes",    0),
    ("Fireside Machinations 12 - Bring a Torch",                "Bring a Torch",                104,  5, "baroque",   0),
    ("Fireside Machinations 13 - Ding Dong Merrily on High",    "Ding Dong Merrily on High",    112,  0, "crescendo", 1),
    ("Fireside Machinations 14 - Quem Pastores",                "Quem Pastores",                112,  1, "hornwaltz", 0),
    ("Fireside Machinations 15 - The Holly and the Ivy",        "The Holly and the Ivy",        118,  0, "sparkle",   1),
    ("Fireside Machinations 16 - Sweeter Ring the Bells",       "Sweeter Ring the Bells",        80, -1, "rhodes",    0),
    ("Fireside Machinations 17 - Come All Ye Shepherds",        "Come All Ye Shepherds",        126,  2, "toyshop",   0),
    ("Fireside Machinations 18 - Resonet in Laudibus",          "Resonet in Laudibus",          132,  0, "sparkle",   1),
    ("Fireside Machinations 19 - Lo How a Rose",                "Lo How a Rose",                 72, -2, "rhodes",    0),
    ("Fireside Machinations 20 - O Holy Night",                 "O Holy Night",                  72,  1, "crescendo", 1),
]
# The toy soldiers' march on the music box over Rhodes, running down, after the last Machinations stage.
MACHINE_FINALE = ("Fireside Machinations Finale - Wind-Up Soldiers", "March of the Wooden Soldiers", 112, 0, "rhodes", 0)


def add_7th_color(tones, major_chord):
    """Add tasteful warm jazz 7th/9th color for Rhodes voicings."""
    extra = (tones[0] + (11 if major_chord else 10)) % 12
    return tones + [extra] if len(tones) == 3 else tones


def arrange_fireside(file, tune, bpm, transpose, arch, lift=0, unwind=False):
    name, key, bar, _, _, _, parts = ALL_SONGS[tune]
    B = bar * EIGHTH
    major = not key.endswith("m")
    tonic = (mc.KEY_PC[key] + transpose) % 12
    ks_sf = mc.MAJ_KS[tonic] if major else mc.MIN_KS[tonic]

    est1 = mc.total_beats_seconds(parts, bar, bpm, 1)
    est3 = mc.total_beats_seconds(parts, bar, bpm, 3)
    if est3 < 85:
        verses = min(6, max(4, int(105 / max(est1 * 0.85, 1))))
    elif est3 > 170:
        verses = 2
    else:
        verses = 3

    tr = {k: [] for k in ("lead", "double", "harmony", "keys", "bass", "pad", "bells", "drums")}

    # Archetype palettes directly modeled on the 6 favorite MIDIs in scit-music/midi/
    if arch == "baroque":
        progs = dict(lead=[(0, mc.FLUTE)], double=[(0, mc.SOP_SAX)], harmony=[(0, mc.GLOCK)],
                     keys=[(0, mc.HARPSI)], bass=[(0, mc.CELLO)], pad=[(0, mc.STRINGS)], bells=[(0, mc.GLOCK)])
    elif arch == "toyshop":
        progs = dict(lead=[(0, mc.PICCOLO)], double=[(0, mc.GLOCK)], harmony=[(0, mc.PIZZ)],
                     keys=[(0, mc.MUTE_GTR)], bass=[(0, mc.FINGER_BASS)], pad=[(0, mc.STRINGS)], bells=[(0, mc.GLOCK)])
    elif arch == "rhodes":
        progs = dict(lead=[(0, mc.MUSICBOX)], double=[(0, mc.EP1)], harmony=[(0, mc.EP1)],
                     keys=[(0, mc.EP1)], bass=[(0, mc.SYNTHSTR)], pad=[(0, mc.EP1)], bells=[(0, mc.VIBES)])
    elif arch == "sparkle":
        progs = dict(lead=[(0, mc.FLUTE)], double=[(0, mc.CRYSTAL)], harmony=[(0, mc.TREMOLO)],
                     keys=[(0, mc.PIANO)], bass=[(0, mc.FINGER_BASS)], pad=[(0, mc.JAZZ_GTR)], bells=[(0, mc.TUBULAR)])
    elif arch == "crescendo":
        progs = dict(lead=[(0, mc.FLUTE)], double=[(0, mc.CLARINET)], harmony=[(0, mc.HORN)],
                     keys=[(0, mc.GUITAR)], bass=[(0, mc.AC_BASS)], pad=[(0, mc.SLOWSTR)], bells=[(0, mc.TUBULAR)])
    else:  # hornwaltz
        progs = dict(lead=[(0, mc.HORN)], double=[(0, mc.FLUTE)], harmony=[(0, mc.STRINGS)],
                     keys=[(0, mc.HARP)], bass=[(0, mc.CELLO)], pad=[(0, mc.SLOWSTR)], bells=[(0, mc.CELESTA)])

    at = 0
    intro_bars = 4 if len(parts[0][0].split("|")) <= 12 else 2
    intro_src = mc.chords_of(parts[-1][1], bar)
    intro_end = sum(c[1] for c in intro_src)
    todo = [([], [(s - (intro_end - intro_bars * B), l, (r + transpose) % 12, [(t + transpose) % 12 for t in ts])
                  for s, l, r, ts in intro_src if s >= intro_end - intro_bars * B], intro_bars * B, -1, 0)]

    for v in range(verses):
        shift = transpose + (lift if (lift and v == verses - 1) else 0)
        for pi, (abc, ch) in enumerate(parts):
            mel, length = mc.parse(abc, key, bar)
            cs = mc.chords_of(ch, bar)
            mel_t = [(s, l, p + shift) for s, l, p in mel]
            cs_t = [(s, l, (r + shift) % 12, [(t + shift) % 12 for t in ts]) for s, l, r, ts in cs]
            todo.append((mel_t, cs_t, length, v, pi))

    tempo_ev = []
    last_verse_at = None
    for mel, cs, length, verse, pi in todo:
        if verse == verses - 1 and pi == 0:
            last_verse_at = at
        # Orchestral dynamic progression (especially dramatic in crescendo!)
        if arch == "crescendo":
            vb = 68 if verse < 0 else (76 if verse == 0 else (94 if verse == 1 else 112))
            if pi == 0 and verse == verses - 1:
                progs["lead"].append((at, mc.TRUMPET))
                progs["double"].append((at, mc.HORN))
                progs["harmony"].append((at, mc.TROMBONE))
            elif pi == 0 and verse == 1:
                progs["lead"].append((at, mc.HORN))
                progs["double"].append((at, mc.FLUTE))
        elif arch == "rhodes":
            vb = 62 if verse < 0 else int(74 + 14 * (verse / max(verses - 1, 1)))
        else:
            vb = 70 if verse < 0 else int(88 + 20 * (verse / max(verses - 1, 1)))

        if verse >= 0:
            for s, l, p in mel:
                beat_pos = (s % B) // EIGHTH
                acc = 8 if beat_pos == 0 else (3 if beat_pos == bar // 2 else -3)
                if arch == "baroque":
                    # Iconic unison triplet of Flute + Soprano Sax + Glockenspiel
                    tr["lead"].append((at + s, int(l * 0.90), p + 12, vb + acc))
                    tr["double"].append((at + s, int(l * 0.92), p, vb - 10 + acc))
                    if verse >= 1 or beat_pos % 2 == 0:
                        tr["harmony"].append((at + s, int(l * 0.85), p + 12, vb - 20))
                elif arch == "toyshop":
                    tr["lead"].append((at + s, int(l * 0.78), p + 12, vb + acc))
                    tr["double"].append((at + s, int(l * 0.82), p + 12, vb - 18))
                    if verse >= 1 and l >= EIGHTH:
                        tr["harmony"].append((at + s, EIGHTH, p + (12 if beat_pos % 4 == 0 else 0), vb - 14))
                elif arch == "rhodes":
                    # Sparkling high Music Box over warm mid-register Rhodes melody echo
                    tr["lead"].append((at + s, int(l * 0.96), p + 12, vb + acc))
                    tr["double"].append((at + s, int(l * 0.98), p, vb - 16))
                elif arch == "sparkle":
                    tr["lead"].append((at + s, int(l * 0.92), p + 12, vb + acc))
                    tr["double"].append((at + s, int(l * 0.90), p + 12, vb - 14))
                    if verse == verses - 1:
                        tr["harmony"].append((at + s, l, p, vb - 22))
                elif arch == "crescendo":
                    high = 12 if verse == 0 else 0
                    tr["lead"].append((at + s, int(l * 0.95), p + high, vb + acc))
                    if verse >= 1:
                        tr["double"].append((at + s, int(l * 0.96), p, vb - 14))
                    if verse == verses - 1:
                        c = next(c for c in reversed(cs) if c[0] <= s)
                        low = max((q for q in range(p - 9, p - 2) if q % 12 in c[3]), default=p - 12)
                        tr["harmony"].append((at + s, int(l * 0.95), low, vb - 22))
                        if beat_pos == 0:
                            tr["bells"].append((at + s, 2 * TPQ, mc.near(p % 12, 72), vb - 10))
                else:  # hornwaltz
                    tr["lead"].append((at + s, int(l * 0.98), p, vb + acc))
                    if verse >= 1:
                        tr["double"].append((at + s, int(l * 0.96), p + 12, vb - 20))

        # Accompaniment
        for s, l, root, tones in cs:
            low = mc.near(root, 38)
            fifth = mc.near(tones[2], low + 7)
            mid = sorted(mc.near(t, 58) for t in tones[:3])
            steps = l // EIGHTH
            is_maj_ch = ((tones[1] - root) % 12 == 4)

            if arch == "baroque":
                # Crisp Harpsichord arpeggiation + sustained Strings
                for i in range(steps):
                    p = mid[(0, 2, 1, 2)[i % 4] % len(mid)]
                    tr["keys"].append((at + s + i * EIGHTH, EIGHTH + 20, p, vb - 22 + (6 if i % 2 == 0 else 0)))
                tr["bass"].append((at + s, l - 30, low, vb - 16))
                for p in mid[:2 + (1 if verse >= 1 else 0)]:
                    tr["pad"].append((at + s, l - 24, p, vb - 36))
            elif arch == "toyshop":
                # Bouncy finger bass + muted guitar offbeats + pizzicato pops
                for q in range(0, steps, 2):
                    bp = low if q % 4 == 0 else fifth
                    tr["bass"].append((at + s + q * EIGHTH, 2 * EIGHTH - 50, bp, vb - 8))
                    if q % 4 == 2:
                        for p in mid:
                            tr["keys"].append((at + s + q * EIGHTH, EIGHTH, p, vb - 20))
                if verse >= 0:
                    for p in mid[:2]:
                        tr["pad"].append((at + s, l - 30, p, vb - 40))
            elif arch == "rhodes":
                # Lush stacked Rhodes 7th/9th chords + warm synth string bass
                colored = add_7th_color(tones[:3], is_maj_ch)
                voicing = sorted(mc.near(t, 56 + 4 * (i % 2)) for i, t in enumerate(colored))
                for n, p in enumerate(voicing):
                    tr["keys"].append((at + s + n * 18, l - 30, p, vb - 24))
                    if verse >= 1:
                        tr["pad"].append((at + s + 24, l - 30, p + 12, vb - 40))
                tr["bass"].append((at + s, l - 24, low, vb - 18))
            elif arch == "sparkle":
                # Driving Piano + Jazz Guitar comp + Finger Bass + Tubular chimes
                for q in range(0, steps, 2):
                    bp = low if q == 0 else (fifth if q == 4 else mc.near((root + 2) % 12, low + 4))
                    tr["bass"].append((at + s + q * EIGHTH, 2 * EIGHTH - 40, bp, vb - 10))
                    vel = vb - (18 if q % 4 == 0 else 28)
                    for n, p in enumerate(mid):
                        tr["keys"].append((at + s + q * EIGHTH, EIGHTH + 60, p, vel))
                        if q % 4 == 2:
                            tr["pad"].append((at + s + q * EIGHTH + n * 10, EIGHTH + 30, p, vel - 10))
                if verse >= 1 and s % B == 0:
                    tr["bells"].append((at + s, 2 * TPQ, mc.near(root, 69), vb - 16))
            elif arch == "crescendo":
                # Nylon guitar picking + sweeping Slow Strings + Harp arpeggio
                for i in range(steps):
                    p = mid[(0, 1, 2, 1)[i % 4] % len(mid)]
                    tr["keys"].append((at + s + i * EIGHTH, 2 * EIGHTH - 20, p, vb - 28))
                tr["bass"].append((at + s, l - 24, low, vb - 16 + (8 if verse >= 1 else 0)))
                for p in mid[:(2 if verse == 0 else 3)]:
                    tr["pad"].append((at + s, l - 20, p, max(38, vb - 30)))
            else:  # hornwaltz
                # Sweeping doubled Strings + gentle Harp broken chord
                tr["bass"].append((at + s, l - 20, low, vb - 14))
                for p in mid:
                    tr["harmony"].append((at + s, l - 20, p, vb - 26))
                    tr["pad"].append((at + s, l - 20, p, vb - 34))
                for i in range(0, steps, 2):
                    tr["keys"].append((at + s + i * EIGHTH, 2 * EIGHTH, mid[(i // 2) % len(mid)] + 12, vb - 30))

        # Percussion per archetype
        bars_here = length // B
        if arch == "toyshop":
            for bi in range(bars_here):
                bt = at + bi * B
                for e in range(bar):
                    if e % 2 == 0:
                        tr["drums"].append((bt + e * EIGHTH, 50, 42, 42 + verse * 4))  # crisp hat
                    if e == 0:
                        tr["drums"].append((bt + e * EIGHTH, 60, 36, 56 + verse * 6))  # soft kick
                    elif e == bar // 2:
                        tr["drums"].append((bt + e * EIGHTH, 60, 37, 46 + verse * 6))  # rimshot
        elif arch == "sparkle":
            for bi in range(bars_here):
                bt = at + bi * B
                for e in range(0, bar, 2):
                    tr["drums"].append((bt + e * EIGHTH, 50, 42, 46 + verse * 4))
                    if e == 0:
                        tr["drums"].append((bt + e * EIGHTH, 60, 36, 62 + verse * 6))
                    elif e == 4:
                        tr["drums"].append((bt + e * EIGHTH, 60, 38, 44 + verse * 5))
                    if verse >= 1 and e % 4 == 0:
                        tr["drums"].append((bt + e * EIGHTH, 50, 54, 38))  # subtle sleigh sparkle
        elif arch == "crescendo" and verse >= 1:
            for bi in range(bars_here):
                bt = at + bi * B
                if bi % 2 == 0:
                    tr["drums"].append((bt, 120, 49 if bi == 0 else 41, 46 + verse * 6))  # crash/low tom
                if verse == verses - 1 and bi % 4 == 0:
                    tr["drums"].append((bt, 120, 57, 48))

        at += length

    # Outro chord + gentle ritardando
    f_shift = transpose + lift
    f_root, f_tones = mc.chords_of(parts[-1][1], bar)[-1][2:]
    f_root = (f_root + f_shift) % 12
    f_tones = [(t + f_shift) % 12 for t in f_tones]
    for p in [mc.near(f_root, 40), mc.near(f_root, 52)] + [mc.near(t, 62) for t in f_tones[:3]] + [mc.near(f_root, 74)]:
        tr["keys"].append((at, 5 * TPQ, p, 82))
        tr["pad"].append((at, 5 * TPQ, p, 64))
    tr["bells"].append((at, 5 * TPQ, mc.near(f_root, 72 if arch in ("crescendo", "sparkle") else 84), 80))
    if arch in ("sparkle", "crescendo"):
        tr["drums"].append((at, 120, 57, 50))
    tempo_ev.append((at, max(50, int(bpm * 0.80))))
    if unwind and last_verse_at is not None:
        tempo_ev = mc.unwind_tempo(last_verse_at, at, bpm, B)
        tempo_ev.append((at, max(36, int(tempo_ev[-1][1] * 0.78))))
    end = at + 5 * TPQ

    mix = dict(
        lead=(0, 126, 64, 78, 22),
        double=(1, 98, 44, 86, 28),
        harmony=(2, 92, 82, 92, 32),
        keys=(3, 102, 74, 76, 24),
        bass=(4, 114, 64, 42, 0),
        pad=(5, 86, 56, 106, 40),
        bells=(6, 94, 96, 116, 28),
        drums=(9, 84, 68, 58, 0),
    )
    num = {8: 4, 6: 3, 4: 2}[bar]
    credit = ALL_CREDITS.get(name, "Traditional") + ". Fireside arrangement for SCIT HD Enhanced (MIT)."
    data = mc.build_midi(file, credit, bpm, num, 4, ks_sf, 0 if major else 1, tr, progs, mix, end, tempo_ev)
    return data, mc.duration_of(end, bpm, tempo_ev)


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    out.mkdir(parents=True, exist_ok=True)
    for file, tune, bpm, tr, arch, lift in PLAN + MACHINE_PLAN + [MACHINE_FINALE]:
        data, seconds = arrange_fireside(file, tune, bpm, tr, arch, lift, unwind=file == MACHINE_FINALE[0])
        (out / f"{file}.mid").write_bytes(data)
        print(f"{file:50} {len(data):6} B  {int(seconds) // 60}:{int(seconds) % 60:02}  {arch:10} bpm={bpm}")


if __name__ == "__main__":
    main()
