# Double Trouble Deluxe

*The Santa Claus and Rosso Rabbit Collection*

**Joymania's *in Trouble* games, brought together in one HD game.**
[Download](https://github.com/lucasvhol/santa-claus-and-rosso-in-trouble/releases) ·
[Install](#install) ·
[Features](#features) ·
[Changelog](docs/CHANGELOG.md)

**Double Trouble Deluxe** is an unofficial mod that unifies Joymania's *in Trouble* platformers. It uses
[**Santa Claus in Trouble (HD)**](https://store.steampowered.com/app/1431350/) on Steam as its foundation and brings the older games
into it: one menu, one engine, and any hero in any level.

The levels and creatures play as they did in the original games. Deluxe graphics, new moves and faster running are options.

> [!IMPORTANT]
> **You need to own the games.** This repository and the download contain none of their files. Setup converts the older games from your
> own copies, on your PC.

> [!NOTE]
> This is a beta. The mod was called *Santa & Rosso Definitive* before 0.2, and the name of the setup program still says so.

## The games

| Game | Levels | What you need |
|---|---|---|
| **Santa Claus in Trouble (HD)** | 20, in five chapters | The Steam game |
| **Santa Claus in Trouble** (2002) | 10, in three chapters | The Steam game, which has them as its hidden Classic Mode. Your own copy of the 2002 game adds its Santa and its music |
| **Rosso Rabbit in Trouble** | 18, and three Easter levels | Your own copy of the game |
| **Santa Claus in Trouble... Again** (2005) | 12 | Your own copy of the game |

Rosso's levels come with his creatures, carrots, song and spring sky.

## Features

### Play
- **Every level is open from the start.** *New Game*: pick a game, then a level (with your best times), then who you play as and how.
- **Add your old games later**, from the menu: *Extras*.
- **Santa or Rosso in any level.** Choose from five looks: Santa of 2002, HD or Deluxe, and Rosso of 2004 or Deluxe. Santa's suit comes in nine colours.
- **Collectibles**: presents, carrots and cabbages, or Easter eggs, in any level.
- **Camera**: as the games came, free all round the hero, or first person with his own hands in the picture.
- **Online co-op (beta)** with a Steam friend, in all the games. See [Co-op](#co-op-beta).

### Look and sound
- **Graphics: Classic, HD or Deluxe.** As each game looked when it was new, in plain HD, or in HD with remade heroes, sky, mist and scenery.
  Every part can be changed by itself.
- **Night or day**, set separately for Santa's levels and for Rosso's.
- **Soundtrack**: each game's own music, one game's music everywhere, or your own folder (*Add my music* in the setup program fills it). Or one of
  three composed for the mod, with a piece for every level: *Starlight*, *Nocturne* and *Fireside*.
- **Sound effects**: each game's own, or one game's everywhere.
- **On-screen info**: a level timer, and how much is left to find. Both are off until you switch them on. A key of your choice can restart a level at once.

### Optional moves
All of these are off until you switch them on:
- **Movement**: sidestep, or 3D analog.
- **Dash**: a short one with a sprint, or a long one.
- **Checkpoint travel**: go back to a checkpoint you have passed.
- **Attack**: Santa swings his sack, Rosso his basket.
- **Bounce** on creatures to defeat them.
- **Finder**: an arrow to presents, or to vegetables in Rosso's levels.

**Speed** has four steps, from Default to 50% faster.

Everything is in the game's own menu, under **New Game**, **Characters** and **Settings**.

## Install

You need **Santa Claus in Trouble (HD)** from Steam (version of July 2023). To add the older games, have your own copies of them installed,
in any folder.

1. Get `Santa-Rosso-Definitive-Setup.exe` from [Releases](https://github.com/lucasvhol/santa-claus-and-rosso-in-trouble/releases) and run it.
2. Choose where the mod goes:
   - **A separate copy of the game** (about 700 MB). The Steam game stays as it is, also with another mod in it.
   - **The game's own folder.**
3. Choose the folder with the old games. Setup looks through the folders inside it and converts what it finds. This takes about a minute
   and 175 MB. Without the old games you have the HD game's levels and the ten of 2002.
4. Start a separate copy from its shortcut on the desktop, with Steam running.

The same program updates and uninstalls. It lists every file it writes and removes exactly those; it never changes a file of the game.

Windows may warn about an unknown publisher, because the installer isn't signed. With Smart App Control on, Windows blocks the mod.

## Co-op (beta)

Two Steam friends play any level of the games together, each as the hero they like: **Co-op** in the
main menu, then *Invite a Friend*. Your friend accepts in Steam, both of you see the page *Play Together*, and the one who leads chooses the level.

- **Shared**: presents, vegetables, checkpoints, creatures and lives. Platforms and creatures move the same in both games.
- **Team style**: a bubble in place of a lost life, a bounce off your partner's head, and presents for two.
- **Both players need** this mod in the same version, and Rosso's levels imported to play those. It doesn't connect to Rewrapped.
- Best times and leaderboard scores aren't kept while you play together.

## Good to know

- The game opens borderless. Windowed and Fullscreen are in Settings, Display.
- Scores are kept off the leaderboards at any speed but Default, and with any of the optional moves on.
- Rosso's chapters follow one another like in his own game, with your lives and points.
- The saved game and the settings are the mod's own (`savegame0000.bin.rosso`, `santa-rosso.toml`).
- If the game ever hangs, the mod gives mouse and screen back, ends it, and writes where it stood to `santa-rosso.freeze.txt`.

## Build

Visual Studio 2022 Build Tools (x86), CMake, Ninja and Rust (target `i686-pc-windows-msvc`), in an x86 developer prompt:

    cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build/win32-relwithdebinfo
    cmake --build build/win32-relwithdebinfo
    ctest --test-dir build/win32-relwithdebinfo -j 6

`definitive-import.exe "<folder of the HD game>" "<folder with the old games>"` does the converting alone.

Developers: `tools/gamerun.ps1` runs checks in the game (their format is in `native/menu/definitive_check.inc`).

## Credits and license

Shares its source with [Rewrapped](https://github.com/lucasvhol/santa-claus-in-trouble-mod), new ways to play the same game, and
[Blizzard](https://github.com/lucasvhol/santa-claus-in-trouble-fps-mode), its first-person mode; its engine notes are in [`docs/`](docs/).

The mod's code is under the [MIT License](LICENSE). It is not affiliated with Joymania Development; the games and their characters
belong to their owners.
