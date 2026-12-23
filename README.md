# Double Trouble Deluxe

*The Santa Claus and Rosso Rabbit Collection* (before 0.2: Santa & Rosso Definitive)

An unofficial mod for **Santa Claus in Trouble (HD)** on Steam that brings Joymania's older games into it. Not affiliated with
Joymania Development. This is a beta.

- **Rosso's levels**: the 18 levels of *Rosso Rabbit in Trouble* and its three Easter levels, with his creatures, carrots, song
  and a spring sky.
- **Santa's two games**: the levels of the HD game, and the ten of 2002 (its hidden Classic Mode), each one to be picked by itself.
- **Santa Claus in Trouble... Again**: the second game's twelve levels, as the HD game has them.
- **New Game**: pick one of the four games, then a level (with your best times; every level is open from the start), then who you play as
  and how.
- **Play as Santa or Rosso**, in either one's levels. Santa as he was in 2002, in HD, or enhanced; Rosso as he was in 2004, or enhanced.
- **The games play as they did.** What you can change is how they look (sky, mist, valley, scenery, animations; each has its own
  switch) and how fast the hero runs.
- **Moves** (all off until you switch them on; the levels and creatures stay as they are): sidestep or 3D analog movement, a dash, an
  attack (Santa swings his sack, Rosso his basket), bouncing on creatures, and a finder that points to presents, or to
  vegetables in Rosso's levels.
- **Soundtrack** (Sound): each game's own music, or that of the HD game, of 2002 or of Rosso everywhere, or your own folder.
- **Sound effects** (Sound): each game's own, or one game's everywhere.
- **Collectibles**: presents, carrots and cabbages, or Easter eggs, in any level.
- **Camera**: as the games came, or gliding, or free all round the hero; or **first person**, with the hero's own hands in the picture (General > View).
- **Graphics: Original, HD or Remake**: every level as its game looked when it was new, in plain HD (Rosso's levels too), or in HD with remade heroes, sky, mist and scenery.
- **Characters** shows all five heroes moving: Santa of 2002, HD and Remake, Rosso of 2004 and Remake.
- **Time of day** (World): night or day, for Santa's levels and for Rosso's, each on its own.
- If the game ever hangs, the mod gives mouse and screen back, ends it, and writes where it stood to `santa-rosso.freeze.txt`.
- Everything is in the game's own menu: **New Game**, **Characters** and **Settings**.

## Install

You need **Santa Claus in Trouble (HD)** from Steam (version of July 2023). For Rosso's levels, the old heroes and the old music you also
need your own copies of *Rosso Rabbit in Trouble* and *Santa Claus in Trouble* (2002), installed in any folder.

1. Get `Santa-Rosso-Definitive-Setup.exe` from [Releases](https://github.com/lucasvhol/santa-claus-and-rosso-in-trouble/releases) and run it.
2. Choose where it goes: **a separate copy of the game** (about 700 MB; the Steam game stays as it is, also with another mod in it), or the
   game's own folder.
3. Choose the folder with the old games. Setup looks through the folders inside it, and converts what it finds. This takes about a minute
   and 175 MB. Without the old games you have the HD game's levels and the ten of 2002.
4. A copy starts from its shortcut on the desktop, with Steam running.

The same program updates and uninstalls. It lists every file it writes and removes exactly those; it never changes a file of the game.
Nothing of the games is in this repository or in the download.

Windows may warn about an unknown publisher, because the installer isn't signed. With Smart App Control on, Windows blocks the mod.

## Co-op (beta)

Two Steam friends play any level of the three games together, each as the hero they like: **Co-op** in the main menu, then
*Invite a friend*. Your friend accepts in Steam, both of you see the lobby, and *Choose a level* takes both games there.
Presents, vegetables, checkpoints, defeated creatures and lives are shared. *Co-op style* has a Team variant with a bubble in place of a
lost life, a bounce off your partner's head and presents for two. Both players need this mod in the same version, and Rosso's levels
imported to play those. It doesn't connect to SCIT HD Enhanced. Best times and leaderboard scores aren't kept while you play together.

## Good to know

- The game opens borderless. Windowed and Fullscreen are in Settings, Display.
- Scores are kept off the leaderboards at any running speed but Classic, and with any of the Moves on.
- Rosso's chapters follow one another like in his own game, with your lives and points.
- The saved game and the settings are the mod's own (`savegame0000.bin.rosso`, `santa-rosso.toml`).

Built on [SCIT HD Enhanced](https://github.com/lucasvhol/santa-claus-in-trouble-mod); its engine notes are in `docs/`.
Developers: `tools/gamerun.ps1` runs checks in the game (their format is in `native/menu/definitive_check.inc`).

## Build

Visual Studio 2022 Build Tools (x86), CMake, Ninja and Rust (target `i686-pc-windows-msvc`), in an x86 developer prompt:

    cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build/win32-relwithdebinfo
    cmake --build build/win32-relwithdebinfo
    ctest --test-dir build/win32-relwithdebinfo -j 6

`definitive-import.exe "<folder of the HD game>" "<folder with the old games>"` does the converting alone.
