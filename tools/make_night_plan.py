"""Long Night (the loot mode): draws its four levels as plans, native/random/blueprints/night.inc.

Every level is a chain of wide rooms joined by passages five tiles wide, all on one height, fenced where the floor
ends, with packs of creatures in every room but the first. The same every time (seeded).

    python tools/make_night_plan.py            writes the file
    python tools/make_night_plan.py --print    to the screen
"""
import random
import sys
from pathlib import Path

PITCH = 18          # tiles from one room's middle to the next
Y = 6.0             # the height of every floor, m
DEEP = 8            # the wall below it, m

LEVELS = [
    # number, like, name, seed, rooms, creatures a room (by its size), kinds with their share, the big one
    (601, 401, "The Drift", 11, 6, 9, [("Wintertroll", 6), ("Yeti_Short", 2), ("PolarBear", 1)], "Wintertroll_Auto_Big"),
    (602, 301, "Frozen Cellars", 23, 7, 10, [("Penguin_Walk_Only", 3), ("Yeti_Little", 4), ("Snowman_Standing", 2), ("PolarBear", 2)], "PolarBear"),
    (603, 201, "Howling Wood", 37, 7, 11, [("Yeti_Little", 5), ("Hedgehog", 2), ("Snowman_Standing", 2), ("Wintertroll", 3), ("PolarBear", 1)], "PolarBear"),
    (604, 501, "The Long Night", 51, 8, 12, [("Wintertroll", 5), ("PolarBear_Quick", 2), ("PolarBear", 2), ("Yeti_Short", 2)], "Wintertroll_Auto_Big"),
]


def chain(rng, count):
    """Rooms as slots on a coarse grid: a walk that never crosses itself and prefers to go on north."""
    for _ in range(200):
        at = (0, 0)
        slots = [at]
        while len(slots) < count:
            steps = [(0, 1), (0, 1), (1, 0), (-1, 0)]
            rng.shuffle(steps)
            for dx, dz in steps:
                nxt = (at[0] + dx, at[1] + dz)
                if nxt not in slots:
                    at = nxt
                    slots.append(at)
                    break
            else:
                break
        if len(slots) == count:
            return slots
    raise SystemExit("no chain")


def level(number, like, name, seed, count, per_room, kinds, big):
    rng = random.Random(seed)
    slots = chain(rng, count)
    rooms = []      # x0, z0, nx, nz in tiles
    for i, (sx, sz) in enumerate(slots):
        last = i == count - 1
        nx = 7 if i == 0 else rng.choice([9, 11, 11, 13]) if not last else 13
        nz = 7 if i == 0 else rng.choice([9, 11, 11, 13]) if not last else 13
        rooms.append((sx * PITCH - nx // 2, sz * PITCH - nz // 2, nx, nz))
    tiles = set()
    out = [f"level {number} like {like} time 1800 face 0 name {name}", "base stone"]
    for x0, z0, nx, nz in rooms:
        out.append(f"floor {x0} {z0} {nx} {nz} {Y:g} d{DEEP}")
        tiles.update((x0 + i, z0 + j) for i in range(nx) for j in range(nz))
    for (ax, az), (bx, bz) in zip(slots, slots[1:]):
        # a passage five tiles wide between the two rooms' middles; tiles the rooms already have are left out
        cells = []
        if ax == bx:
            for z in range(min(az, bz) * PITCH, max(az, bz) * PITCH + 1):
                cells += [(ax * PITCH + k, z) for k in (-2, -1, 0, 1, 2)]
        else:
            for x in range(min(ax, bx) * PITCH, max(ax, bx) * PITCH + 1):
                cells += [(x, az * PITCH + k) for k in (-2, -1, 0, 1, 2)]
        new = sorted(set(c for c in cells if c not in tiles))
        if not new:
            continue
        xs = [c[0] for c in new]
        zs = [c[1] for c in new]
        out.append(f"floor {min(xs)} {min(zs)} {max(xs) - min(xs) + 1} {max(zs) - min(zs) + 1} {Y:g} d{DEEP}")
        tiles.update(new)
    # A fence wherever the floor ends, in runs.
    for side, (dx, dz) in (("n", (0, 1)), ("s", (0, -1)), ("e", (1, 0)), ("w", (-1, 0))):
        open_ = sorted((t for t in tiles if (t[0] + dx, t[1] + dz) not in tiles), key=(lambda t: (t[1], t[0])) if dz else (lambda t: (t[0], t[1])))
        run = []
        for t in open_ + [None]:
            follows = run and t and ((dz and t[1] == run[-1][1] and t[0] == run[-1][0] + 1) or (dx and t[0] == run[-1][0] and t[1] == run[-1][1] + 1))
            if run and not follows:
                out.append(f"rail {side} {run[0][0]} {run[0][1]} {len(run)} {Y:g}")
                run = []
            if t:
                run.append(t)
    # Checkpoints at every room's middle but the last, the exit at the far end of the last. v93: where the chain turns,
    # the way cuts across the room's inside corner and can pass the middle 20 m off: there the checkpoint stands in
    # the doorway the way leaves by, on its inside edge (the passage is five tiles wide).
    for i, (sx, sz) in enumerate(slots[1:-1], 1):
        (px, pz), (nx_, nz_) = slots[i - 1], slots[i + 1]
        dx, dz = nx_ - sx, nz_ - sz
        ix, iz = sx - px, sz - pz
        if (ix, iz) != (dx, dz):
            _, _, rx, rz = rooms[i]
            out.append(f"save {sx * PITCH + dx * (rx // 2) - ix * 2} {sz * PITCH + dz * (rz // 2) - iz * 2}")
        else:
            out.append(f"save {sx * PITCH} {sz * PITCH}")
    lx, lz = slots[-1]
    out.append(f"exit {lx * PITCH} {lz * PITCH + 3} {Y:g}")
    # The packs.
    bag = [k for k, share in kinds for _ in range(share)]
    total = 0
    for i, (x0, z0, nx, nz) in enumerate(rooms):
        if i == 0:
            continue
        n = round(per_room * nx * nz / 121) + (2 if i == count - 1 else 0)
        for k in range(n):
            kind = big if (i == count - 1 and k == 0) or (k == 0 and i % 3 == 0) else rng.choice(bag)
            ax = x0 + 1 + rng.random() * (nx - 3)
            az = z0 + 1 + rng.random() * (nz - 3)
            if rng.random() < 0.5:
                bx, bz = min(x0 + nx - 2, max(x0 + 1, ax + rng.choice([-2, 2]))), az
            else:
                bx, bz = ax, min(z0 + nz - 2, max(z0 + 1, az + rng.choice([-2, 2])))
            if abs(ax - bx) + abs(az - bz) < 0.5:
                bx = ax + (1 if ax < x0 + nx / 2 else -1)
            out.append(f"walk {kind} {ax:.1f} {az:.1f} {Y:g}  {bx:.1f} {bz:.1f} {Y:g}")
            total += 1
    out.append("fill")
    out.append(f"woods {seed} 40 0 {Y - 12:g} hills 6")
    return "\n".join(out), total


def main():
    parts = []
    for spec in LEVELS:
        text, total = level(*spec)
        parts.append(f'R"PLAN(\n# ---- {spec[2]}: {total} creatures (made by tools/make_night_plan.py)\n{text}\n)PLAN",')
    text = "\n".join(parts) + "\n"
    if "--print" in sys.argv:
        print(text)
        return
    path = Path(__file__).resolve().parent.parent / "native" / "random" / "blueprints" / "night.inc"
    path.write_text(text, encoding="utf-8", newline="\n")
    print(f"{path}: {len(text)} bytes")


if __name__ == "__main__":
    main()
