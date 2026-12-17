# Santa Claus in Trouble HD Enhanced (`scit-hd-enhanced`)

Unofficial, open-source enhancement project for **Santa Claus in Trouble (HD)** (2020, Steam App ID `1431350`), developed by Joymania Development.

**Current Release:** `v0.1.0-alpha.1` (Phase 1 — Unvalidated Alpha; verified on synthetic D3D9 harness, pending live Steam gameplay validation).

## Installation (Portable Release)

1. Extract `scit-hd-enhanced-v0.1.0-alpha.1-win32.zip`.
2. Preview installation with dry-run:
   ```powershell
   .\install.ps1 -DryRun
   ```
3. Install `d3d9.dll`, `scit-levels.exe` (builds the Hard chapters) and `scit-enhanced.toml` into the game directory:
   ```powershell
   .\install.ps1
   ```
4. Start the game: the main menu and the pause menu now have a **Mod Options** button. Every setting
   applies right away (screen mode and vsync included) and is saved when you leave the window.
   The mod writes edited copies of the game's menu files to `bin_win32\ui\` at startup; the game's
   paks are never changed. (`F10` opens the old settings overlay only if the native menu could not be set up.)
   Quick starts, all under *Play style → Preset*: **Classic** is the original game 1:1, **Classic + looks** adds only
   the new animations, **Classic + 3D** adds 3D movement as well (it works in every game mode). Your own mix is kept
   as **My settings**.
   The chapter select has a **Hard** row: harder versions of the five chapters (longer levels with a stretch
   of a sibling level put in, wider gaps, presents off the beaten path, more creatures, fewer checkpoints),
   the same for every player. `scit-levels.exe` builds them once in the background (a few minutes at idle
   priority) into `bin_win32\hard`. In Time Attack, "Race your best run" shows your best run as a ghost
   marker.
   **Online co-op** (Mod Options → Co-op): invite a Steam friend who is playing the game (both need the
   mod); you play the same level, see each other, and share presents and checkpoints.
5. To revert cleanly without touching saves or original archives:
   ```powershell
   .\uninstall.ps1 -GameDir "<path-to-game>"
   ```

## Building from Source (Windows x86)

```powershell
# From an x64_x86 Visual Studio Developer Command Prompt:
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build/win32-relwithdebinfo
cmake --build build/win32-relwithdebinfo
ctest --test-dir build/win32-relwithdebinfo --output-on-failure
cargo test --workspace --offline
python -m unittest discover -s tests -v
```

## Documentation

- [Changelog](docs/CHANGELOG.md)
- [Engine notes](docs/ENGINE_NOTES.md) (addresses used by the native menu, gameplay and audio features)

The research reports and binary dumps used during development are kept out of this repository: they are
derived from the game's files.
