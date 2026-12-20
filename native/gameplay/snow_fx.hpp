#pragma once
#include "game/game_api.hpp"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <atomic>
#include <cstdint>

namespace scit::gameplay::snow {
enum class Event { Hit, Defeat, Pound, Parry, Finisher };

// Short-lived items are refreshed by simulation, never by the render thread.
struct Cue {
    game::Vec3 at{};
    int mesh{};
    float scale{}, age{}, angle{};
};
struct Signals {
    Cue items[12]{};
    int count{};
    void Add(Cue cue) {
        if (count < 12) items[count++] = cue;
    }
};

// World-space debris using the same snow, ice and star meshes as Blizzard.
// A full pool replaces the oldest particles, even during multi-enemy swings.
struct Pool {
    struct Particle {
        game::Vec3 origin{}, velocity{};
        uint64_t born{};
        float life{}, size{}, gravity{};
        int mesh{};
    };
    Signals signals;
    Cue swing;
    uint64_t signalsUntil{}, swingUntil{};
    Particle particles[96]{};
    unsigned next{};
    uint64_t until{};

    void Emit(game::Vec3 at, Event event, uint64_t now) {
        const bool pound = event == Event::Pound;
        const bool parry = event == Event::Parry;
        const bool heavy = event == Event::Finisher;
        const int count = pound ? 48 : event == Event::Defeat ? 23 : parry ? 16 : heavy ? 14 : 9;
        until = now + 700;
        for (int i = 0; i < count; ++i) {
            const bool ring = pound && i < 28;
            const float angle = ring ? float(i) * 6.2831853f / 28.f : float(next % 97) * 2.4f;
            const float h = float((next * 7) % 11) * .1f;
            const float speed = ring ? 5.4f : (parry ? 5.f : pound || heavy ? 3.9f : 2.7f) * (1.f - .65f*h);
            const float lift = ring ? 1.45f : 1.f + (pound ? 4.f : 3.f)*h;
            const float life = ring ? .36f : parry ? .21f + .11f*h : .29f + .22f*h;
            const int mesh = ring ? 20 : parry ? (i%2 ? 19 : 21) : heavy && i%5==0 ? 19 : event == Event::Defeat && i%4 == 0 ? 19 : i%3 == 0 ? 21 : 20;
            const float size = ring ? .16f : (mesh == 19 ? .18f : .11f)*(.7f + h);
            particles[next++ % 96] = {{at.x, at.y + .12f, at.z},
                {speed*std::cos(angle), lift, speed*std::sin(angle)}, now, life, size, ring ? 8.f : 15.f, mesh};
        }
    }

    template<class Draw> void Visit(uint64_t now, Draw draw) const {
        if (now < signalsUntil) {
            for (int i=0; i<signals.count; ++i) {
                const auto& cue=signals.items[i];
                draw(cue.at,cue.mesh,cue.scale,cue.age,cue.angle);
            }
        }
        if (now < swingUntil)
            draw(swing.at,swing.mesh,swing.scale,swing.age,swing.angle);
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
inline void Publish(const Signals& cues, uint64_t now) {
    std::lock_guard<std::mutex> guard(lock);
    effects.signals = cues;
    effects.signalsUntil = now+90;
    if (cues.count) expires.store(std::max(expires.load(),effects.signalsUntil));
}
inline void Swing(Cue cue,uint64_t now) {
    std::lock_guard<std::mutex> guard(lock);
    effects.swing = cue;
    effects.swingUntil = now+50;
    expires.store(std::max(expires.load(),effects.swingUntil));
}
inline Pool Snapshot() {
    std::lock_guard<std::mutex> guard(lock);
    return effects;
}
} // namespace scit::gameplay::snow
