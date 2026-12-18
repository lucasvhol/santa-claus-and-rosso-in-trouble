#pragma once
// v54 Blizzard: what the player sees of himself in first person: Santa's sleeve and mitten holding a weapon made like a
// Christmas toy (painted wood, candy stripes, gold trim). Pure geometry, no device and no game: the models are built from
// simple solids in code and coloured per corner, so there is nothing to load and nothing to lose on a device reset.
// tools/shooter_view.cpp draws the same triangles to a picture.
//
// View space: x to the right, y up, z ahead, in metres, the eye at the origin. A weapon is modelled around its grip
// (z along the barrel) and put in front of the eye by `Rig`; parts that move on their own (a hammer, a slide) carry an id.
#include <cstdint>
#include <vector>

#include "shooter/santa_arms.hpp"
#include "shooter/shooter_math.hpp"

namespace scit::shooter::vm {

struct Vtx { float p[3]; float n[3]; uint32_t c; float u, v; };   // colour as D3DCOLOR (ARGB); u, v in the part's material
struct M34 {                                          // p' = R p + t
    float r[3][4] = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } };
};
M34 Mul(const M34& a, const M34& b);                  // b first, then a
M34 Move(float x, float y, float z);
M34 RotX(float deg);
M34 RotY(float deg);
M34 RotZ(float deg);
M34 Scale(float x, float y, float z);

enum PartId : int { kFixed = 0, kHammer = 1, kSlide = 2, kFlash = 3, kParts = 4 };
struct Part {
    int id = kFixed;
    bool glow = false;                                // drawn at its own colour, without light (the flash)
    int mat = 0;                                      // paint::Mat: the surface
    std::vector<Vtx> v;
    std::vector<uint16_t> ix;
};
struct Model {
    std::vector<Part> parts;
    float muzzle[3] = { 0.f, 0.f, 0.3f };             // where the shot leaves, in the weapon's own space
    float hold[3] = { 0.f, 0.f, 0.f };                // where it is held, from the pistol's place (m, before the size)
    float turn = 0.f;                                 // degrees its front is turned in toward the middle
    float flash = 1.f;                                // the flash's size
    float lift = 6.f;                                 // degrees the front rises at the top of a kick
    float back = 0.035f;                              // m it comes back
    float port[3] = { 0.f, 0.f, 0.f };                // where the empty cases leave it (all 0: none do)
};
const Model& Weapon(math::Gun g);                     // built once

// What moves it.
struct Anim {
    float time = 0.f;         // s, for the idle breathing
    float shot = 10.f;        // s since the last shot
    float raise = 1.f;        // 0 put away .. 1 up
    float bob = 0.f;          // radians, grows with the way walked
    float bobAmount = 0.f;    // 0 standing .. 1 at full run on the ground
    float swayX = 0.f;        // -1 .. 1: he turns right (the weapon lags to the left)
    float swayY = 0.f;        // -1 .. 1: he looks up
    float fall = 0.f;         // -1 falling fast .. 1 rising fast
    float land = 0.f;         // 1 right after a landing .. 0
    float interval = 0.f;     // s between this weapon's shots as it is played (0: the table's)
    unsigned shots = 0;       // how many shots so far: each kicks a little differently
    // v61
    float idle = 0.f;         // s since he last did anything (shot, turned, walked): after a while he looks his weapon over
    float hurt = 0.f;         // 1 right after a hit taken .. 0: it is knocked down and aside
    float dry = 10.f;         // s since he asked for a weapon that has nothing left: a small shake of the one in his hand
    bool struck = false;      // the sack's swing met something: it stops there for a moment
    // v62
    float reload = -1.f;      // 0 .. 1 through a change of the clip; -1: none
};
// v61: how long each takes to come up (s); put away in a little over half of that. The heavy ones are slow to change to.
float DrawTime(math::Gun g);
struct Look {
    bool centre = false;      // the weapon in the middle of the picture instead of the right
    float bobScale = 1.f;
};
// Where the weapon as a whole is, and where each moving part is within it.
M34 Rig(math::Gun g, const Anim& a, const Look& look);
M34 PartMove(math::Gun g, int part, const Anim& a);
bool FlashOn(math::Gun g, const Anim& a);

// Everything in view space, ready to draw: lit triangles first, then `glowFrom` .. end without light.
struct Drawn {
    std::vector<Vtx> v;
    std::vector<uint16_t> ix;
    size_t glowFrom = 0;      // index into ix
    struct Batch { int mat; bool glow; size_t first, count; };   // v58: runs of ix with one surface
    std::vector<Batch> batches;
};
// v58: Santa's own arms, cut from the game's model (santa_arms.hpp). Until they are given, and where the game's files
// can't be read, the arms are the plain ones built in code. Game thread; the weapons are built again.
void UseArms(const arms::Arm* right, const arms::Arm* left);
bool RealArms();
// How each arm is held when it is cut from his model.
arms::Pose RightPose();
void Try(int i, float v);   // v63, for the picture tool: see view_mesh.cpp
arms::Pose LeftPose();
void Build(math::Gun g, const Anim& a, const Look& look, Drawn& out);
// v62: things lying in the world, in view space like everything here. A weapon without his arms, or a box of ammo, with
// its middle at `at` (which also turns and sizes it); added to `out` (cleared by the caller), with a soft glow behind it.
void BuildLoose(math::Gun g, const M34& at, Drawn& out);
void BuildBox(math::Ammo kind, const M34& at, Drawn& out);
void BuildGlow(const float centre[3], float radius, uint32_t colour, Drawn& out);
void BuildBeam(const float foot[3], const float up[3], float height, float width, uint32_t colour, Drawn& out);   // v63
// Closes `out` after several of the above: the batches by surface, what glows last.
void Finish(Drawn& out);
// The muzzle in view space (for the tracer's start).
void Muzzle(math::Gun g, const Anim& a, const Look& look, float out[3]);

constexpr float kFovY = 54.f;                         // degrees, the weapon's own lens (it must not stretch with the view's)
constexpr float kNear = 0.03f, kFar = 6.f;

} // namespace scit::shooter::vm
