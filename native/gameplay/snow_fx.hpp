#pragma once
#include "game/game_api.hpp"
#include <cmath>
#include <mutex>
#include <atomic>
#include <cstdint>

namespace scit::gameplay::snow {
enum class Event { Hit, Defeat, Pound };

// World-space debris using the same snow, ice and star meshes as Blizzard.
// A full pool replaces the oldest particles, even during multi-enemy swings.
struct Pool {
    struct Particle {
        game::Vec3 origin{}, velocity{};
        uint64_t born{};
        float life{}, size{}, gravity{};
        int mesh{};
    };
    Particle particles[96]{};
    unsigned next{};
    uint64_t until{};

    void Emit(game::Vec3 at, Event event, uint64_t now) {
        const bool pound = event == Event::Pound;
        const int count = pound ? 48 : event == Event::Defeat ? 23 : 9;
        until = now + 700;
        for (int i = 0; i < count; ++i) {
            const bool ring = pound && i < 28;
            const float angle = ring ? float(i) * 6.2831853f / 28.f : float(next % 97) * 2.4f;
            const float h = float((next * 7) % 11) * .1f;
            const float speed = ring ? 5.4f : (pound ? 3.9f : 2.7f) * (1.f - .65f*h);
            const float lift = ring ? 1.45f : 1.f + (pound ? 4.f : 3.f)*h;
            const float life = ring ? .36f : .29f + .22f*h;
            const int mesh = ring ? 20 : event == Event::Defeat && i%4 == 0 ? 19 : i%3 == 0 ? 21 : 20;
            const float size = ring ? .16f : (mesh == 19 ? .18f : .11f)*(.7f + h);
            particles[next++ % 96] = {{at.x, at.y + .12f, at.z},
                {speed*std::cos(angle), lift, speed*std::sin(angle)}, now, life, size, ring ? 8.f : 15.f, mesh};
        }
    }

    template<class Draw> void Visit(uint64_t now, Draw draw) const {
        for (const auto& p : particles) {
            const float t = float(now - p.born) * .001f;
            if (t >= p.life) continue;
            const float k = t / p.life;
            const game::Vec3 at{p.origin.x + t*p.velocity.x,
                p.origin.y + t*(p.velocity.y - .5f*p.gravity*t), p.origin.z + t*p.velocity.z};
            draw(at, p.mesh, p.size*(1.f-k*k), t, p.velocity.x*70.f);
        }
    }
};
inline Pool effects;
inline std::mutex lock;
inline std::atomic<uint64_t> expires{};
inline void Emit(game::Vec3 at, Event event, uint64_t now) {
    std::lock_guard<std::mutex> guard(lock);
    effects.Emit(at,event,now);
    expires.store(effects.until);
}
inline Pool Snapshot() {
    std::lock_guard<std::mutex> guard(lock);
    return effects;
}
} // namespace scit::gameplay::snow
