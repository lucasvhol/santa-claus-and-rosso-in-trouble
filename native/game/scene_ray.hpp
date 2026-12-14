#pragma once
// Rays against the level's static geometry, through PhysX itself. Ported from the author's santa-patcher
// (proxy/shadow.cpp ShadowCast), where it ran in game for the landing shadow and ledge grabs.
//  - the scene: PxController::getScene(), vtable slot 19 of Santa's controller;
//  - PxScene::raycast: scene vtable slot 86 (raycast, sweep, overlap; the controller's own sweep calls 87),
//    both checked to lie in PhysX_32.dll;
//  - the hit buffer carries the game's own PxHitBuffer<PxRaycastHit> vtable (RVA 0x24DA38), 64-byte hits.
// Call only from inside Santa's controller move (moves.cpp HookMove), where PhysX itself queries the scene.
namespace scit::game::ray {

struct Hit { float dist = 0.f; float nx = 0.f, ny = 1.f, nz = 0.f; };

// 1 hit, 0 no hit, -1 unavailable (a fault switched rays off for the session).
int Cast(void* controller, float x, float y, float z, float dx, float dy, float dz, float maxDist, Hit& hit);
// Confirms the rays once: a down ray from Santa's feet must find the floor while he stands on it.
void Confirm(void* controller, float feetX, float feetY, float feetZ, bool grounded);
bool Usable();   // confirmed and not faulted

} // namespace scit::game::ray
