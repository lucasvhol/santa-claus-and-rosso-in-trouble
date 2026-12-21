"""Writes Nocturne Carols (assets/carols/Winter *.mid): calm, mysterious, dark minor-mode versions of the public-domain
carols from tools/make_carols.py.

Key improvements over v69/v80:
- Harmonic minor cadence handling: keeps V / V7 dominants major so melodies keep eerie classical tension instead of flat v.
- Five distinct nocturnal palettes (belltower, cathedral, clockwork, tundra, strings) instead of one tubular/harp/strings floor.
- Subtle, calm, mysterious percussion (distant heartbeat pulse, hushed cymbal swells, whisper-soft wind shaker).
- Dynamic phrasing arcs and calibrated loudness so pieces feel atmospheric without sounding buried under SFX.
- Balanced durations (no 5:51 drags).

Run from repository root: python tools/make_laments.py [folder] [filter...]
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_carols as mc

TPQ, EIGHTH = mc.TPQ, mc.EIGHTH
CELESTA, GLOCK, MUSICBOX, VIBES, TUBULAR = mc.CELESTA, mc.GLOCK, mc.MUSICBOX, mc.VIBES, mc.TUBULAR
PIZZ, CELLO, TREMOLO, HARP, STRINGS, SLOWSTR = mc.PIZZ, mc.CELLO, mc.TREMOLO, mc.HARP, mc.STRINGS, mc.SLOWSTR
CHOIR, VOICE_OOH, HORN, FLUTE, CLARINET, OBOE, RECORDER = mc.CHOIR, mc.VOICE_OOH, mc.HORN, mc.FLUTE, mc.CLARINET, mc.OBOE, mc.RECORDER
WARM_PAD, BOWED_PAD, HALO_PAD, CRYSTAL, SYNTHSTR = mc.WARM_PAD, mc.BOWED_PAD, mc.HALO_PAD, mc.CRYSTAL, mc.SYNTHSTR
ORGAN_CHURCH = 19

# file name, tune, bpm, transpose semitones, (verse1 lead, verse2 lead), pad, manner
#   belltower : eerie celesta/glock/crystal ring + high ticking echo + glass pad (Carol of the Bells style)
#   cathedral : voice oohs/choir + organ/bowed drone + single distant bell + sparse deep swell
#   clockwork : music box + soft pizzicato clock pulse + delicate echo
#   tundra    : horn/flute distant calls + halo pad + slow glassy harp + soft wind wash
#   strings   : cello/slow strings lament + vibes shimmer + subtle heartbeat pulse
PIECES = [
    ("Winter 01 - The First Noel",                 "The First Noel",                  64, -2, (MUSICBOX, VOICE_OOH),  SLOWSTR,   "clockwork"),
    ("Winter 02 - O Come O Come Emmanuel",       "O Come O Come Emmanuel",          58, -4, (VOICE_OOH, HORN),      BOWED_PAD, "cathedral"),
    ("Winter 03 - Carol of the Bells",           "Carol of the Bells",              88, -2, (CELESTA, GLOCK),       SLOWSTR,   "belltower"),
    ("Winter 04 - Silent Night",                 "Silent Night",                    50,  0, (CELESTA, MUSICBOX),    HALO_PAD,  "tundra"),
    ("Winter 05 - Greensleeves",                 "Greensleeves",                    70, -5, (FLUTE, CELESTA),       STRINGS,   "tundra"),
    ("Winter 06 - God Rest Ye Merry Gentlemen",  "God Rest Ye Merry Gentlemen",     74, -3, (CELESTA, OBOE),        BOWED_PAD, "clockwork"),
    ("Winter 07 - We Three Kings",               "We Three Kings",                  78,  2, (OBOE, VIBES),          SLOWSTR,   "belltower"),
    ("Winter 08 - Away in a Manger",             "Away in a Manger",                58,  2, (MUSICBOX, CELESTA),    HALO_PAD,  "clockwork"),
    ("Winter 09 - Angels We Have Heard on High", "Angels We Have Heard on High",    68, -3, (HORN, CHOIR),          SLOWSTR,   "cathedral"),
    ("Winter 10 - O Come All Ye Faithful",       "O Come All Ye Faithful",          62, -5, (VIBES, GLOCK),         BOWED_PAD, "belltower"),
    ("Winter 11 - Hark the Herald Angels Sing",  "Hark the Herald Angels Sing",     66, -2, (HORN, VIBES),          SLOWSTR,   "strings"),
    ("Winter 12 - Auld Lang Syne",               "Auld Lang Syne",                  56, -4, (MUSICBOX, CELLO),      WARM_PAD,  "strings"),
    ("Winter 13 - Good King Wenceslas",          "Good King Wenceslas",             68, -2, (CLARINET, CELESTA),    HALO_PAD,  "tundra"),
    ("Winter 14 - While Shepherds Watched",      "While Shepherds Watched",         60,  0, (VOICE_OOH, GLOCK),     WARM_PAD,  "cathedral"),
    ("Winter 15 - O Christmas Tree",             "O Christmas Tree",                58, -3, (CELESTA, CELLO),       SLOWSTR,   "strings"),
    ("Winter 16 - I Saw Three Ships",            "I Saw Three Ships",               76, -4, (FLUTE, CELESTA),       BOWED_PAD, "tundra"),
    ("Winter 17 - Joy to the World",             "Joy to the World",                56, -2, (CRYSTAL, CELESTA),     HALO_PAD,  "belltower"),
    ("Winter 18 - We Wish You a Merry Christmas","We Wish You a Merry Christmas",   72, -5, (MUSICBOX, VIBES),      SLOWSTR,   "clockwork"),
    ("Winter 19 - Jingle Bells",                 "Jingle Bells",                    68, -3, (CELESTA, CRYSTAL),     WARM_PAD,  "belltower"),
    ("Winter 20 - Deck the Halls",               "Deck the Halls",                  72, -1, (MUSICBOX, GLOCK),      SLOWSTR,   "clockwork"),
    ("Winter 21 - Jolly Old Saint Nicholas",     "Jolly Old Saint Nicholas",        62, -4, (CELESTA, HORN),        WARM_PAD,  "strings"),
    ("Winter 22 - Santa Comes Tomorrow",         "Santa Comes Tomorrow",            64, -2, (VOICE_OOH, MUSICBOX),  HALO_PAD,  "cathedral"),
]

# Dedicated Nocturne Homeward (20) + Finale (1): deeper keys, flipped nocturnal palettes & fresh leads so
# Homeward is a haunting return journey rather than offset repeats of Main.
FINALE_PIECE = (
    "Winter Finale - Joy to the World", "Joy to the World", 58, -4, (HORN, CHOIR), BOWED_PAD, "cathedral"
)

HOME_PIECES = [
    ("Winter Home 01 - God Rest Ye Merry Gentlemen",  "God Rest Ye Merry Gentlemen",   70,  2, (HORN, CELESTA),       BOWED_PAD, "cathedral"),
    ("Winter Home 02 - O Come O Come Emmanuel",       "O Come O Come Emmanuel",        62, -1, (OBOE, MUSICBOX),      HALO_PAD,  "clockwork"),
    ("Winter Home 03 - Carol of the Bells",           "Carol of the Bells",            82,  2, (MUSICBOX, VIBES),     WARM_PAD,  "strings"),
    ("Winter Home 04 - Deck the Halls",               "Deck the Halls",                68,  3, (FLUTE, CELESTA),      BOWED_PAD, "tundra"),
    ("Winter Home 05 - Away in a Manger",             "Away in a Manger",              54, -2, (CRYSTAL, GLOCK),      SLOWSTR,   "belltower"),
    ("Winter Home 06 - Angels We Have Heard on High", "Angels We Have Heard on High",  64,  1, (CELLO, VIBES),        WARM_PAD,  "strings"),
    ("Winter Home 07 - Hark the Herald Angels Sing",  "Hark the Herald Angels Sing",   62,  3, (CLARINET, GLOCK),     HALO_PAD,  "tundra"),
    ("Winter Home 08 - Greensleeves",                 "Greensleeves",                  66, -1, (MUSICBOX, CELLO),     SLOWSTR,   "clockwork"),
    ("Winter Home 09 - O Christmas Tree",             "O Christmas Tree",              56,  2, (VOICE_OOH, GLOCK),    BOWED_PAD, "cathedral"),
    ("Winter Home 10 - Good King Wenceslas",          "Good King Wenceslas",           64,  3, (CRYSTAL, VIBES),      SLOWSTR,   "belltower"),
    ("Winter Home 11 - We Three Kings",               "We Three Kings",                72, -3, (VOICE_OOH, FLUTE),    HALO_PAD,  "tundra"),
    ("Winter Home 12 - I Saw Three Ships",            "I Saw Three Ships",             72,  1, (MUSICBOX, CELESTA),   SLOWSTR,   "clockwork"),
    ("Winter Home 13 - We Wish You a Merry Christmas","We Wish You a Merry Christmas", 68, -2, (HORN, CELLO),         WARM_PAD,  "strings"),
    ("Winter Home 14 - While Shepherds Watched",      "While Shepherds Watched",       64,  3, (CRYSTAL, CELESTA),    SLOWSTR,   "belltower"),
    ("Winter Home 15 - O Come All Ye Faithful",       "O Come All Ye Faithful",        58, -1, (FLUTE, VOICE_OOH),    BOWED_PAD, "tundra"),
    ("Winter Home 16 - Jingle Bells",                 "Jingle Bells",                  64,  2, (MUSICBOX, OBOE),      SLOWSTR,   "clockwork"),
    ("Winter Home 17 - Jolly Old Saint Nicholas",     "Jolly Old Saint Nicholas",      60,  1, (VOICE_OOH, HORN),     BOWED_PAD, "cathedral"),
    ("Winter Home 18 - Joy to the World",             "Joy to the World",              54,  2, (CELLO, HORN),         WARM_PAD,  "strings"),
    ("Winter Home 19 - Santa Comes Tomorrow",         "Santa Comes Tomorrow",          60,  3, (OBOE, CELESTA),       HALO_PAD,  "tundra"),
    ("Winter Home 20 - Silent Night",                 "Silent Night",                  48, -3, (VOICE_OOH, MUSICBOX), BOWED_PAD, "cathedral"),
]

# v92 Machinations (chapters 51-55): the 20 tunes of make_carols.MACHINE_SONGS, one per stage. 51 tundra / strings,
# 52 the clock room (clockwork / belltower), 53 tundra / belltower, 54 the bell tower (belltower / cathedral),
# 55 clockwork / strings / tundra, ending in the cathedral at midnight.
MACHINE_PIECES = [
    ("Winter Machinations 01 - Il Est Ne",                    "Il Est Ne",                    66, -2, (FLUTE, CELESTA),      HALO_PAD,  "tundra"),
    ("Winter Machinations 02 - Softly Falls the Snow",        "Softly Falls the Snow",        60,  2, (CLARINET, VIBES),     SLOWSTR,   "strings"),
    ("Winter Machinations 03 - Christmas Is Coming",          "Christmas Is Coming",          72,  2, (OBOE, CELESTA),       HALO_PAD,  "tundra"),
    ("Winter Machinations 04 - The Wexford Carol",            "The Wexford Carol",            62,  0, (HORN, CELLO),         WARM_PAD,  "strings"),
    ("Winter Machinations 05 - Patapan",                      "Patapan",                      76, -2, (MUSICBOX, OBOE),      SLOWSTR,   "clockwork"),
    ("Winter Machinations 06 - In Dulci Jubilo",              "In Dulci Jubilo",              72,  2, (CELESTA, GLOCK),      BOWED_PAD, "belltower"),
    ("Winter Machinations 07 - Unto Us Is Born a Son",        "Unto Us Is Born a Son",        70, -1, (VIBES, MUSICBOX),     WARM_PAD,  "clockwork"),
    ("Winter Machinations 08 - Coventry Carol",               "Coventry Carol",               56,  0, (CELLO, VOICE_OOH),    BOWED_PAD, "strings"),
    ("Winter Machinations 09 - March of the Wooden Soldiers", "March of the Wooden Soldiers", 92, -2, (CELESTA, CRYSTAL),    SLOWSTR,   "belltower"),
    ("Winter Machinations 10 - Ring Little Bell",             "Ring Little Bell",             64,  2, (FLUTE, CELESTA),      HALO_PAD,  "tundra"),
    ("Winter Machinations 11 - Gloucestershire Wassail",      "Gloucestershire Wassail",      84, -3, (GLOCK, VIBES),        WARM_PAD,  "belltower"),
    ("Winter Machinations 12 - Bring a Torch",                "Bring a Torch",                66,  2, (OBOE, MUSICBOX),      BOWED_PAD, "tundra"),
    ("Winter Machinations 13 - Ding Dong Merrily on High",    "Ding Dong Merrily on High",    74, -3, (CELESTA, GLOCK),      SLOWSTR,   "belltower"),
    ("Winter Machinations 14 - Quem Pastores",                "Quem Pastores",                58,  3, (VOICE_OOH, HORN),     BOWED_PAD, "cathedral"),
    ("Winter Machinations 15 - The Holly and the Ivy",        "The Holly and the Ivy",        70, -2, (CRYSTAL, CELESTA),    HALO_PAD,  "belltower"),
    ("Winter Machinations 16 - Sweeter Ring the Bells",       "Sweeter Ring the Bells",       60, -3, (VOICE_OOH, GLOCK),    WARM_PAD,  "cathedral"),
    ("Winter Machinations 17 - Come All Ye Shepherds",        "Come All Ye Shepherds",        84,  1, (MUSICBOX, FLUTE),     SLOWSTR,   "clockwork"),
    ("Winter Machinations 18 - Resonet in Laudibus",          "Resonet in Laudibus",          92, -1, (HORN, CELLO),         WARM_PAD,  "strings"),
    ("Winter Machinations 19 - Lo How a Rose",                "Lo How a Rose",                54,  2, (CELESTA, VOICE_OOH),  HALO_PAD,  "tundra"),
    ("Winter Machinations 20 - O Holy Night",                 "O Holy Night",                 52, -3, (VOICE_OOH, HORN),     BOWED_PAD, "cathedral"),
]
# The toy soldiers' march on a music box that runs down, after the last Machinations stage.
MACHINE_FINALE = ("Winter Machinations Finale - Wind-Up Soldiers", "March of the Wooden Soldiers", 96, 0,
                  (MUSICBOX, CELESTA), SLOWSTR, "clockwork")

ALL_PIECES = PIECES + [FINALE_PIECE] + HOME_PIECES + MACHINE_PIECES + [MACHINE_FINALE]


def to_minor_harmonic(pitch, tonic, is_dominant):
    """Map major pitch into parallel minor, keeping the raised leading tone (major 7th) on dominant chords."""
    d = (pitch - tonic) % 12
    if d in (4, 9):
        return pitch - 1
    if d == 11 and not is_dominant:
        return pitch - 1
    return pitch


def arrange_nocturne(piece, unwind=False):
    file, tune, bpm, move, (first, second), pad, manner = piece
    name, key, bar, _, _, _, parts = next(s for s in mc.SONGS if s[0] == tune)
    major = not key.endswith("m")
    tonic = mc.KEY_PC[key]
    home = (tonic + move) % 12
    ks_sf = mc.MIN_KS[home]
    B = bar * EIGHTH

    # Check whether a chord is the dominant V / V7 of this major key (to preserve harmonic minor pull)
    def is_dom(root):
        return major and ((root - tonic) % 12 == 7)

    def fix_chord(root, tones):
        if not major:
            return (root + move) % 12, [(t + move) % 12 for t in tones[:3]]
        dom = is_dom(root)
        r = to_minor_harmonic(60 + (root - tonic) % 12 + tonic, tonic, dom)
        ts = [to_minor_harmonic(60 + (t - tonic) % 12 + tonic, tonic, dom) for t in tones[:3]]
        return (r + move) % 12, [(t + move) % 12 for t in ts]

    # Pick duration sensibly (~1:25 - 2:55). Jingle Bells has 2 long parts so 1 verse + bridge + reprise is ~2:20!
    part_bars = sum(len(p[0].split("|")) for p in parts)
    est2 = (part_bars * 2 + 6) * bar * EIGHTH / TPQ * 60.0 / bpm
    verses = 1 if est2 > 220 else (3 if est2 < 85 else 2)

    tr = {k: [] for k in ("lead", "echo", "pad", "bass", "accent", "bell", "drums")}
    at = 0
    # Atmospheric intro: hollow fifth floor + distant chime
    intro = 2 * B
    for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45), mc.near(home, 50)):
        tr["pad"].append((0, intro - 20, p, 52))
    tr["bell"].append((B // 2, 3 * TPQ, mc.near(home, 72), 62))
    tr["drums"].append((0, 120, 57, 30))  # whisper suspended cymbal wash
    at = intro

    last_at = at
    for verse in range(verses):
        last_at = at
        voice = first if verse % 2 == 0 else second
        tr_name = "lead" if verse % 2 == 0 else "echo"
        other_name = "echo" if verse % 2 == 0 else "lead"
        lead_up = 12 if voice in (MUSICBOX, CELESTA, GLOCK, VIBES, CRYSTAL) else (-12 if voice == CELLO else 0)
        # Healthy dynamic contour: calm verse 1 -> fuller haunted verse 2 -> hushed return
        dyn = 80 if verse == 0 else (94 if verse == 1 else 76)

        for pi, (abc, ch) in enumerate(parts):
            mel, length = mc.parse(abc, key, bar)
            cs = mc.chords_of(ch, bar)
            for s, l, p in mel:
                c = next(c for c in reversed(cs) if c[0] <= s)
                dom = is_dom(c[2])
                q = (to_minor_harmonic(p, tonic, dom) + move) if major else (p + move)
                beat_pos = (s % B) // EIGHTH
                accent = 8 if beat_pos == 0 else (2 if beat_pos == bar // 2 else -4)
                legato = 1.0 if manner in ("cathedral", "tundra", "strings") else 0.94
                tr[tr_name].append((at + s, int(l * legato), q + lead_up, dyn + accent))

                # Signature mysterious echo / counter-shimmer
                if manner == "belltower" and l >= EIGHTH:
                    tr[other_name].append((at + s + 3 * EIGHTH, int(l * 0.88), q + (24 if lead_up <= 0 else 12), dyn - 34))
                elif manner == "clockwork" and l >= 2 * EIGHTH:
                    tr[other_name].append((at + s + 2 * EIGHTH, int(l * 0.72), q + (12 if lead_up <= 0 else 0), dyn - 38))
                elif manner == "cathedral" and verse >= 1 and beat_pos == 0 and l >= 2 * EIGHTH:
                    tr["bell"].append((at + s, l * 2, q + 12, dyn - 28))
                elif manner == "tundra" and verse >= 1 and beat_pos == 0:
                    _, ts_n = fix_chord(c[2], c[3])
                    tr[other_name].append((at + s, int(l * 1.15), mc.near(ts_n[2], 68), dyn - 36))

            # Harmonic bed & texture
            for s, l, root, tones in cs:
                r, ts = fix_chord(root, tones)
                low = mc.near(r, 38 if manner != "belltower" else 43)
                fifth = mc.near(ts[2], low + 7)
                third = mc.near(ts[1], 62)
                steps = l // EIGHTH

                # Bass + pad (hollow open fifth in verse 1, tense minor/major third enters in verse 2)
                tr["bass"].append((at + s, l - 24, low, 62 + (8 if verse >= 1 else 0)))
                tr["pad"].append((at + s, l - 24, fifth, 48 + (8 if verse >= 1 else 0)))
                tr["pad"].append((at + s, l - 24, mc.near(r, 57), 44 + (8 if verse >= 1 else 0)))
                if verse >= 1:
                    tr["pad"].append((at + s, l - 24, third, 50))

                ladder = sorted({mc.near(t, c) for t in ts for c in (52, 64, 76)})
                if manner == "clockwork":
                    # Quiet ticking pizzicato clock pulse
                    for i in range(0, steps, 2):
                        idx = ((s // EIGHTH + i) // 2) % len(ladder)
                        tr["accent"].append((at + s + i * EIGHTH, EIGHTH + 40, ladder[idx], 48 + (6 if i == 0 else 0)))
                elif manner == "tundra":
                    # Slow glassy harp arpeggio
                    for i in range(0, steps, 2):
                        k = ((s // EIGHTH + i) // 2) % (2 * len(ladder) - 2)
                        k = k if k < len(ladder) else 2 * len(ladder) - 2 - k
                        tr["accent"].append((at + s + i * EIGHTH, 3 * EIGHTH, ladder[k], 46 + (8 if verse >= 1 else 0)))
                elif manner == "belltower":
                    if s % B == 0:
                        tr["bell"].append((at + s, min(l, B), mc.near(ts[2], 79), 52))
                    if verse >= 1:
                        for i in range(0, steps, 3):
                            tr["accent"].append((at + s + i * EIGHTH, 2 * EIGHTH, mc.near(ts[i % len(ts)], 64), 44))
                elif manner == "cathedral":
                    if s % B == 0:
                        tr["accent"].append((at + s, B - 20, mc.near(r, 52), 46 + verse * 6))
                elif manner == "strings":
                    # Subtle tremolo/vibes swell on chord changes
                    for i in range(0, steps, 4):
                        tr["accent"].append((at + s + i * EIGHTH, 4 * EIGHTH - 30, mc.near(ts[(i // 4) % len(ts)], 66), 44 + verse * 6))

            # Subtle, calm, mysterious percussion
            bars_here = length // B
            for bi in range(bars_here):
                bt = at + bi * B
                if manner == "belltower" and verse >= 1 and bi % 2 == 0:
                    tr["drums"].append((bt, 80, 41, 32 + verse * 4))          # distant muffled tom
                elif manner == "cathedral" and bi % 4 == 0:
                    tr["drums"].append((bt, 120, 41, 38 + verse * 6))         # deep solemn thud
                    if verse >= 1 and bi == 0:
                        tr["drums"].append((bt, 120, 57, 30))                 # soft cymbal swell
                elif manner == "clockwork":
                    for e in range(0, bar, 2):
                        tr["drums"].append((bt + e * EIGHTH, 40, 76 if e == 0 else 77, 22 if e == 0 else 16))  # faint woodblock clock tick
                elif manner == "tundra" and bi % 2 == 0:
                    tr["drums"].append((bt, 90, 70, 22 + verse * 4))          # faint wind-brush shaker
                    if verse >= 1 and bi % 4 == 0:
                        tr["drums"].append((bt, 120, 57, 24))
                elif manner == "strings" and verse >= 1 and bi % 2 == 0:
                    tr["drums"].append((bt, 80, 36, 36))                      # slow heartbeat pulse
                    if bar >= 6:
                        tr["drums"].append((bt + 2 * EIGHTH, 80, 36, 26))

            if verse >= 1 or len(parts) == 1:
                tr["bell"].append((at, 3 * TPQ, mc.near(home, 60), 58))
            at += length

        if verse < verses - 1:
            # 1-bar dark breathing space between verses
            for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45), mc.near(home, 57)):
                tr["pad"].append((at, B - 20, p, 48))
            tr["drums"].append((at, 120, 57, 26))
            at += B

    # Haunting open-fifth + soft third fade outro with gentle ritardando
    for p in (mc.near(home, 38), mc.near((home + 7) % 12, 45), mc.near(home, 57), mc.near((home + 7) % 12, 64), mc.near(home, 76)):
        tr["pad"].append((at, 6 * TPQ, p, 52))
    tr["bell"].append((at, 6 * TPQ, mc.near(home, 72), 62))
    tr["accent"].append((at + TPQ, 5 * TPQ, mc.near(home, 84), 44))
    tempo_ev = [(at, max(38, int(bpm * 0.80)))]
    if unwind:
        tempo_ev = mc.unwind_tempo(last_at, at, bpm, B)
        tempo_ev.append((at, max(34, int(tempo_ev[-1][1] * 0.78))))
    end = at + 7 * TPQ

    accent_prog = {
        "clockwork": PIZZ,
        "tundra": HARP,
        "belltower": HARP,
        "cathedral": ORGAN_CHURCH,
        "strings": VIBES,
    }[manner]
    bass_prog = CELLO if manner in ("strings", "cathedral") else STRINGS
    bell_prog = TUBULAR if manner in ("cathedral", "belltower") else VIBES
    progs = dict(
        lead=[(0, first)],
        echo=[(0, second)],
        pad=[(0, pad)],
        bass=[(0, bass_prog)],
        accent=[(0, accent_prog)],
        bell=[(0, bell_prog)],
    )
    # Calibrated louder than v69 so mysterious ≠ inaudible!
    mix = dict(
        lead=(0, 124, 62, 120, 42),
        echo=(1, 108, 36, 124, 50),
        pad=(2, 100, 64, 114, 48),
        bass=(3, 108, 64, 88, 24),
        accent=(4, 96, 94, 116, 36),
        bell=(5, 96, 28, 127, 44),
        drums=(9, 76, 64, 100, 0),
    )
    num = {8: 4, 6: 3, 4: 2}[bar]
    credit = mc.CREDITS.get(name, "Traditional") + ". Nocturne arrangement for SCIT HD Enhanced (MIT)."
    data = mc.build_midi(file, credit, bpm, num, 4, ks_sf, 1, tr, progs, mix, end, tempo_ev)
    return data, mc.duration_of(end, bpm, tempo_ev)


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/carols")
    only = sys.argv[2:]
    out.mkdir(parents=True, exist_ok=True)
    for piece in ALL_PIECES:
        if only and not any(o.lower() in piece[0].lower() for o in only):
            continue
        data, seconds = arrange_nocturne(piece, unwind=piece is MACHINE_FINALE)
        (out / f"{piece[0]}.mid").write_bytes(data)
        print(f"{piece[0]:48} {len(data):6} B  {int(seconds) // 60}:{int(seconds) % 60:02}  {piece[6]:10} bpm={piece[2]}")


if __name__ == "__main__":
    main()
