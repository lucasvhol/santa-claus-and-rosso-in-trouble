// See ledge.hpp.
#include "gameplay/ledge.hpp"

#include "game/scene_ray.hpp"

#include <cmath>

namespace scit::gameplay::ledge {

bool Find(void* self, float x, float feet, float z, float dx, float dz, const Look& look, Edge& out) {
    game::ray::Hit wall, top;
    if (game::ray::Cast(self, x, feet + look.wallAt, z, dx, 0.f, dz, look.reach, wall) != 1 || wall.nx * dx + wall.nz * dz >= -0.6f ||
        std::fabs(wall.ny) >= 0.4f) return false;
    const float px = x + dx * (wall.dist + 0.3f), pz = z + dz * (wall.dist + 0.3f), from = feet + look.topFrom;
    if (game::ray::Cast(self, px, from, pz, 0.f, -1.f, 0.f, look.topFrom, top) != 1 || top.dist <= 0.05f || top.ny <= 0.7f) return false;
    const float n = std::sqrt(wall.nx * wall.nx + wall.nz * wall.nz);
    if (n <= 0.01f) return false;
    out = { -wall.nx / n, -wall.nz / n, from - top.dist, wall.dist, px, pz };
    return true;
}
bool Room(void* self, const Edge& e, float height) {
    game::ray::Hit h;
    return game::ray::Cast(self, e.x, e.top + 0.05f, e.z, 0.f, 1.f, 0.f, height, h) == 0;
}
bool Drop(void* self, float x, float y, float z, float depth) {
    game::ray::Hit h;
    return game::ray::Cast(self, x, y, z, 0.f, -1.f, 0.f, depth, h) == 0;
}

} // namespace scit::gameplay::ledge
