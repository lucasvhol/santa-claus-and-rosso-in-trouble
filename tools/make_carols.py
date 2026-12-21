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
KEYS = {"C": "", "G": "F#", "D": "F# C#", "F": "Bb", "Em": "F#", "Gm": "Bb Eb", "Bb": "Bb Eb"}
KEY_PC = {"C": 0, "D": 2, "F": 5, "G": 7, "Em": 4, "Gm": 7, "Bb": 10}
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

# v92 Machinations (chapters 51-55): 20 more public-domain tunes, one per stage, and the finale. Each melody was taken
# down from a published score and checked note by note against it (Wikipedia's score of the carol, or the Mutopia
# Project's edition for "O Holy Night" and "March of the Wooden Soldiers"); the chords follow the harmony of that score
# where it has one. Bar lengths in eighths: 4 = 2/4, 6 = 3/4 or 6/8 (3/8 written as pairs of bars), 8 = 4/4 or 2/2.
MACHINE_SONGS = [
    ("Il Est Ne", "G", 4, 116, (GLOCK, FLUTE, TRUMPET), "sleigh", [
        ("D2G2|G2BG|D2G2|G4|G2GA|B2cB|A2G2|AFD2|D2G2|G2BG|D2G2|G4|G2A2|B2cB|A2d2|G4",
         "G|G|G|G|G|G|D|D|G|G|G|G|G|G|D7|G"),
        ("B2c2|d2cB|c2e2|d4|B2c2|d2ed|c2B2|B2A2|B2c2|d2cB|c2e2|d4|B2c2|d2ed|c2B2|A4",
         "G|G|D7|G|G|G|G|D7|G|G|D7|G|G|G|D7 G|D7"),
        ("D2G2|G2BG|D2G2|G4|G2GA|B2cB|A2G2|AFD2|D2G2|G2BG|D2G2|G4|G2A2|B2cB|A2d2|G4",
         "G|G|G|G|G|G|D|D|G|G|G|G|G|G|D7|G")]),
    ("Softly Falls the Snow", "G", 6, 100, (FLUTE, HARP, CELESTA), "folk", [
        ("B2BABA|G5z|G2EGFE|D5z|A^GAcBA|G5z|A3/2E/2EFEF|G5z",
         "G|G|C|G|D7|G|Am D7|G")]),
    ("Christmas Is Coming", "C", 8, 120, (CLARINET, GLOCK, PICCOLO), "sleigh", [
        ("C2CDE2CC|EDEFG2z2|cGGGGAGF|E2D2C2GG|EGGGEGGG|CcBAG2GG|EGGGEGGG|A2B2c2z2",
         "C|C|C G7|C G|C|F C|C|G7 C")]),
    ("The Wexford Carol", "G", 6, 92, (HORN, OBOE, FLUTE), "waltz", [
        ("z5D|GG/2F/2G3A|Bcd2zd|cBGD2E|=FG=F2zD|GG/2F/2G3A|Bcd2zB|cdBG2A|GGG2zG|G=fdc2A|_Bc_B3d/2c/2|"
         "B2/3A2/3G2/3GD2E|=FG=F2zD|GG/2F/2G3A|Bcd2zB|cdBG2A|GGG3z",
         "G|G|G|C G|F|G|G|C D|G|G F|Bb|G C|F|G|G|C D|G")]),
    ("Patapan", "Gm", 8, 118, (RECORDER, CLARINET, PICCOLO), "clockwork", [
        ("z4G2G2|d2d2c2d2|B2ABc2A2|d4B4|A4A2B2|A2^F2G2A2|B4GABc|d4cdcB|A4A2B2|A2^F2G2A2|B2ABc2BA|d4A4|G8",
         "Gm|Gm D7|Gm D7|D Gm|D|D|Gm|Gm|D|D|Gm Cm|Gm D|Gm")]),
    ("In Dulci Jubilo", "F", 6, 108, (OBOE, FLUTE, CELESTA), "chamber", [
        ("z4F2|F4F2|A4B2|c4d2|c6|F4F2|A4B2|c4d2|c6|"
         "c4d2|c4B2|A3BAG|F4F2|G4G2|A4G2|F4G2|A6|c4d2|c4B2|A3BAG|F4F2|G4G2|A4G2|F4G2|A6|"
         "D4D2|E4E2|FEFGAB|c6|A4A2|G4G2|F6|F4z2",
         "F|F|F Bb|F Bb|F|F|F Bb|F Bb|F|"
         "F Bb|C7|F C|F|C|F C|Dm C|F|F Bb|C7|F C|F|C|F C|Dm C|F|"
         "Bb|C|F|C|F|C7|F|F")]),
    ("Unto Us Is Born a Son", "C", 8, 112, (VIBES, RECORDER, GLOCK), "clockwork", [
        ("C2D2E2F2|E2D2C4|G2G2A2B2|c4c4|c2d2B2c2|A2G2G2E2|G2F2E2D2|C2D2E2F2|G2F2E2D2|C4C4",
         "C|G C|C G|C|Am G|F C|C G|Am F|C G|C")]),
    ("Coventry Carol", "Gm", 6, 84, (CELLO, OBOE, VOICE_OOH), "chamber", [
        ("G2G2^F2|G4B2|A4G2|^F6|G2A2B2|c2A4|G6|G4d2|c4B2|A4B2|A4G2|^F6|G2^F2G2|c2A4|=B6",
         "Gm Gm D|Gm Gm Bb|F F Gm|D|Gm F Bb|Cm F F|Gm|Gm Gm Bb|F F Bb|Dm Dm Gm|Cm D Eb|D|Gm D Gm|Cm D D|G")]),
    ("March of the Wooden Soldiers", "D", 4, 132, (MUSICBOX, PICCOLO, GLOCK), "musicbox", [
        ("dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|gz/2f/2ez/2d/2|ez3|"
         "dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|ez/2d/2cz/2B/2|Az3",
         "D|G|D|G|D A|D|A7|A|D|G|D|G|D A|D|E7|A"),
        ("AzAz|_B3/2A/2_Bz/2^G/2|AzAz|_B3/2A/2_Bz/2^G/2|AzBz|czcz|dz/2c/2Bz/2A/2|^Gz3|"
         "AzAz|_B3/2A/2_Bz/2^G/2|AzAz|_B3/2A/2_Bz/2^G/2|AzBz|czcz|dz/2c/2Bz/2c/2|Az3",
         "A|Dm|A|Dm|A E|C#|Bm|E|A|Dm|A|Dm|A E|C#|Bm E|A"),
        ("dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|gz/2f/2ez/2d/2|ez3|"
         "dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|ez/2^d/2ez/2f/2|dz3",
         "D|G|D|G|D A|D|A7|A|D|G|D|G|D A|D Bm|G A|D")]),
    ("Ring Little Bell", "F", 4, 112, (GLOCK, CELESTA, CLARINET), "sleigh", [
        ("c2AB|c/2d/2c/2d/2c2|B2Gc|A4|GGAF|A2G2|BBcG|B2A2|GGA=B|c2G2|Adc=B|d2c2|c2AB|c/2d/2c/2d/2c2|B2Gc|A4",
         "F|F|C7|F|C F|F C|C7|C7 F|C G7|C|F G7|G7 C|F|F|C7|F")]),
    ("Gloucestershire Wassail", "G", 6, 132, (MARIMBA, FLUTE, VIBES), "waltz", [
        ("z4D2|G4G2|G2A2B2|c2B2A2|B2d2d2|c2A2A2|A2B2c2|BAGAB2|A4c2|BAGABc|d4dc|B2G2B2|A4GA|B4AB|c4B2|A2G2F2|G4z2",
         "G|G|G|C|G|Am|D|G|D|G|D|G|D|G|C C G|C C D|G")]),
    ("Bring a Torch", "G", 6, 100, (MUSICBOX, CELESTA, FLUTE), "musicbox", [
        ("d2GGFG|ABcB2A|d2GGFG|ABAG2z|d2ddcB|BAGG2F|EFGD2D|c2cB2A|G2zA2z|BcBA2d|B2AG2z|A2zBcB|A2dG3|Gz5",
         "G Em|Am D7|G Em|D7 G|G G|G D|C G|Am7 D7|Em D|G D|D7 Em|C G|D7 G|G")]),
    ("Ding Dong Merrily on High", "Bb", 8, 120, (TRUMPET, CHOIR, HORN), "procession", [
        ("B2B2cBAG|F6F2|G2B2B2A2|B4B4|B2B2cBAG|F6F2|G2B2B2A2|B4B4",
         "Bb Eb|F|Eb F|Bb|Bb Eb|F|Eb F|Bb"),
        ("f3edefd|e3dcdec|d3cBcdB|c3BABcA|B3AGABG|A3GF2F2|G2B2B2A2|B4B4",
         "F Bb|Cm Eb|Bb Gm|F F|Gm Cm|F Gm F Bb|Eb F|Bb")]),
    ("Quem Pastores", "G", 6, 100, (CELESTA, FLUTE, HARP), "waltz", [
        ("G4B2|d4B2|c2d2e2|d2A4|B2c2d2|c2B2A2|G4E2|F2D4|B4c2|d4e2|d4A2|B2G4|c4c2|B2A2G2|G2E2F2|G6",
         "G|G|C G C|D|G C G|Am Am D|G Em|D|Em Am|D D Am|G G D|G|C Am|Em D G|G C D|G")]),
    ("The Holly and the Ivy", "G", 6, 104, (OBOE, HORN, CHOIR), "procession", [
        ("z4G2|GGG2e2|d2B3G|GGG2e2|d4dc|BAG2BB|EED2GA|BcB2A2|G4zG|GGG2e2|d2B2GG|GGG2e2|d4dc|BAG2B2|EED2GA|BcB2A2|G4z2",
         "G|G C|G|G C|D|G|C G|G D|G|G C|G|G C|D|G|C G|G D|G")]),
    ("Sweeter Ring the Bells", "F", 6, 104, (TUBULAR, CELESTA, CHOIR), "waltz", [
        ("A3/2A/2AAGA|c3G3|G3/2G/2GGFG|A4z2|c3/2c/2ccAF|f3d3|c3/2d/2ccBG|F5z|"
         "G3/2G/2GAAA|c3/2B/2GA3|G3/2G/2GAAA|c3/2B/2GA3|c3/2B/2AAGF|f3d3|c3/2d/2ccBG|F5z",
         "F|C|C|F|F|Bb|F C7|F|C F|C7 F|C F|C7 F|F F7|Bb|C C7|F")]),
    ("Come All Ye Shepherds", "F", 6, 132, (FLUTE, TRUMPET, GLOCK), "sleigh", [
        ("c2cAdB|c2cAdB|c2AcGA|F6|c2cAdB|c2cAdB|c2AcGA|F6",
         "F F Bb|F F Bb|F F C7|F|F F Bb|F F Bb|F F C7|F"),
        ("F2AFAc|F2AFGC|F2AFAc|F2AFGC|c2AcGA|F4z2",
         "F Dm F|Bb F C|Dm Dm F|Dm Dm C7|F F C7|F")]),
    ("Resonet in Laudibus", "F", 6, 140, (TRUMPET, HORN, CHOIR), "procession", [
        ("c4A2|F4A2|c4d2|c6|c4A2|F4A2|c4d2|c6|B4B2|B4c2|B4A2|G4A2|c4A2|F4A2|G4F2|G4A2|F4E2|F6|"
         "c4A2|F4A2|c4d2|c6|c4A2|F4A2|c4d2|c6|B4B2|B4c2|B4A2|G4A2|c4A2|F4A2|G4F2|G4A2|F4E2|F6",
         "F|F|F F Bb|F|F|F|F F Bb|F|Bb|Bb Bb C|Bb Bb F|C C F|F|F|C C F|C C F|F F C|F|"
         "F|F|F F Bb|F|F|F|F F Bb|F|Bb|Bb Bb C|Bb Bb F|C C F|F|F|C C F|C C F|F F C|F"),
        ("c6|A6|c6|A6|F4G2|A4B2|A4G2|A6|F4G2|A4B2|A4G2|A4A2|F4E2|F6",
         "F|F|F|F|F F C|F F Bb|F F C|F|Dm Dm C|F F Bb|F F C|F|F F C|F"),
        ("c4c2|c4c2|f4e2|d4c2|f4e2|d4c2|c4=B2|c6|F4G2|A4B2|c4B2|A4G2|A4G2|F4E2|F6",
         "F|F|F F C|Bb Bb F|F F C|Bb Bb F|C C G7|C|F F C|F F Bb|F F C7|F F C|F F C|F F C|F")]),
    ("Lo How a Rose", "F", 8, 76, (CELESTA, VOICE_OOH, HARP), "musicbox", [
        ("z4c4|c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4c4|c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4z2A2|G2E2F2D2|C4z2c2|"
         "c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4z4",
         "F|F F Bb F|C Dm|Bb Bb F C|Dm C|F F|F F Bb F|C Dm|Bb Bb F C|Dm C|F F|Gm Am F G|C|"
         "C F Bb F|C Dm|Gm Gm F Gm|C C|F")]),
    ("O Holy Night", "C", 8, 64, (HORN, CHOIR, TRUMPET), "procession", [
        ("z2z3/2E/2E7/2G/2|G7/2G/2A3/2A/2F3/2A/2|c4Gz/2G/2E3/2D/2|C2E3/2F/2G2F3/2D/2|C4z4|"
         "z4E2E3/2E/2|G7/2G/2A3/2A/2F3/2A/2|c4Gz/2G/2^F3/2E/2|B2G3/2A/2B2c3/2B/2|E4z2z3/2G/2|"
         "G2A2D2G2|A3/2G/2c3/2E/2A2Gz/2G/2|G2A2D2G2|A3/2G/2c3/2E/2G3z|"
         "c6B3/2A/2|B15/2B/2|d11/2A/2A3/2A/2|c4c2z3/2c/2|e4d7/2G/2|c6B3/2A/2|G11/2G/2A3/2G/2|G6z3/2c/2|"
         "d15/2G/2|e6d2|c4B2c3/2d/2|c8",
         "C|C F|C|G7|C|C|C F|C D7|Em|Em|G|C|G|C|Am|Em|Dm|Am|C G7|C Dm|C G|C|G G7|C Dm|C G7|C")]),
]
SONGS = SONGS + MACHINE_SONGS

# Who wrote the tune (all long out of copyright; arrangements are the mod's own).
CREDITS = {
    "Il Est Ne": "French traditional, published 1862",
    "Softly Falls the Snow": "Eduard Ebel, 1895 (Leise rieselt der Schnee)",
    "Christmas Is Coming": "English traditional round",
    "The Wexford Carol": "Irish traditional",
    "Patapan": "Burgundian traditional; words Bernard de La Monnoye, 1720",
    "In Dulci Jubilo": "German, 14th century",
    "Unto Us Is Born a Son": "Piae Cantiones, 1582",
    "Coventry Carol": "English, 16th century",
    "March of the Wooden Soldiers": "Pyotr Ilyich Tchaikovsky, 1878 (Op. 39 No. 5)",
    "Ring Little Bell": "German traditional (Kling, Gloeckchen), 19th century",
    "Gloucestershire Wassail": "English traditional",
    "Bring a Torch": "French, 17th century",
    "Ding Dong Merrily on High": "Thoinot Arbeau, 1589",
    "Quem Pastores": "German, 14th century",
    "The Holly and the Ivy": "English traditional",
    "Sweeter Ring the Bells": "Thuringian folk melody, 19th century (Suesser die Glocken nie klingen)",
    "Come All Ye Shepherds": "Bohemian traditional (Kommet, ihr Hirten)",
    "Resonet in Laudibus": "German, 14th century",
    "Lo How a Rose": "German, 1599; harmony Michael Praetorius, 1609",
    "O Holy Night": "Adolphe Adam, 1847",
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

# v92 Machinations (chapters 51-55, four stages each): one tune per stage, a colour per chapter. 51 the first shift on
# the factory floor (sleigh / folk), 52 the clock room (clockwork / chamber), 53 the candy works (music box / sleigh /
# waltz), 54 the bell tower (procession / waltz), 55 the last run to midnight (lifts into the last verse).
# file, tune, bpm, transpose, leads, style, lift
MACHINE_PLAN = [
    ("Machinations 01 - Il Est Ne",                   "Il Est Ne",                    116,  0, (GLOCK, FLUTE, TRUMPET),       "sleigh",     0),
    ("Machinations 02 - Softly Falls the Snow",       "Softly Falls the Snow",         84, -2, (FLUTE, HARP, CELESTA),        "folk",       0),
    ("Machinations 03 - Christmas Is Coming",         "Christmas Is Coming",          120,  0, (CLARINET, GLOCK, PICCOLO),    "sleigh",     0),
    ("Machinations 04 - The Wexford Carol",           "The Wexford Carol",             92,  2, (HORN, OBOE, FLUTE),           "waltz",      0),
    ("Machinations 05 - Patapan",                     "Patapan",                      118,  0, (RECORDER, CLARINET, PICCOLO), "clockwork",  0),
    ("Machinations 06 - In Dulci Jubilo",             "In Dulci Jubilo",              108,  2, (OBOE, FLUTE, CELESTA),        "chamber",    0),
    ("Machinations 07 - Unto Us Is Born a Son",       "Unto Us Is Born a Son",        112,  2, (VIBES, RECORDER, GLOCK),      "clockwork",  0),
    ("Machinations 08 - Coventry Carol",              "Coventry Carol",                84,  0, (CELLO, OBOE, VOICE_OOH),      "chamber",    0),
    ("Machinations 09 - March of the Wooden Soldiers","March of the Wooden Soldiers", 132,  0, (MUSICBOX, PICCOLO, GLOCK),    "musicbox",   0),
    ("Machinations 10 - Ring Little Bell",            "Ring Little Bell",             112,  0, (GLOCK, CELESTA, CLARINET),    "sleigh",     0),
    ("Machinations 11 - Gloucestershire Wassail",     "Gloucestershire Wassail",      132,  0, (MARIMBA, FLUTE, VIBES),       "waltz",      0),
    ("Machinations 12 - Bring a Torch",               "Bring a Torch",                100, -7, (MUSICBOX, CELESTA, FLUTE),    "musicbox",   0),
    ("Machinations 13 - Ding Dong Merrily on High",   "Ding Dong Merrily on High",    120,  0, (TRUMPET, CHOIR, HORN),        "procession", 0),
    ("Machinations 14 - Quem Pastores",               "Quem Pastores",                100,  1, (CELESTA, FLUTE, HARP),        "waltz",      0),
    ("Machinations 15 - The Holly and the Ivy",       "The Holly and the Ivy",        104,  0, (OBOE, HORN, CHOIR),           "procession", 0),
    ("Machinations 16 - Sweeter Ring the Bells",      "Sweeter Ring the Bells",       104,  0, (TUBULAR, CELESTA, CHOIR),     "waltz",      0),
    ("Machinations 17 - Come All Ye Shepherds",       "Come All Ye Shepherds",        132,  2, (FLUTE, TRUMPET, GLOCK),       "sleigh",     0),
    ("Machinations 18 - Resonet in Laudibus",         "Resonet in Laudibus",          140,  0, (TRUMPET, HORN, CHOIR),        "procession", 1),
    ("Machinations 19 - Lo How a Rose",               "Lo How a Rose",                 76, -2, (CELESTA, VOICE_OOH, HARP),    "musicbox",   0),
    ("Machinations 20 - O Holy Night",                "O Holy Night",                  68,  0, (HORN, CHOIR, TRUMPET),        "procession", 2),
]
# Played when the last Machinations stage is done: the toy soldiers' march on a music box that slowly runs down.
MACHINE_FINALE = ("Machinations Finale - Wind-Up Soldiers", "March of the Wooden Soldiers", 120, 0,
                  (MUSICBOX, CELESTA, GLOCK), "musicbox", 0)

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
    # v92 Machinations: a ticking workshop. Harpsichord eighths, a Marimba counter-line, Pizzicato bass, Music Box bells
    # and woodblock ticks.
    "clockwork":  dict(second=MARIMBA,  chords=HARPSI,    bass=PIZZ,        bells=MUSICBOX, pad=SLOWSTR),
}


def unwind_tempo(start, end, bpm, bar_ticks):
    """A wind-up toy running down: the tempo falls a little more every bar from start to end (v92 finales)."""
    out, t = [], start
    span = max(end - start, 1)
    while t < end:
        x = (t - start) / span
        out.append((t, max(40, int(bpm * (1.0 - 0.42 * x ** 1.6)))))
        t += bar_ticks
    return out


def total_beats_seconds(parts, bar, bpm, verses):
    length = sum(len(p[0].split("|")) for p in parts) * bar * EIGHTH
    return (length * verses + 6 * bar * EIGHTH) / TPQ * 60.0 / bpm


def arrange_starlight(song, transpose, leads, style, lift=0, unwind=False):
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

    last_verse_at = None
    for mel, cs, length, verse, pi in todo:
        vb = vel_base(verse)
        if verse == verses - 1 and pi == 0:
            last_verse_at = at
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
                    elif style == "clockwork" and l >= 2 * EIGHTH:
                        # Marimba answers a held note an eighth later, a chord tone below: gears meshing
                        tracks["second"].append((at + s + EIGHTH, l - EIGHTH - 20, low, vb - 26))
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
            elif style == "clockwork":
                # Plucked root and fifth on every beat, short like a pendulum's swing
                for q in range(0, steps, 2):
                    bp = low if (q // 2) % 2 == 0 else fifth
                    tracks["bass"].append((at + s + q * EIGHTH, EIGHTH, bp, vb - (10 if q == 0 else 18)))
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
            elif style == "clockwork":
                # Harpsichord eighths turning over like a gear train: low, top, middle, top
                for i in range(steps):
                    p = mid[(0, 2, 1, 2)[i % 4] % len(mid)]
                    tracks["chords"].append((at + s + i * EIGHTH, EIGHTH - 20, p, vb - 28 + (6 if i % 2 == 0 else 0)))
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
        elif style == "clockwork":
            for i in range(0, length // EIGHTH, 2):
                t, beat = at + i * EIGHTH, i % bar
                tracks["drums"].append((t, 50, 76 if (i // 2) % 2 == 0 else 77, 40 + max(verse, 0) * 5))  # tick, tock
                if verse >= 1 and beat == 0:
                    tracks["drums"].append((t, 60, 75, 34 + verse * 4))  # claves on the bar: the escapement
                if verse == verses - 1 and beat == 0 and (i // bar) % 2 == 0:
                    tracks["drums"].append((t, 90, 81, 36))  # open triangle every other bar

        # Subtle bell mark on phrase start
        if verse >= 0 and pi == 0 and style in ("procession", "musicbox", "clockwork"):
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
    if unwind and last_verse_at is not None:
        tempo_ev = unwind_tempo(last_verse_at, at, bpm, B)
        tempo_ev.append((at, max(36, int(tempo_ev[-1][1] * 0.78))))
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
    for file, tune, bpm, tr, leads, style, lift in HOME + MACHINE_PLAN + [MACHINE_FINALE]:
        name, key, bar, _, _, _, parts = by_name[tune]
        todo.append((file, (name, key, bar, bpm, leads, style, parts), tr, leads, style, lift))
    for file, song, tr, leads, style, lift in todo:
        data, seconds = arrange_starlight(song, tr, leads, style, lift, unwind=file == MACHINE_FINALE[0])
        (out / f"{file}.mid").write_bytes(data)
        print(f"{file:48} {len(data):6} B  {int(seconds) // 60}:{int(seconds) % 60:02}  {style:10} bpm={song[3]}")


if __name__ == "__main__":
    main()
