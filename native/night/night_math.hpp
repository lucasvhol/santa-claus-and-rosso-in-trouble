#pragma once
// v60 Long Night, the loot mode: Santa seen from above, packs of creatures, things to find and wear, levels to gain.
// Its rules as plain functions (no game access, unit-tested). Directions as the game has them: y is up, a yaw in
// degrees with forward = (sin yaw, 0, cos yaw); the camera looks north (+z), so +x is to the right of the picture.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include "shooter/shooter_math.hpp"

namespace scit::night::rules {

using shooter::math::kDeg;
using shooter::math::Len;
using shooter::math::Rng;
using shooter::math::V2;
using shooter::math::V3;

// ---- the camera ---------------------------------------------------------------------------------------
constexpr float kCamPitch = 56.f;                             // degrees down from level
constexpr float kCamNear = 14.f, kCamFar = 30.f, kCamDist = 22.f;
constexpr float kCamFov = 100.f;                              // the game's number: 50 degrees from top to bottom
// Where the eye is for a Santa at `feet`: behind him to the south and above, looking at his chest.
inline V3 EyeOf(V3 feet, float dist) {
    const float p = kCamPitch * kDeg;
    return { feet.x, feet.y + 1.f + std::sin(p) * dist, feet.z - std::cos(p) * dist };
}

// ---- directions ---------------------------------------------------------------------------------------
inline float YawOf(V2 d) { return std::atan2(d.x, d.z) / kDeg; }
inline V2 DirOf(float yaw) { return { std::sin(yaw * kDeg), std::cos(yaw * kDeg) }; }
inline float Wrap(float a) { return shooter::math::WrapDeg(a); }
// `from` turned towards `to` by at most `most` degrees.
inline float TurnTo(float from, float to, float most) {
    const float d = Wrap(to - from);
    return Wrap(from + std::clamp(d, -most, most));
}
// Is `at` within `reach` of `from` and inside the cone of `half` degrees around `yaw`? `size`: how wide the thing is.
inline bool InArc(V2 from, float yaw, V2 at, float reach, float half, float size = 0.f) {
    const V2 to{ at.x - from.x, at.z - from.z };
    const float d = Len(to);
    if (d > reach + size) return false;
    if (d < size + 0.4f || half >= 180.f) return true;    // on top of him
    const float off = std::fabs(Wrap(YawOf(to) - yaw));
    return off <= half + std::atan2(size, d) / kDeg;
}

// His speed over the ground: quick to start and to stop, no faster than his run, the same in the air.
inline shooter::math::Tune MoveTune(float speed) {
    shooter::math::Tune t;
    t.run = 1.2f * speed;
    t.accel = 14.f;
    t.friction = 11.f;
    t.most = t.run;
    t.airWish = 1.f;
    t.airAccel = 4.f;
    t.airSteer = 4.f;
    return t;
}

// ---- what he does -------------------------------------------------------------------------------------
enum class Skill : int { Swing, Throw, Ring, Dash, Flask, Count };
struct SkillDef {
    const char* name;
    const char* key;      // on the keyboard, as the bar shows it
    float cooldown;       // s
    int cost;             // spirit
    float power;          // x his damage
    float reach;          // m: the swing's and the ring's reach, the snowball's and the dash's way
    float half;           // degrees: half the swing's cone
    float lands;          // s after the start at which it hits
    float busy;           // s he does nothing else
};
constexpr SkillDef kSkills[int(Skill::Count)] = {
    { "Sack Swing", "LMB",   0.42f, 0,  1.00f, 3.1f,  75.f,  0.13f, 0.30f },
    { "Snowball",   "RMB",   0.50f, 6,  0.85f, 24.f,  0.f,   0.08f, 0.22f },
    { "Frost Ring", "Q",     6.0f,  30, 1.70f, 6.0f,  180.f, 0.16f, 0.40f },
    { "Dash",       "Space", 2.2f,  0,  0.f,   6.0f,  0.f,   0.f,   0.20f },
    { "Hot Cocoa",  "F",     0.8f,  0,  0.f,   0.f,   0.f,   0.f,   0.f },
};
inline const SkillDef& Def(Skill s) { return kSkills[std::clamp(int(s), 0, int(Skill::Count) - 1)]; }
constexpr float kDashTime = 0.20f;            // s the dash takes; nothing hurts him in it
constexpr float kBallSpeed = 30.f, kBallSize = 0.35f;
constexpr int kFlasks = 3, kKillsAFlask = 6;  // cups of cocoa, and how many creatures down fill one again
constexpr float kFlaskHeals = 0.45f;          // of his full health
constexpr float kSpiritASecond = 5.f;
constexpr int kSpiritAKill = 4;
constexpr float kProtect = 0.45f;             // s after a hit in which nothing else hurts

// ---- things to wear -----------------------------------------------------------------------------------
enum class Slot : int { Sack, Hat, Coat, Mittens, Boots, Charm, Count };
constexpr const char* kSlotName[int(Slot::Count)] = { "Sack", "Hat", "Coat", "Mittens", "Boots", "Charm" };
enum class Rarity : int { Plain, Fine, Rare, Fabled, Count };
constexpr const char* kRarityName[int(Rarity::Count)] = { "Plain", "Fine", "Rare", "Fabled" };
enum class Stat : int { Damage, Health, Armour, Speed, Crit, Haste, Warmth, Luck, Count };
// What a line of an item says: "+12 % damage".
constexpr const char* kStatText[int(Stat::Count)] = { "% damage", " health", " armour", "% speed", "% chance of a hard hit", "% quicker",
                                                      " health a second", "% more finds" };
constexpr const char* kStatWord[int(Stat::Count)] = { "Heavy", "Hearty", "Padded", "Swift", "Keen", "Brisk", "Warm", "Lucky" };
constexpr const char* kStatOf[int(Stat::Count)] = { "of Embers", "of the Bear", "of the Wall", "of the North Wind", "of the Raven", "of Bells",
                                                    "of the Hearth", "of the Star" };
struct Affix { uint8_t stat = 0; int16_t value = 0; };
struct Item {
    uint8_t slot = 0, rarity = 0, level = 1, base = 0, affixes = 0;
    int16_t power = 0;        // a sack: its damage; anything else: its armour
    Affix affix[4];
    bool Is() const { return level != 0 && power != 0; }
};
constexpr const char* kBase[int(Slot::Count)][4] = {
    { "Patched Sack", "Coal Sack", "Iron-bound Sack", "Midnight Sack" },
    { "Wool Hat", "Fur Hat", "Bell Hat", "Frost Crown" },
    { "Old Coat", "Quilted Coat", "Bearskin Coat", "Winter Mantle" },
    { "Knit Mittens", "Leather Mittens", "Studded Mittens", "Ember Gauntlets" },
    { "Worn Boots", "Snow Boots", "Hobnail Boots", "Sleigh-runner Boots" },
    { "Tin Bell", "Pine Charm", "Silver Star", "North Light" },
};
inline std::string NameOf(const Item& it) {
    std::string n = kBase[std::min<int>(it.slot, int(Slot::Count) - 1)][std::min<int>(it.base, 3)];
    if (it.affixes >= 1) n = std::string(kStatWord[it.affix[0].stat % int(Stat::Count)]) + " " + n;
    if (it.affixes >= 3) n += std::string(" ") + kStatOf[it.affix[1].stat % int(Stat::Count)];
    return n;
}
inline std::string LineOf(const Affix& a) {
    char b[64];
    std::snprintf(b, sizeof b, "+%d%s", int(a.value), kStatText[a.stat % int(Stat::Count)]);
    return b;
}
// The most a line of this kind can be on a thing of `level`.
inline int StatMost(Stat s, int level) {
    switch (s) {
    case Stat::Damage: return 8 + 2 * level;
    case Stat::Health: return 10 + 6 * level;
    case Stat::Armour: return 3 + 2 * level;
    case Stat::Speed: return 4 + level / 2;
    case Stat::Crit: return 3 + level / 2;
    case Stat::Haste: return 4 + level;
    case Stat::Warmth: return 1 + level / 3;
    default: return 5 + 2 * level;
    }
}
// How rare a find is, by a number 0 .. 1 and his luck (% more finds makes the better ones likelier).
inline Rarity RarityOf(float roll, int luck, bool big = false) {
    const float k = (1.f + float(std::clamp(luck, 0, 300)) / 100.f) * (big ? 2.5f : 1.f);
    const float fabled = std::min(0.25f, 0.02f * k), rare = std::min(0.40f, 0.10f * k), fine = std::min(0.50f, 0.28f * k);
    return roll < fabled ? Rarity::Fabled : roll < fabled + rare ? Rarity::Rare : roll < fabled + rare + fine ? Rarity::Fine : Rarity::Plain;
}
constexpr int kLinesOf[int(Rarity::Count)] = { 0, 1, 3, 4 };
// A thing found at `level` (the place's, 1 and up).
inline Item MakeItem(Rng& rng, int level, int luck, bool big = false, int slot = -1) {
    Item it;
    level = std::clamp(level, 1, 60);
    it.level = uint8_t(level);
    it.slot = uint8_t(slot >= 0 ? slot % int(Slot::Count) : int(rng.Next() * float(Slot::Count)) % int(Slot::Count));
    it.rarity = uint8_t(RarityOf(rng.Next(), luck, big));
    it.base = uint8_t(std::min(3, (level - 1) / 4 + (it.rarity == uint8_t(Rarity::Fabled) ? 1 : 0)));
    const float spread = 0.85f + 0.3f * rng.Next(), better = 1.f + 0.08f * float(it.rarity);
    it.power = int16_t(std::max(1.f, (it.slot == uint8_t(Slot::Sack) ? 22.f + 6.f * float(level) : 2.f + 1.5f * float(level)) * spread * better));
    it.affixes = uint8_t(kLinesOf[it.rarity]);
    for (int i = 0; i < it.affixes; ++i) {
        int stat = 0;
        for (int guard = 0; guard < 16; ++guard) {      // no kind twice
            stat = int(rng.Next() * float(Stat::Count)) % int(Stat::Count);
            bool taken = false;
            for (int k = 0; k < i; ++k) taken = taken || it.affix[k].stat == stat;
            if (!taken) break;
        }
        const int most = StatMost(Stat(stat), level);
        it.affix[i] = { uint8_t(stat), int16_t(std::max(1, int(float(most) * (0.5f + 0.5f * rng.Next()) + 0.5f))) };
    }
    return it;
}
// One number for "is this better": what it adds, roughly, in the same coin for every kind.
inline int Worth(const Item& it) {
    if (!it.Is()) return 0;
    int w = it.power * (it.slot == uint8_t(Slot::Sack) ? 3 : 6);
    static constexpr int kCoin[int(Stat::Count)] = { 6, 1, 5, 8, 8, 5, 20, 2 };
    for (int i = 0; i < it.affixes; ++i) w += it.affix[i].value * kCoin[it.affix[i].stat % int(Stat::Count)];
    return w;
}
// As text for the file he is kept in, and back. False: not an item.
inline std::string Pack(const Item& it) {
    char b[160];
    int n = std::snprintf(b, sizeof b, "%d %d %d %d %d %d", it.slot, it.rarity, it.level, it.base, it.power, it.affixes);
    for (int i = 0; i < it.affixes && i < 4; ++i) n += std::snprintf(b + n, sizeof b - size_t(n), " %d %d", it.affix[i].stat, it.affix[i].value);
    return b;
}
inline bool Unpack(const char* text, Item& it) {
    int v[14] = {};
    const int n = std::sscanf(text, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9],
                              &v[10], &v[11], &v[12], &v[13]);
    if (n < 6 || v[0] < 0 || v[0] >= int(Slot::Count) || v[1] < 0 || v[1] >= int(Rarity::Count) || v[2] < 1 || v[2] > 60 || v[3] < 0 || v[3] > 3 ||
        v[4] < 1 || v[4] > 30000 || v[5] < 0 || v[5] > 4 || n < 6 + 2 * v[5]) return false;
    it = {};
    it.slot = uint8_t(v[0]); it.rarity = uint8_t(v[1]); it.level = uint8_t(v[2]); it.base = uint8_t(v[3]); it.power = int16_t(v[4]); it.affixes = uint8_t(v[5]);
    for (int i = 0; i < it.affixes; ++i) {
        if (v[6 + 2 * i] < 0 || v[6 + 2 * i] >= int(Stat::Count) || v[7 + 2 * i] < 1 || v[7 + 2 * i] > 30000) return false;
        it.affix[i] = { uint8_t(v[6 + 2 * i]), int16_t(v[7 + 2 * i]) };
    }
    return true;
}

// ---- Santa himself ------------------------------------------------------------------------------------
constexpr int kBag = 18;
struct Hero {
    int level = 1, xp = 0;
    Item worn[int(Slot::Count)];
    Item bag[kBag];
    int kills = 0, deaths = 0, found = 0;
};
inline int XpToNext(int level) { const int l = std::max(1, level) - 1; return 100 + 60 * l + 15 * l * l; }
constexpr int kLevelMost = 40;
// Adds experience; how many levels that made.
inline int Gain(Hero& h, int xp) {
    int ups = 0;
    h.xp += std::max(0, xp);
    while (h.level < kLevelMost && h.xp >= XpToNext(h.level)) { h.xp -= XpToNext(h.level); ++h.level; ++ups; }
    if (h.level >= kLevelMost) h.xp = std::min(h.xp, XpToNext(h.level) - 1);
    return ups;
}
struct Stats {
    int health = 100, spirit = 100, armour = 0;
    float damage = 24.f;      // of one swing
    float speed = 1.f;        // x his run
    float crit = 0.05f;       // the chance of a hard hit, which counts double
    float haste = 1.f;        // every wait is divided by this
    float warmth = 0.5f;      // health a second
    int luck = 0;             // % more finds
};
inline Stats StatsOf(const Hero& h) {
    Stats s;
    int add[int(Stat::Count)] = {};
    int sack = 0;
    for (int i = 0; i < int(Slot::Count); ++i) {
        const Item& it = h.worn[i];
        if (!it.Is()) continue;
        if (i == int(Slot::Sack)) sack = it.power; else s.armour += it.power;
        for (int k = 0; k < it.affixes; ++k) add[it.affix[k].stat % int(Stat::Count)] += it.affix[k].value;
    }
    const int l = std::clamp(h.level, 1, kLevelMost) - 1;
    s.health = 100 + 14 * l + add[int(Stat::Health)];
    s.spirit = 100 + 2 * l;
    s.armour += add[int(Stat::Armour)];
    s.damage = float(sack ? sack : 20) * (1.f + 0.05f * float(l)) * (1.f + float(add[int(Stat::Damage)]) / 100.f);
    s.speed = 1.f + float(std::min(30, add[int(Stat::Speed)])) / 100.f;
    s.crit = std::min(0.6f, 0.05f + float(add[int(Stat::Crit)]) / 100.f);
    s.haste = 1.f + float(std::min(60, add[int(Stat::Haste)])) / 100.f;
    s.warmth = 0.5f + 0.1f * float(l) + float(add[int(Stat::Warmth)]);
    s.luck = add[int(Stat::Luck)];
    return s;
}
// What gets through his armour: less of a hit the more armour, never less than a quarter of it.
inline int Taken(int damage, int armour, int placeLevel) {
    const float a = float(std::max(0, armour)), cut = a / (a + 40.f + 12.f * float(std::max(1, placeLevel)));
    return std::max(1, int(float(damage) * (1.f - std::min(0.75f, cut)) + 0.5f));
}
// One hit of his: the damage and whether it was a hard one.
struct Blow { int damage = 0; bool hard = false; };
inline Blow Strike(const Stats& s, Skill with, Rng& rng) {
    Blow b;
    b.hard = rng.Next() < s.crit;
    b.damage = std::max(1, int(s.damage * Def(with).power * (0.9f + 0.2f * rng.Next()) * (b.hard ? 2.f : 1.f) + 0.5f));
    return b;
}
// Puts a find into the bag: the slot it went to, or -1 when the bag is full.
inline int Stow(Hero& h, const Item& it) {
    for (int i = 0; i < kBag; ++i) if (!h.bag[i].Is()) { h.bag[i] = it; return i; }
    return -1;
}
// Wears the thing in bag slot `i`; what he wore there goes into its place.
inline bool Wear(Hero& h, int i) {
    if (i < 0 || i >= kBag || !h.bag[i].Is()) return false;
    const int s = std::min<int>(h.bag[i].slot, int(Slot::Count) - 1);
    std::swap(h.worn[s], h.bag[i]);
    return true;
}

// ---- the creatures ------------------------------------------------------------------------------------
// The place's level: 1 for the first room of the first level, and one more for every level after it.
inline int FoeHealth(int base, int placeLevel) { return std::max(1, int(float(base) * (0.8f + 0.35f * float(std::max(1, placeLevel) - 1)))); }
inline int FoeTouch(int base, int placeLevel) { return std::max(1, int(float(base) * (0.7f + 0.22f * float(std::max(1, placeLevel) - 1)))); }
inline int FoeXp(int baseHealth, int placeLevel) { return std::max(1, baseHealth / 10 + 6 * std::max(1, placeLevel)); }
// Does it leave something behind? `big`: a brute.
inline bool Drops(float roll, int luck, bool big) { return roll < std::min(0.9f, (big ? 0.7f : 0.16f) * (1.f + float(std::clamp(luck, 0, 300)) / 300.f)); }

} // namespace scit::night::rules
