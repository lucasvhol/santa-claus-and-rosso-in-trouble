"""Writes Starlight Carols (assets/carols/*.mid and Homeward *.mid): rich, varied arrangements of public-domain Christmas
carols for SCIT HD Enhanced (MIT license).

Only tunes whose writers died long ago. Each piece specifies its own key transposition, tempo, arrangement style, lead
instrument rotation, percussion feel, dynamic arc, and optional finale key lift so consecutive chapters sound genuinely
distinct instead of sharing one template.

Run from the repository root: python tools/make_carols.py [out_dir]
"""
import re
import struct
import sys
from pathlib import Path

TPQ = 480          # ticks per quarter note
EIGHTH = TPQ // 2
LETTERS = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
KEYS = {"C": "", "G": "F#", "D": "F# C#", "F": "Bb", "Em": "F#"}
KEY_PC = {"C": 0, "D": 2, "F": 5, "G": 7, "Em": 4}
# Circle-of-fifths sharp/flat count for MIDI meta 0x59
MAJ_KS = {0: 0, 1: -5, 2: 2, 3: -3, 4: 4, 5: -1, 6: 6, 7: 1, 8: -4, 9: 3, 10: -2, 11: 5}
MIN_KS = {0: -3, 1: 4, 2: -1, 3: -6, 4: 1, 5: -4, 6: 3, 7: -2, 8: -7, 9: 0, 10: -5, 11: 2}

# General MIDI programs (0-indexed)
PIANO, BRIGHT_PIANO, EP1, EP2, HARPSI = 0, 1, 4, 5, 6
CELESTA, GLOCK, MUSICBOX, VIBES, MARIMBA, TUBULAR = 8, 9, 10, 11, 12, 14
GUITAR, STEEL_GTR, JAZZ_GTR, MUTE_GTR = 24, 25, 26, 28
AC_BASS, FINGER_BASS, FRETLESS = 32, 33, 35
CELLO, TREMOLO, PIZZ, HARP, TIMPANI = 42, 44, 45, 46, 47
STRINGS, SLOWSTR, SYNTHSTR, CHOIR, VOICE_OOH = 48, 49, 50, 52, 53
TRUMPET, TROMBONE, HORN, BRASS = 56, 57, 60, 61
SOP_SAX, OBOE, CLARINET, PICCOLO, FLUTE, RECORDER = 64, 68, 71, 72, 73, 74
WARM_PAD, BOWED_PAD, HALO_PAD, CRYSTAL = 89, 92, 94, 98

# Public-domain melodies in ABC notation (unit: eighth note)
SONGS = [
    ("Jingle Bells", "G", 8, 124, (GLOCK, FLUTE, TRUMPET), "sleigh", [
        ("D2B2A2G2|D6DD|D2B2A2G2|E8|E2c2B2A2|F8|d2d2c2A2|B8|D2B2A2G2|D8|D2B2A2G2|E6E2|E2c2B2A2|d2d2d2d2|e2d2c2A2|G4d4",
         "G|G|G|C|C|D|D|G|G|G|G|C|C|D|D|G"),
        ("B2B2B4|B2B2B4|B2d2G3A|B8|c2c2c3c|c2B2B2BB|B2A2A2B2|A4d4|B2B2B4|B2B2B4|B2d2G3A|B8|c2c2c3c|c2B2B2BB|d2d2c2A2|G8",
         "G|G|G|G|C|G|A7|D7|G|G|G|G|C|G|D7|G")]),
    ("Deck the Halls", "F", 8, 122, (HARPSI, FLUTE, CRYSTAL), "chamber", [
        ("c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|G3AB2G2|A3Bc2G2|A=Bc2def2|e2d2c4|c3BA2G2|F2G2A2F2|ddddc3B|A2G2F4",
         "F|F|C7 F|C7 F|F|F|C7 F|C7 F|C7|F C7|F|G7 C|F|F|Bb F|C7 F")]),
    ("Joy to the World", "D", 4, 88, (HORN, TRUMPET, CHOIR), "procession", [
        ("d2c3/2B/2|A3G|F2E2|D3A|B3B|c3c|d3d|dcBA|A3/2G/2Fd|dcBA|A3/2G/2FF|FFFF/2G/2|A3G/2F/2|EEEE/2F/2|G3F/2E/2|Dd2B|A3/2G/2FG|F2E2|D4",
         "D|D|D A7|D|G|A7|D|D|D|D|D|D|D|A7|A7|D|D|D A7|D")]),
    ("O Christmas Tree", "F", 6, 94, (PIANO, HORN, FLUTE), "waltz", [
        ("z4C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2zc|cAd3c|cBB3B|BGc3B|BAA2C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2z2",
         "F|F|F|C7|F|F|F|C7|F|F|C7|C7|F|F|F|C7|F")]),
    ("Silent Night", "C", 6, 66, (MUSICBOX, VOICE_OOH, CELESTA), "musicbox", [
        ("G3/2A/2GE3|G3/2A/2GE3|d2dB3|c2cG3|A2Ac3/2B/2A|G3/2A/2GE3|A2Ac3/2B/2A|G3/2A/2GE3|d2df3/2d/2B|c3e3|c3/2G/2EG3/2F/2D|C6",
         "C|C|G7|C|F|C|F|C|G7|C|C G7|C")]),
    ("We Wish You a Merry Christmas", "G", 6, 126, (FLUTE, HARP, GLOCK), "folk", [
        ("z4D2|G2GAGF|E2E2E2|A2ABAG|F2D2D2|B2BcBA|G2E2DD|E2A2F2|G4D2|G2G2G2|F4F2|G2F2E2|D4A2|B2A2G2|d2D2DD|E2A2F2|G4z2",
         "G|G|C|A7|D|B7|Em|C C D7|G|G|D|Em|D|G|G|C C D7|G")]),
    ("God Rest Ye Merry Gentlemen", "Em", 8, 114, (OBOE, HORN, CHOIR), "procession", [
        ("z6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6B2|c2A2B2c2|d2e2B2A2|G2E2F2G2|A4G2A2|B4c2B2|B2A2G2F2|E4GFE2|A4G2A2|B2c2d2e2|B2A2G2F2|E6z2",
         "Em|Em|Em|C|B|Em|Em|C|B|Am|G|Em|D|G|Em B7|Em|Am|G|Em B7|Em")]),
    ("Angels We Have Heard on High", "F", 8, 108, (HORN, FLUTE, CHOIR), "procession", [
        ("A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|c4dcBA|B4cBAG|A4BAGF|G3CC4|F2G2A2B2|A4G4|c4dcBA|B4cBAG|A4BAGF|G3CC4|F2G2A2B2|A4G4|F8",
         "F|C7 F|F|C7 F|F|C7 F|F|C7 F|F Dm|Gm C7|F Dm|C|F|F C7|F Dm|Gm C7|F Dm|C|F|F C7|F")]),
    ("The First Noel", "D", 6, 98, (HORN, FLUTE, CELESTA), "waltz", [
        ("z4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4dc|B4B2|A6|d2c2B2|A2B2c2|d2A2G2|F4z2",
         "D|D|A|G|D|G|A7|D|D|D|A|G|D|G|A7|D|D|D|D|G|D|G|A7|D|D")]),
    ("O Come All Ye Faithful", "G", 8, 96, (HORN, CHOIR, TRUMPET), "procession", [
        ("z6G2|G4D2G2|A4D4|B2A2B2c2|B4A2G2|G4F2E2|F2G2A2B2|F4E3D|D6z2|d4c2B2|c4B4|A2B2G2A2|F3ED2G2|G2F2G2A2|G4D2B2|B2A2B2c2|B4A2B2|c2B2A2G2|F4G2c2|B4A3G|G6z2",
         "G|G|D|G|G|Em|D|D A7|D|G|C G|D7|D|G|G|G|G|Am|D7|G D7|G")]),
    ("Good King Wenceslas", "G", 8, 112, (RECORDER, HARPSI, FLUTE), "folk", [
        ("G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|d2c2B2A2|B2A2G4|E2D2E2F2|G4G4|D2D2E2F2|G2G2A4|d2c2B2A2|G4c4|G8",
         "G|G|C D|G|G|G|C D|G|G D|Em|C D|G|G|G D|G D|G C|G")]),
    ("Hark the Herald Angels Sing", "G", 8, 102, (TRUMPET, HORN, CHOIR), "chamber", [
        ("D2G2G3F|G2B2B2A2|d2d2d3c|B2A2B4|D2G2G3F|G2B2B2A2|d2A2A3F|F2E2D4|d2d2d2G2|c2B2B2A2|d2d2d2G2|c2B2B2A2|e2e2e2d2|c2B2c4|A2Bcd3G|G2A2B4|e3ee2d2|c2B2c4|A2Bcd3G|G2A2G4",
         "G|G D|G|D G|G|G D|D|A7 D|G|C D|G|C D|C|Am|D G|D G|C|Am|D G|D7 G")]),
    ("We Three Kings", "Em", 6, 112, (OBOE, HORN, FLUTE), "waltz", [
        ("B2AG2E|FGFE3|B2AG2E|FGFE3|G2GA2A|B2BdcB|ABAG2F|E6|F3A3|G2GG2D|G2EG3|G2GG2D|G2EG3|G2GA2B|c2BA2B|G2GG2D|G2EG3",
         "Em|B7 Em|Em|B7 Em|G D|G|Am Em|B7 Em|D7|G|C G|G|C G|G D|C D|G|C G")]),
    ("Jolly Old Saint Nicholas", "G", 8, 118, (MUSICBOX, CLARINET, VIBES), "sleigh", [
        ("B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|A8|B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|G8",
         "G|D|Em|G|C|G|D7|D7|G|D|Em|G|C|G|D7|G")]),
    ("Greensleeves", "Em", 6, 102, (FLUTE, HARP, CELLO), "folk", [
        ("z5E|G2AB3/2^c/2B|A2FD3/2E/2F|G2EE3/2^D/2E|F2^DB,2E|G2AB3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E3E3|d3d3/2^c/2B|A2FD3/2E/2F|G2EE3/2^D/2E|F2^DB,3|d3d3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E6",
         "Em|Em|D|Em|B7|Em|D|Em B7|Em|G|D|Em|B7|G|D|Em B7|Em")]),
    ("I Saw Three Ships", "G", 6, 132, (FLUTE, HARPSI, GLOCK), "folk", [
        ("z5D|G2GA2B|d2BA2c|B2GG2B|A2FD2D|G2GA2B|d2BA2c|B2GGAB|A3G3",
         "G|G D|G D|G|D|G D|G D|G C|D G")]),
    ("O Come O Come Emmanuel", "Em", 8, 86, (CHOIR, HORN, FLUTE), "procession", [
        ("z6E2|G2B2B2B2|A2c2B2A2|G6A2|B2G2E2G2|A2F2E2D2|E6A2|A2E2E2F2|G4F2E2|D6G2|A2B2B2B2|A2c2B2A2|G6d2|d6B2|B6B2|A2c2B2A2|G6A2|B2G2E2G2|A2F2E2D2|E8",
         "Em|Em|Am D|G|Em|Am B7|Em|Am|Em D|D|G|Am D|G|D|Em|Am D|G|Em|Am B7|Em")]),
    ("Auld Lang Syne", "G", 8, 86, (CLARINET, HORN, STRINGS), "waltz", [
        ("z6D2|G3GG2B2|A3GA2B2|G3GB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G6e2|d3BB2G2|A3GA2e2|d3BB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G8",
         "G|G|D7|G|C|G|D7|C D7|G|G|D7|G|C|G|D7|C D7|G")]),
    ("Away in a Manger", "F", 6, 80, (CELESTA, FLUTE, MUSICBOX), "musicbox", [
        ("z4c2|c3BA2|A2G2F2|F2E2D2|C4C2|C3DC2|C2G2E2|D2C2F2|A4c2|c3BA2|A2G2F2|F2E2D2|C4C2|B3AG2|A2G2F2|G2D2E2|F4z2",
         "F|F|F|Bb|F|C7|C7|Bb F|F|F|F|Bb|F|C7|F|Gm C7|F")]),
    ("While Shepherds Watched", "F", 8, 96, (FLUTE, HORN, CHOIR), "chamber", [
        ("z6F2|A2A2G2F2|B2B2A2G2|A2c2c2=B2|c6c2|d2c2B2A2|G2F2E2A2|G2F2F2E2|F6z2",
         "F|F|Bb F|F G7|C|Bb F|C7 F|C7 F|F")]),
    ("Santa Comes Tomorrow", "C", 8, 108, (MUSICBOX, VIBES, GLOCK), "musicbox", [
        ("C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4|G2G2F2F2|E2E2D4|G2G2F2F2|E2E2D4|C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4",
         "C|F C|F C|G7 C|C F|C G7|C F|C G7|C|F C|F C|G7 C")]),
    ("Carol of the Bells", "Em", 6, 138, (CELESTA, GLOCK, CHOIR), "procession", [
        ("G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2", "Em|Em|D|D|C|C|B7|B7"),
        ("B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2", "Em|Em|D|D|C|C|B7|B7"),
        ("e2deB2|e2deB2|e2deB2|e2deB2|e2d2c2|B2A2G2|F2G2A2|B6", "Em|Em|C|C|Am|Em|B7|B7"),
        ("G2FGE2|G2FGE2|G2FGE2|E6", "Em|D|C B7|Em")]),
]

# Who wrote the tune (all long out of copyright; arrangements are the mod's own).
CREDITS = {
    "Jingle Bells": "James Pierpont, 1857",
    "Joy to the World": "Lowell Mason, 1839",
    "Silent Night": "Franz Xaver Gruber, 1818",
    "O Come All Ye Faithful": "John Francis Wade, c. 1743",
    "Hark the Herald Angels Sing": "Felix Mendelssohn, 1840",
    "We Three Kings": "John Henry Hopkins Jr., 1857",
    "Away in a Manger": "James R. Murray, 1887",
    "Carol of the Bells": "Mykola Leontovych, 1916 (Ukrainian folk chant)",
    "Good King Wenceslas": "Piae Cantiones, 1582",
    "While Shepherds Watched": "Winchester Old, 1592",
    "O Come O Come Emmanuel": "French, 15th century",
    "Greensleeves": "English, 16th century",
    "Santa Comes Tomorrow": "French, 18th century (Ah! vous dirai-je, maman)",
    "Jolly Old Saint Nicholas": "American, 19th century",
}

# Starlight Carols (Main 22): file, tune, bpm, transpose, (leads), style, lift_on_last (semitones)
# Deliberately spreads keys and styles across chapters so no two neighbors match.
MAIN_PLAN = [
    ("Jingle Bells",                 "Jingle Bells",                 124,  0, (GLOCK, FLUTE, TRUMPET),       "sleigh",     0),
    ("Deck the Halls",               "Deck the Halls",               122, -2, (HARPSI, FLUTE, CRYSTAL),      "chamber",    1),
    ("Jolly Old Saint Nicholas",     "Jolly Old Saint Nicholas",     116,  3, (MUSICBOX, CLARINET, VIBES),   "musicbox",   0),
    ("Good King Wenceslas",          "Good King Wenceslas",          110,  2, (RECORDER, HARPSI, FLUTE),     "folk",       0),
    ("O Christmas Tree",             "O Christmas Tree",              94,  2, (PIANO, HORN, FLUTE),          "waltz",      0),
    ("I Saw Three Ships",            "I Saw Three Ships",            130, -3, (FLUTE, HARPSI, GLOCK),        "folk",       2),
    ("We Wish You a Merry Christmas","We Wish You a Merry Christmas",126,  2, (GLOCK, CLARINET, VIBES),      "sleigh",     1),
    ("Greensleeves",                 "Greensleeves",                 102, -2, (FLUTE, HARP, CELLO),          "waltz",      0),
    ("We Three Kings",               "We Three Kings",               112,  3, (OBOE, HORN, FLUTE),           "procession", 0),
    ("Carol of the Bells",           "Carol of the Bells",           138,  0, (CELESTA, GLOCK, CHOIR),       "chamber",    0),
    ("God Rest Ye Merry Gentlemen",  "God Rest Ye Merry Gentlemen",  112, -3, (CLARINET, HORN, CHOIR),       "folk",       0),
    ("O Come O Come Emmanuel",       "O Come O Come Emmanuel",        86,  2, (CHOIR, HORN, VOICE_OOH),      "procession", 0),
    ("Hark the Herald Angels Sing",  "Hark the Herald Angels Sing",  102, -4, (TRUMPET, HORN, CHOIR),        "chamber",    1),
    ("Angels We Have Heard on High", "Angels We Have Heard on High", 108,  2, (FLUTE, HORN, CHOIR),          "waltz",      0),
    ("Santa Comes Tomorrow",         "Santa Comes Tomorrow",         108,  3, (MUSICBOX, VIBES, GLOCK),      "musicbox",   0),
    ("O Come All Ye Faithful",       "O Come All Ye Faithful",        98, -2, (HORN, CHOIR, TRUMPET),        "procession", 2),
    ("Away in a Manger",             "Away in a Manger",              80,  0, (CELESTA, FLUTE, MUSICBOX),    "musicbox",   0),
    ("While Shepherds Watched",      "While Shepherds Watched",       96, -2, (OBOE, HORN, STRINGS),         "folk",       0),
    ("Silent Night",                 "Silent Night",                  66, -3, (MUSICBOX, VOICE_OOH, CELESTA),"waltz",      0),
    ("Joy to the World",             "Joy to the World",              92,  3, (HORN, TRUMPET, CHOIR),        "procession", 2),
    ("The First Noel",               "The First Noel",                98, -2, (HORN, FLUTE, CELESTA),        "waltz",      0),
    ("Auld Lang Syne",               "Auld Lang Syne",                88,  1, (CLARINET, HORN, STRINGS),     "musicbox",   0),
]

# Homeward (20): genuinely distinct return-home arrangements (different keys, moods, styles & leads from Main).
HOME = [
    ("Homeward 01 - Jingle Bells",                 "Jingle Bells",                  110, -4, (VIBES, CLARINET, HORN),       "chamber",    0),
    ("Homeward 02 - Deck the Halls",               "Deck the Halls",                108,  3, (PIANO, HORN, FLUTE),          "sleigh",     1),
    ("Homeward 03 - Good King Wenceslas",          "Good King Wenceslas",            96, -3, (HORN, CHOIR, CELLO),          "procession", 0),
    ("Homeward 04 - We Wish You a Merry Christmas","We Wish You a Merry Christmas", 112, -2, (CELESTA, OBOE, HARP),         "waltz",      0),
    ("Homeward 05 - O Christmas Tree",             "O Christmas Tree",               82,  2, (MUSICBOX, VOICE_OOH, VIBES),  "musicbox",   0),
    ("Homeward 06 - Greensleeves",                 "Greensleeves",                   90,  2, (CELLO, OBOE, CHOIR),          "procession", 0),
    ("Homeward 07 - Carol of the Bells",           "Carol of the Bells",            122, -2, (MUSICBOX, CELESTA, GLOCK),    "sleigh",     0),
    ("Homeward 08 - Away in a Manger",             "Away in a Manger",               72,  4, (HORN, CLARINET, CHOIR),       "waltz",      0),
    ("Homeward 09 - We Three Kings",               "We Three Kings",                 98, -1, (CELLO, FLUTE, HARPSI),        "chamber",    0),
    ("Homeward 10 - God Rest Ye Merry Gentlemen",  "God Rest Ye Merry Gentlemen",   100,  2, (HARPSI, HORN, STRINGS),       "sleigh",     0),
    ("Homeward 11 - O Come O Come Emmanuel",       "O Come O Come Emmanuel",         78, -2, (CELLO, OBOE, VOICE_OOH),      "waltz",      0),
    ("Homeward 12 - Hark the Herald Angels Sing",  "Hark the Herald Angels Sing",    92,  3, (PIANO, FLUTE, CHOIR),         "folk",       1),
    ("Homeward 13 - Jolly Old Saint Nicholas",     "Jolly Old Saint Nicholas",       96, -2, (CLARINET, VIBES, HORN),       "chamber",    0),
    ("Homeward 14 - Santa Comes Tomorrow",         "Santa Comes Tomorrow",           94,  2, (PIANO, FLUTE, CELESTA),       "waltz",      0),
    ("Homeward 15 - I Saw Three Ships",            "I Saw Three Ships",             116,  1, (GLOCK, PICCOLO, HARP),        "sleigh",     0),
    ("Homeward 16 - Angels We Have Heard on High", "Angels We Have Heard on High",   92, -3, (CHOIR, TRUMPET, HORN),        "procession", 1),
    ("Homeward 17 - Auld Lang Syne",               "Auld Lang Syne",                 80,  3, (PIANO, CELLO, HORN),          "folk",       0),
    ("Homeward 18 - O Come All Ye Faithful",       "O Come All Ye Faithful",         84,  2, (FLUTE, CELESTA, CHOIR),       "waltz",      0),
    ("Homeward 19 - The First Noel",               "The First Noel",                 86,  1, (MUSICBOX, OBOE, VOICE_OOH),   "musicbox",   0),
    ("Homeward 20 - Silent Night",                 "Silent Night",                   60,  2, (CHOIR, HORN, CELESTA),        "procession", 0),
]

HIGH_OCT = {GLOCK, MUSICBOX, CELESTA, FLUTE, PICCOLO, CRYSTAL, VIBES}
LOW_OCT = {CELLO, TROMBONE}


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
    tones = [root, (root + (3 if m[3] else 4)) % 12, (root + 7) % 12]
    if m[4]:
        tones.append((root + 10) % 12)
    return root, tones


def chords_of(text, bar):
    out = []
    for n, names in enumerate(text.split("|")):
        names = names.split()
        step = bar * EIGHTH // len(names)
        for i, c in enumerate(names):
            out.append((n * bar * EIGHTH + i * step, step, *chord(c)))
    return out


def near(tone, at):
    return min((p for p in range(24, 108) if p % 12 == tone), key=lambda p: abs(p - at))


def clamp_midi(p, lo=24, hi=108):
    while p < lo:
        p += 12
    while p > hi:
        p -= 12
    return p


def varlen(n):
    out = [n & 127]
    while n := n >> 7:
        out.insert(0, n & 127 | 128)
    return bytes(out)


def meta_text(kind, s):
    raw = s.encode("ascii", "replace")
    return (0, 0, bytes([0xFF, kind]) + varlen(len(raw)) + raw)


def build_midi(title, credit, bpm, num, den, ks_sf, ks_mi, tracks, progs, mix, end, tempo_events=None):
    def chunk(events):
        body, now = b"", 0
        for t, _, data in sorted(events, key=lambda e: (e[0], e[1])):
            t = max(now, int(t))
            body += varlen(t - now) + data
            now = t
        body += varlen(max(0, int(end) - now)) + b"\xff\x2f\x00"
        return b"MTrk" + struct.pack(">I", len(body)) + body

    ticks_per_beat = 36 if den == 8 else 24
    head = [
        meta_text(3, title),
        meta_text(2, credit),
        (0, 0, b"\xff\x51\x03" + (60000000 // int(bpm)).to_bytes(3, "big")),
        (0, 0, bytes([0xFF, 0x58, 4, num, {4: 2, 8: 3}[den], ticks_per_beat, 8])),
        (0, 0, bytes([0xFF, 0x59, 2, ks_sf & 0xFF, ks_mi])),
    ]
    if tempo_events:
        for t, tbpm in tempo_events:
            head.append((int(t), 0, b"\xff\x51\x03" + (60000000 // max(30, int(tbpm))).to_bytes(3, "big")))
    chunks = [chunk(head)]
    for name, notes in tracks.items():
        if not notes:
            continue
        ch, vol, pan, rev, chorus = mix[name]
        ev = [
            (0, 0, bytes([0xB0 | ch, 7, vol])),
            (0, 0, bytes([0xB0 | ch, 11, 127])),
            (0, 0, bytes([0xB0 | ch, 10, pan])),
            (0, 0, bytes([0xB0 | ch, 91, rev])),
            (0, 0, bytes([0xB0 | ch, 93, chorus])),
        ]
        for t, p in progs.get(name, []):
            if ch != 9:
                ev.append((int(t), 1, bytes([0xC0 | ch, p])))
        for t, l, p, v in notes:
            p = clamp_midi(int(p))
            v = max(16, min(127, int(v)))
            dur = max(30, int(l))
            ev.append((int(t), 3, bytes([0x90 | ch, p, v])))
            ev.append((int(t) + dur, 2, bytes([0x80 | ch, p, 0])))
        chunks.append(chunk(ev))
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), TPQ) + b"".join(chunks)


def duration_of(end_ticks, bpm, tempo_events=None):
    ev = sorted([(0, bpm)] + (tempo_events or []))
    sec = 0.0
    for i, (t0, b) in enumerate(ev):
        t1 = ev[i + 1][0] if i + 1 < len(ev) else end_ticks
        if t1 > t0:
            sec += (t1 - t0) / TPQ * (60.0 / b)
    return sec


STYLE_PROGS = {
    "musicbox":   dict(second=STRINGS,  chords=HARP,      bass=AC_BASS,     bells=GLOCK,   pad=HALO_PAD),
    "folk":       dict(second=STRINGS,  chords=GUITAR,    bass=AC_BASS,     bells=CELESTA, pad=WARM_PAD),
    "chamber":    dict(second=STRINGS,  chords=HARPSI,    bass=CELLO,       bells=GLOCK,   pad=SLOWSTR),
    "waltz":      dict(second=SLOWSTR,  chords=HARP,      bass=CELLO,       bells=CELESTA, pad=HORN),
    "procession": dict(second=CHOIR,    chords=STRINGS,   bass=PIZZ,        bells=TUBULAR, pad=HORN),
    "sleigh":     dict(second=STRINGS,  chords=PIANO,     bass=FINGER_BASS, bells=GLOCK,   pad=VIBES),
}


def total_beats_seconds(parts, bar, bpm, verses):
    length = sum(len(p[0].split("|")) for p in parts) * bar * EIGHTH
    return (length * verses + 6 * bar * EIGHTH) / TPQ * 60.0 / bpm


def arrange_starlight(song, transpose, leads, style, lift=0):
    name, key, bar, bpm, _, _, parts = song
    B = bar * EIGHTH
    major = not key.endswith("m")
    tonic = (KEY_PC[key] + transpose) % 12
    ks_sf = MAJ_KS[tonic] if major else MIN_KS[tonic]
    sp = STYLE_PROGS[style]

    # Pick verse count to stay comfortably within ~1:25 - 2:55
    est1 = total_beats_seconds(parts, bar, bpm, 1)
    est3 = total_beats_seconds(parts, bar, bpm, 3)
    if est3 < 85:
        verses = min(6, max(4, int(105 / max(est1 * 0.85, 1))))
    elif est3 > 175:
        verses = 2
    else:
        verses = 3
    lead_seq = [leads[i % len(leads)] for i in range(verses)]

    tracks = {k: [] for k in ("lead", "second", "chords", "bass", "pad", "bells", "drums")}
    progs = {
        "lead": [],
        "second": [(0, sp["second"])],
        "chords": [(0, sp["chords"])],
        "bass": [(0, sp["bass"])],
        "pad": [(0, sp["pad"])],
        "bells": [(0, sp["bells"])],
    }

    at = 0
    # 2-bar intro (4 bars for short songs)
    intro_bars = 4 if len(parts[0][0].split("|")) <= 12 else 2
    intro_src = chords_of(parts[-1][1], bar)
    intro_end = sum(c[1] for c in intro_src)
    todo = [([], [(s - (intro_end - intro_bars * B), l, (r + transpose) % 12, [(t + transpose) % 12 for t in ts])
                  for s, l, r, ts in intro_src if s >= intro_end - intro_bars * B], intro_bars * B, -1, 0)]

    for v in range(verses):
        shift = transpose + (lift if (lift and v == verses - 1) else 0)
        for pi, (abc, ch) in enumerate(parts):
            mel, length = parse(abc, key, bar)
            cs = chords_of(ch, bar)
            mel_t = [(s, l, p + shift) for s, l, p in mel]
            cs_t = [(s, l, (r + shift) % 12, [(t + shift) % 12 for t in ts]) for s, l, r, ts in cs]
            todo.append((mel_t, cs_t, length, v, pi))

    # Dynamic energy arc per verse
    def vel_base(v):
        if v < 0:
            return 64
        frac = v / max(verses - 1, 1)
        return int(82 + 24 * frac)

    for mel, cs, length, verse, pi in todo:
        vb = vel_base(verse)
        if verse >= 0:
            lv = lead_seq[verse]
            if pi == 0:
                progs["lead"].append((at, lv))
            high = 12 if lv in HIGH_OCT else (-12 if lv in LOW_OCT else 0)
            for s, l, p in mel:
                beat_pos = (s % B) // EIGHTH
                accent = 10 if beat_pos == 0 else (4 if beat_pos == bar // 2 else -2)
                legato = 0.96 if lv in (FLUTE, OBOE, HORN, CELLO, CHOIR, VOICE_OOH, CLARINET) else 0.90
                tracks["lead"].append((at + s, int(l * legato), p + high, vb + accent))
                # Counter-voice / doubling on later verses
                if verse >= 1 and l >= EIGHTH:
                    c = next(c for c in reversed(cs) if c[0] <= s)
                    low = max((q for q in range(p - 9, p - 2) if q % 12 in c[3]), default=p - 12)
                    if verse == verses - 1 and style in ("procession", "chamber", "sleigh"):
                        tracks["second"].append((at + s, int(l * 0.94), low, vb - 20 + accent // 2))
                    elif style in ("waltz", "folk") and s % (2 * EIGHTH) == 0:
                        tracks["second"].append((at + s, int(l * 0.95), low, vb - 24))
                # Bell shimmer on final verse or Carol of the Bells
                if verse == verses - 1 and s % (2 * EIGHTH) == 0 and l >= 2 * EIGHTH:
                    bp = near(p % 12, 82)
                    tracks["bells"].append((at + s, l, bp, vb - 22))
                elif name == "Carol of the Bells" and verse >= 1 and beat_pos == 0:
                    tracks["bells"].append((at + s, 3 * EIGHTH, near(p % 12, 76), vb - 18))

        # Accompaniment & bass by style
        for s, l, root, tones in cs:
            next_idx = next((i + 1 for i, c in enumerate(cs) if c[0] == s), len(cs))
            next_root = cs[next_idx][2] if next_idx < len(cs) else root
            low = near(root, 40)
            fifth = near(tones[2], low + 5)
            walk = near((root + (2 if next_root > root else -2)) % 12, low + 4) if next_root != root else fifth
            mid = sorted(near(t, 58) for t in tones[:3])
            pad_top = sorted(near(t, 64) for t in tones[:3])
            steps = l // EIGHTH

            # Pad bed (subtle early, fuller later)
            if style in ("musicbox", "waltz", "procession") or verse >= 1:
                pv = max(36, vb - (38 if style == "sleigh" else 30))
                hold = l - 24
                for p in pad_top[:(2 if verse <= 0 else 3)]:
                    tracks["pad"].append((at + s, hold, p, pv))

            # Bass motion
            if style == "waltz":
                tracks["bass"].append((at + s, min(l, 4 * EIGHTH) - 40, low, vb - 16))
                if steps >= 6:
                    tracks["bass"].append((at + s + 4 * EIGHTH, 2 * EIGHTH - 30, fifth, vb - 26))
            elif style == "procession":
                tracks["bass"].append((at + s, min(l, 4 * EIGHTH) - 60, low, vb - 10))
                if steps >= 4:
                    tracks["bass"].append((at + s + 2 * EIGHTH, 2 * EIGHTH - 50, fifth, vb - 22))
                if steps >= 8:
                    tracks["bass"].append((at + s + 4 * EIGHTH, 2 * EIGHTH - 60, low + 12, vb - 16))
                    tracks["bass"].append((at + s + 6 * EIGHTH, 2 * EIGHTH - 50, walk, vb - 20))
            elif style == "sleigh":
                for q in range(0, steps, 2):
                    bp = (low, fifth, low + (12 if q == 4 else 0), walk)[(q // 2) % 4]
                    tracks["bass"].append((at + s + q * EIGHTH, 2 * EIGHTH - 50, bp, vb - 12))
            elif style == "chamber":
                for q in range(0, steps, 2):
                    bp = low if q == 0 else (fifth if q % 4 == 2 else walk)
                    tracks["bass"].append((at + s + q * EIGHTH, 2 * EIGHTH - 70, bp, vb - 18))
            elif style == "folk":
                tracks["bass"].append((at + s, 2 * EIGHTH - 50, low, vb - 14))
                if steps >= 4:
                    tracks["bass"].append((at + s + 2 * EIGHTH, 2 * EIGHTH - 60, fifth, vb - 22))
                if steps >= 6:
                    tracks["bass"].append((at + s + 4 * EIGHTH, 2 * EIGHTH - 60, walk, vb - 24))
            else:  # musicbox
                tracks["bass"].append((at + s, max(2 * EIGHTH, l - 40), low, vb - 24))

            # Chord / arpeggio texture
            if style == "musicbox":
                pat = (0, 2, 1, 2)
                for i in range(0, steps, 1 if steps >= 6 else 2):
                    p = mid[pat[i % len(pat)] % len(mid)]
                    tracks["chords"].append((at + s + i * EIGHTH, 2 * EIGHTH, p, vb - 30))
            elif style == "waltz":
                for i in range(steps):
                    beat = (s // EIGHTH + i) % bar
                    if beat % 3 == 0:
                        tracks["chords"].append((at + s + i * EIGHTH, 3 * EIGHTH - 40, mid[0], vb - 28))
                    else:
                        tracks["chords"].append((at + s + i * EIGHTH, 2 * EIGHTH - 30, mid[beat % len(mid)], vb - 34))
            elif style == "chamber":
                for i in range(steps):
                    p = mid[(0, 1, 2, 1)[i % 4] % len(mid)]
                    tracks["chords"].append((at + s + i * EIGHTH, EIGHTH + 40, p, vb - 26 + (8 if i % 2 == 0 else 0)))
            elif style == "folk":
                for i in range(0, steps, 2):
                    beat = (s // EIGHTH + i) % bar
                    vel = vb - (20 if beat == 0 else 30)
                    for n, p in enumerate(mid):
                        tracks["chords"].append((at + s + i * EIGHTH + n * 16, 2 * EIGHTH - 40, p, vel))
            elif style == "sleigh":
                for i in range(0, steps, 2):
                    vel = vb - (18 if i % 4 == 0 else 28)
                    for p in mid:
                        tracks["chords"].append((at + s + i * EIGHTH, EIGHTH + 50, p, vel))
            else:  # procession
                if verse >= 0:
                    for n, p in enumerate(mid):
                        tracks["chords"].append((at + s + n * 24, l - 40, p, vb - 32))

        # Percussion (tasteful per style!)
        if style == "sleigh":
            for i in range(length // EIGHTH):
                t, beat = at + i * EIGHTH, i % bar
                if beat % 2 == 0:
                    tracks["drums"].append((t, 60, 54, 48 + verse * 6))  # sleigh bells
                else:
                    tracks["drums"].append((t, 60, 42, 28 + verse * 4))  # soft closed hat
                if verse >= 0 and beat == 0:
                    tracks["drums"].append((t, 60, 36, 62 + verse * 8))  # kick
                elif verse >= 1 and beat == (bar // 2):
                    tracks["drums"].append((t, 60, 37, 46 + verse * 6))  # crisp rimshot
        elif style == "folk":
            for i in range(length // EIGHTH):
                t, beat = at + i * EIGHTH, i % bar
                if beat % 2 == 0:
                    tracks["drums"].append((t, 60, 70, 36 + verse * 6))  # maraca/shaker
                if verse >= 1 and beat == 0:
                    tracks["drums"].append((t, 60, 36, 50 + verse * 6))
                if verse >= 1 and bar == 8 and beat == 4:
                    tracks["drums"].append((t, 60, 37, 36 + verse * 4))
        elif style == "procession" and verse >= 1:
            for i in range(0, length // EIGHTH, bar):
                t = at + i * EIGHTH
                tracks["drums"].append((t, 120, 47 if False else 41, 44 + verse * 8))  # low tom pulse
                if i % (2 * bar) == 0:
                    tracks["drums"].append((t, 120, 57, 34 + verse * 4))  # soft suspended cymbal wash

        # Subtle bell mark on phrase start
        if verse >= 0 and pi == 0 and style in ("procession", "musicbox"):
            tracks["bells"].append((at, 3 * TPQ, near(tonic + (lift if lift and verse == verses - 1 else 0), 72), 68))

        at += length

    # Outro chord + gentle ritardando
    final_shift = transpose + lift
    f_root, f_tones = chords_of(parts[-1][1], bar)[-1][2:]
    f_root = (f_root + final_shift) % 12
    f_tones = [(t + final_shift) % 12 for t in f_tones]
    for p in [near(f_root, 40), near(f_root, 52)] + [near(t, 62) for t in f_tones[:3]] + [near(f_root, 74)]:
        tracks["chords"].append((at, 5 * TPQ, p, 78))
        tracks["pad"].append((at, 5 * TPQ, p, 60))
    tracks["bells"].append((at, 5 * TPQ, near(f_root, 84), 76))
    tracks["drums"].append((at, 60, 81, 62))
    tempo_ev = [(at, max(48, int(bpm * 0.82)))]
    end = at + 5 * TPQ

    # Mix calibrated so Starlight Carols sits solidly alongside game SFX & MP3 OSTs
    #         ch, vol, pan, rev, chorus
    mix = dict(
        lead=(0, 126, 64, 78, 22),
        second=(1, 96, 42, 86, 30),
        chords=(2, 102, 84, 72, 18),
        bass=(3, 114, 64, 42, 0),
        pad=(4, 84, 58, 104, 38),
        bells=(5, 92, 96, 110, 26),
        drums=(9, 86, 70, 56, 0),
    )
    den = 8 if (bar == 6 and style in ("folk", "sleigh")) else 4
    num = 6 if den == 8 else {8: 4, 6: 3, 4: 2}[bar]
    credit = CREDITS.get(name, "Traditional") + ". Arranged for SCIT HD Enhanced (MIT)."
    data = build_midi(name, credit, bpm, num, den, ks_sf, 0 if major else 1, tracks, progs, mix, end, tempo_ev)
    return data, duration_of(end, bpm, tempo_ev)


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    out.mkdir(parents=True, exist_ok=True)
    by_name = {s[0]: s for s in SONGS}
    todo = []
    for file, tune, bpm, tr, leads, style, lift in MAIN_PLAN:
        name, key, bar, _, _, _, parts = by_name[tune]
        todo.append((file, (name, key, bar, bpm, leads, style, parts), tr, leads, style, lift))
    for file, tune, bpm, tr, leads, style, lift in HOME:
        name, key, bar, _, _, _, parts = by_name[tune]
        todo.append((file, (name, key, bar, bpm, leads, style, parts), tr, leads, style, lift))
    for file, song, tr, leads, style, lift in todo:
        data, seconds = arrange_starlight(song, tr, leads, style, lift)
        (out / f"{file}.mid").write_bytes(data)
        print(f"{file:48} {len(data):6} B  {int(seconds) // 60}:{int(seconds) % 60:02}  {style:10} bpm={song[3]}")


if __name__ == "__main__":
    main()
