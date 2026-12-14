# Roadmap: improvements that fit the game

Ranked by how well they fit a short, collect-the-presents 3D platformer and by effort, given what the mod already
has: native Mod Options, physics and controller hooks, level elements, teleport, the game's own effects, sounds
and menu art. Each is optional and off in the Classic preset.

| # | Idea | Why it fits | Builds on | Effort |
|---|------|-------------|-----------|--------|
| 1 | **Level stats on the level select**: presents found per level and best time, shown next to each level in the game's own level menu | The game is about finding every present; today you can't see which levels still hide some | `ForEachElement` present counts, level detection, native menu files (`interface.cui`) | M |
| 2 | **Ghost replay / time trial**: in since v10 as a marker (Time Attack, "Race your best run"). Open: a real second Santa model instead of the marker | Short levels with a timer invite replays; it is also step 1 of online co-op (a remote player is a ghost fed from the network) | `gameplay/ghost`, `rendering/world_camera`, `docs/COOP.md` | M–L |
| 3 | **Safe-ground pit respawn (assist)**: a fall into a pit puts Santa back on the last solid ground he stood on, minus nothing or a small time penalty, instead of costing a life | The game's pits are the main frustration; checkpoint travel already does the hard part (teleport) | `game::Teleport`, air-time tracking | S |
| 4 | **Present "warmer / colder" chime**: an audio-only gift finder mode (a jingle that speeds up as you get closer) | Keeps the screen clean; fits the festive theme | Finder target picking, `game::PlaySound` | S |
| 5 | **Rumble**: a short pulse on stomp, damage, present pickup and dash | The game has no rumble; the pad hook already exists | `input::ControllerHooks` (XInputSetState) | S |
| 6 | **Photo mode**: pause, hide the HUD, free camera with the sticks, then screenshot | The HD art is pretty; the camera hook can already override position / yaw | `camera_control` thunk, travel pause (Game::Update skip) | M |
| 7 | **Per-level present map in the travel list**: which checkpoint zones are cleared, as a small strip of present icons per row | Extends checkpoint travel naturally | `travel::BuildRows` | S |
| 8 | **Wider camera presets per level type** (tight interiors vs open snowfields), switched automatically | The single camera distance is a compromise | `camera_control` | S |
| 9 | **Achievement-style mod challenges** (no-damage run, all presents without the finder) shown in the game's menu style | Replay value | Level stats (#1), skinned panels | M |

Recommended next batch: **#3 safe-ground respawn**, **#5 rumble**, **#7 present map** (all small, they reuse
v4/v5 code), then **#2 ghost replay** as the first step towards co-op.
Online co-op itself is in since v11 (see `docs/COOP.md`): presents and checkpoints shared; creatures, a shared
level end and a real partner model are next.

## Experimental moves added in v7
Ledge grab, belly slide on slopes and wall run were left out of v6 for lack of rays and clips; v7 adds both
(scene rays and generated move clips), so they are now on the Experimental page. Still open: a ledge
shimmy (moving sideways while hanging) and a slide that follows the ground under ice physics.

## Game modes (v8)
Present Hunt, Creature Slayer, Hunt + Slay and Time Attack are in. Open: tune the Time Attack target factor
from real runs (the log prints each level's route and target); a sack combo finisher; per-chapter totals of
ranks in the level select.

## Random chapter (v9)
In: chapter select row, background builder, relit lightmaps, kit edge tiles, seed / replay / skip. Set aside
in v10 (switched off by `kRandomEnabled` in `random_chapter.cpp`; the code stays). Open if it comes back:
feedback on joins from real play; mixing in the bonus levels; a chosen seed typed in.

## Hard chapters (v10)
In: the five chapters made longer (a sibling level's stretch put in; 14 of 20 levels), harder (gaps, presents
off the route, more creatures) and with fewer checkpoints, the same for everyone, built once. Open: feedback
on difficulty from real play (the levels have fixed seeds per level in `HardSeed`, so a level can be swapped
for another seed without touching the others); a detour for the 6 levels where none fits.

v12: a look per chapter, obstacles (flip traps, lifts, ice, patrols, spike slaloms, snipers, faster
creatures), a second stretch from a neighbouring chapter, and a level played backwards where one walks back
(chapter 1 only so far). Open: tune the looks from play (`scit-hard-themes.ini`); whether the game draws
`SnowFieldSampleDims` as denser snow; levels of chapters 2, 3 and 5 have no free-standing platforms, so no
traps or lifts there yet.
