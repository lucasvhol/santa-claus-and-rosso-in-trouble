# Online co-op: design

Goal: two players (Steam friends) play the same level together, each with their own Santa, sharing presents and
checkpoints. Status (v11): steps 1-3 are in, untested with two players. Step 1 is the marker (the Time Attack ghost,
`gameplay/ghost` + `rendering/world_camera`). Steps 2-3 (`net/steam_link`, `gameplay/coop`,
`gameplay/coop_proto`): friends in the game, invite / join through rich presence ("scit_coop" =
`invite:<id>`, `joining:<id>`, `with:<id>`), Hellos with the game build and Hard version, the partner
following the leader's level (desk command 0xE), presence at 20 Hz drawn as a marker, and shared presents
(counted with the game's own Session::AddPresent + HUD event) and checkpoints (respawn moved when further
along). No lobbies and no Steam callbacks: everything is polled. Step 4 (creatures, lives, level end) is next.

v10 puppet research: the game has a static Santa decoration (element 356 `DECO_Santa_Claus`,
`santa_claus_deco_01.crf`, scaling 7.5: a large statue), not a second player model. The player's model is
named only in the player settings (`Resource "santa_claus_01.crf"`, `AnimationPrefix "santa_claus_"`), so a
second animated Santa needs the game's character construction located in the exe (not done). The marker is
what a partner looks like until then.

## What the game gives us

- **Transport**: the game ships Valve's `steam_api.dll` (it already uses Steam for leaderboards). That DLL exports
  `SteamAPI_SteamNetworkingMessages_SteamAPI_v002` (connectionless, reliable or unreliable messages to a Steam
  ID, NAT traversal and relay included), `SteamAPI_SteamMatchmaking_v009` (lobbies) and `SteamAPI_SteamFriends_v017`
  (invites, the overlay's "Join game"). No servers, no port forwarding, no extra DLLs.
- **A single-player engine**: one player object `[world+0x1B0]`, one PhysX character controller, one camera.
  Enemies, presents and checkpoints are level elements the mod can already read and change (flags bit 0 =
  collected / reached).
- **Hooks already in place**: the physics move (CCT), the camera update, the controller input, Game::Update
  (pause), teleport, effects and sounds.

## Approach: "partner Santa" (each game runs its own simulation)

Lock-step or full state sync of a PhysX game we don't own is not realistic. Instead each player runs their own
game normally; the mod sends what matters and shows the other player.

### Phase A: see each other, share progress
1. **Session**: host creates a Steam lobby (friends-only), the friend joins from the Steam overlay or the mod's
   menu. Both must be in the same level: the host picks the level, the guest's mod loads it (the game's
   level-select command still has to be located).
2. **Presence**, 20 Hz unreliable: position, yaw, velocity, air time, animation state id + time, dash / stomp
   flags. ~40 bytes per message, ~1 KB/s.
3. **Partner Santa**: drawn with interpolation (100 ms buffer). **Key research item**: spawning a second Santa
   model as a puppet: instantiate the player's mesh / animation set without a controller (the element spawn path
   the level loader uses), drive its transform and animation each frame. **Fallback** if that proves too fragile:
   the partner as an overlay marker in the game's art (name plate + arrow at the screen edge); that needs the
   view-projection capture the old santa-patcher had (to be ported).
4. **Shared progress**, reliable events: present collected (element index), checkpoint reached, enemy killed. The
   receiver applies them with the same element-flag writes the mod already uses (and plays the pickup effect).
   The host is authoritative on conflicts.
5. **Checkpoint travel to the partner**: "Travel to partner" in the travel list (teleport to their position).

### Phase B: play together
6. **Enemies**: host-authoritative. The host sends the positions of enemies within 40 m of the guest at 10 Hz;
   the guest's mod overrides its enemies' transforms (their AI stays idle via the element flags). Kills are events.
7. **Lives and failure**: a fallen player respawns at the partner's last checkpoint; the level ends when either
   reaches the exit (both get the result screen).
8. **Camera**: unchanged per player (each sees their own Santa); optional "keep partner in view" widening.

### Risks
- The puppet spawn (item 3) is the unknown that decides how good it looks; budget a research spike first.
- Timing: the game steps physics at a fixed 60 Hz without interpolation; remote motion must be interpolated in
  render time.
- Leaderboards must be off in co-op (the mod's leaderboard guard already marks gameplay changes).
- Both players need the same game build (TimeDateStamp check) and mod version (sent in the lobby data).

## Plan and effort
| Step | Content | Effort |
|------|---------|--------|
| 1 | Ghost replay, local only (record / replay a run as a marker, then as a puppet) | M–L: proves the puppet without networking |
| 2 | Steam lobby + messages wrapper (load the flat API from steam_api.dll at runtime) | M |
| 3 | Phase A (presence, partner Santa, shared presents / checkpoints) | L |
| 4 | Phase B (enemies, lives, level end) | L |

Start with step 1 (the ghost replay in `docs/ROADMAP.md`): it is useful on its own and answers the key risk.
