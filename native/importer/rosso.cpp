// Rosso Rabbit in Trouble in the HD game: its levels, and every piece, creature and pickup they use, from its own files.
//
// Both games come from one engine line, so the rules carry over: a piece's top is at its record's height, its footprint is
// its RADIUS (a square for RECTFORM and WALL, round for the others), its depth the mesh's. DECO never blocks: where it
// should, the levels have invisible pieces beside it. Each used element of Rosso's list becomes a new element (500 + its
// place in Rosso's list) of the HD class that behaves the same.
#include "importer/bake_level.hpp"
#include "importer/importer.hpp"
#include "importer/model.hpp"
#include "importer/texture.hpp"
#include "random/level.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <set>
#include <sstream>
#include <thread>

namespace scit::importer {
namespace {
constexpr uint32_t kFirstId = 500, kStillId = 850;   // kStillId: movers whose two ends are the same place
constexpr float kUnit = 0.01f;

std::string F(float v) { char b[32]; std::snprintf(b, sizeof b, "%.4g", double(v)); return b; }
std::string Stem(const std::string& path) {   // "gfx/creeper_big.x" -> "creeper_big"
    std::string s = path.substr(path.find_last_of('/') + 1);
    s = s.substr(0, s.find_last_of('.'));
    if (s.size() > 4 && s.compare(s.size() - 4, 4, "_000") == 0) s.resize(s.size() - 4);
    for (char& c : s) if (!isalnum(uint8_t(c))) c = '_';
    return s;
}
// The two lists' names for one piece: "Stump_Singel_Board" / "Stump_Single_Board", "Mover LARGE" / "Mover_Large".
std::string Norm(std::string n) {
    n = Key(n);
    for (char& c : n) if (c == ' ') c = '_';
    if (const auto i = n.find("singel"); i != std::string::npos) n.replace(i, 6, "single");
    if (n.size() > 2 && n.compare(n.size() - 2, 2, ".x") == 0) n.resize(n.size() - 2);
    return n;
}
bool Starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

struct HdElement { std::string cls; std::vector<std::string> lines; };
struct HdList {
    std::map<std::string, HdElement> byName;
    std::map<uint32_t, HdElement> byId;
};
HdList ParseHd(const std::string& text) {
    HdList out;
    std::istringstream in(text);
    HdElement e;
    std::string name;
    uint32_t id = 0;
    bool body = false;
    for (std::string l; std::getline(in, l);) {
        if (const auto c = l.find("//"); c != std::string::npos) l.resize(c);
        const auto a = l.find_first_not_of(" \t\r");
        if (a == std::string::npos) continue;
        l = l.substr(a, l.find_last_not_of(" \t\r") + 1 - a);
        if (Starts(l, "Element")) {
            const auto p = l.find('('), q1 = l.find('"'), q2 = l.find('"', q1 + 1), c = l.find(',', q2), z = l.find(')', c);
            if (p == std::string::npos || z == std::string::npos) continue;
            id = uint32_t(atoi(l.c_str() + p + 1));
            name = Norm(l.substr(q1 + 1, q2 - q1 - 1));
            e = {};
            for (char ch : l.substr(c + 1, z - c - 1)) if (isalpha(uint8_t(ch))) e.cls += ch;
        } else if (l[0] == '{') body = true;
        else if (l[0] == '}') { if (body) out.byName[name] = out.byId[id] = e; body = false; }
        else if (body) e.lines.push_back(l);
    }
    return out;
}
// What a new element takes over from the HD game's own of its kind: effects, sounds, glow, behaviour, not size or model.
bool Inherits(const std::string& line) {
    static const char* const own[] = { "Resource", "DetailRange", "Scaling", "Physic", "Radius", "AlignTextureUV", "AOQualityShift", "Animation", "Speed", "VerticalOffset",
                                       "RandomRotation", "CCTBehaviour", "Child", "Range", "Misc", "JumpHeight" };
    for (const char* o : own) {
        const size_t n = strlen(o);
        if (line.compare(0, n, o) == 0 && (line.size() == n || !isalpha(uint8_t(line[n])))) return false;
    }
    return !Starts(line, "RadiusYOffset");
}

struct Piece {
    std::string resource;
    random::Mesh mesh;             // as the game will read it (static ones)
    std::vector<float> side;       // per part, model units
    float lo = 0, hi = 0;          // model units, y
    int clips = 0;
    bool ok = false;
};

class Importer {
public:
    Importer(const Sources& s, Files& o, const LogFn& l) : src(s), out(o), log(l) {}
    bool Run() {
        std::string text, elements, physics, sounds;
        if (!src.rosso->Read("data/elements.txt", text) || !src.hd->Read("settings/elements.txt", elements) || !src.hd->Read("settings/physics.txt", physics) ||
            !src.hd->Read("audio/sound_sets.txt", sounds)) { log("rosso: element lists missing"); return false; }
        old = ParseOldElements(text);
        hd = ParseHd(elements);
        for (int i = 0; i < 23; ++i) {
            if (i == 18 || i == 19) continue;   // 18 is the picture behind the ending, 19 does not exist
            char n[32];
            std::snprintf(n, sizeof n, "levels/%03d.lvl", i);
            std::string f, err;
            OldLevel lv;
            if (!src.rosso->Read(n, f) || !ParseOldLvl(f, lv, err)) { log(std::string(n) + ": " + (err.empty() ? "missing" : err)); return false; }
            levels.push_back(std::move(lv));
        }
        for (auto& lv : levels) for (auto& r : lv.records) if (r.element >= 0 && size_t(r.element) < old.size()) Use(r);
        if (still.empty() && used.empty()) return false;
        for (int e : used) if (!Element(e, false)) return false;
        for (int e : still) if (!Element(e, true)) return false;
        Pictures();
        out["settings/elements.txt"] = elements + "\n\n// Rosso Rabbit in Trouble (made by definitive-import from the player's own copy)\n" + newElements;
        out["settings/physics.txt"] = physics + "\n\n" + newPhysics;
        out["audio/sound_sets.txt"] = sounds + "\n\n" + Sounds();
        log("rosso: " + std::to_string(used.size()) + " kinds of pieces, " + std::to_string(pieces.size()) + " models, " + std::to_string(textures.size()) + " pictures");
        for (size_t i = 0; i < levels.size(); ++i) if ((src.onlyLevel < 0 || src.onlyLevel == int(i < 18 ? i : i + 2)) && !Level(int(i))) return false;
        return true;
    }

private:
    const Sources& src;
    Files& out;
    const LogFn& log;
    std::vector<OldElement> old;
    HdList hd;
    std::vector<OldLevel> levels;
    std::set<int> used, still;
    std::map<std::string, Piece> pieces;
    std::map<std::string, Picture> textures;
    std::string newElements, newPhysics;
    std::set<std::string> bodies;

    static bool Same(const OldRecord& r) { return r.a[0] == r.b[0] && r.a[1] == r.b[1] && r.a[2] == r.b[2]; }
    static bool Travels(const OldElement& e) { return e.type == "MOVER" || e.type == "ELEVATOR" || e.type == "PILLAR_ELEVATOR" || e.type == "ELEVATORENEMY"; }
    // Rosso's giants had an invisible twin that made them wider: here their own reach is what counts.
    static bool Dropped(const OldElement& e) { return Starts(e.name, "Enemy_Dummy"); }
    void Use(const OldRecord& r) {
        const OldElement& e = old[size_t(r.element)];
        if (Dropped(e)) return;
        if (Travels(e) && Same(r)) still.insert(r.element); else used.insert(r.element);
        if (e.type == "ENEMY_SHOOT") used.insert(0);   // Chick_Shoot
    }

    std::string Texture(const std::string& name) {
        const std::string n = name.empty() ? "plain" : name;
        if (textures.count(n)) return "rr_" + n + "_c";
        Picture p;
        std::string f, err;
        bool ok = false;
        for (const char* pre : { "maps/", "maps/#" }) for (const char* end : { ".dds", ".tga" })
            if (!ok && src.rosso->Read(pre + n + end, f)) ok = DecodePicture(f, p, err);
        if (!ok) {
            if (n != "plain") log("rosso: picture " + n + " not found");
            p = {}; p.w = p.h = 16; p.px.assign(16 * 16 * 4, 200);
            for (size_t i = 3; i < p.px.size(); i += 4) p.px[i] = 255;
        }
        out["textures/rr_" + n + "_c.dds"]; out["textures/rr_" + n + "_x.dds"];   // made side by side in Pictures()
        textures[n] = std::move(p);
        return "rr_" + n + "_c";
    }

    void Pictures() {
        std::vector<std::thread> pool;
        std::vector<std::pair<const std::string, Picture>*> all;
        for (auto& t : textures) all.push_back(&t);
        std::atomic<size_t> next{ 0 };
        for (int t = 0; t < 4; ++t) pool.emplace_back([&] {
            for (size_t i; (i = next++) < all.size();) {
                Picture& p = all[i]->second;
                const int big = std::max(p.w, p.h), times = big <= 16 ? 0 : big <= 512 ? 2 : big <= 1024 ? 1 : 0;
                if (times) p = Enhance(p, times);
                out.at("textures/rr_" + all[i]->first + "_c.dds") = EncodeDds(p);
                out.at("textures/rr_" + all[i]->first + "_x.dds") = EncodeDds(Shine(p, 0.12f));
                p = {};
            }
        });
        for (auto& t : pool) t.join();
    }

    const Piece* Model3d(const OldElement& e) {
        const std::string stem = Stem(e.file);
        auto [it, fresh] = pieces.emplace(stem, Piece{});
        Piece& p = it->second;
        if (!fresh) return p.ok ? &p : nullptr;
        const bool animated = e.file.size() > 4 && e.file.compare(e.file.size() - 4, 4, ".ani") == 0;
        std::string file, err;
        XNode root;
        Model m;
        const std::string path = e.file.substr(0, e.file.find_last_of('.')) + ".x";
        if (!src.rosso->Read(path, file) || !ParseX(file, root, err) || !BuildModel(root, kUnit, m, err)) { log("rosso: " + path + ": " + (err.empty() ? "missing" : err)); return nullptr; }
        const bool creature = animated && !m.bones.empty();
        if (creature) {
            std::string a;
            std::vector<AniClip> clips;
            std::vector<santa_anim::Clip> caf;
            if (!src.rosso->Read(e.file, a) || !ParseAni(a, clips, err) || !BuildClips(root, clips, kUnit, m, caf, err)) { log("rosso: " + e.file + ": " + err); return nullptr; }
            for (size_t i = 0; i < caf.size(); ++i) out["assets/rr_" + stem + "_" + std::to_string(i) + ".caf"] = santa_anim::Encode(caf[i]);
            p.clips = int(caf.size());
        } else {
            m.bones.clear();
            // Garden beds lay 28 cm under their own edge and under the feet: nearly up to both now.
            if (stem.find("earth") != std::string::npos || stem.find("earht") != std::string::npos)
                for (auto& q : m.parts) for (auto& v : q.v) if (v.p.y < 0 && v.p.y > -0.045f && stem.find("platform") == std::string::npos && stem.find("stone") == std::string::npos) v.p.y *= 0.15f;
            Unwrap(m);
        }
        p.lo = 1e9f; p.hi = -1e9f;
        for (auto& q : m.parts) { p.side.push_back(q.lightSide); for (auto& v : q.v) { p.lo = std::min(p.lo, v.p.y); p.hi = std::max(p.hi, v.p.y); } }
        WriteOptions w;
        w.colour = [&](const std::string& t) { return Texture(t); };
        w.shine = [&](const std::string& t) { std::string n = Texture(t); n.back() = 'x'; return n; };
        w.surface = creature ? 0 : 0x14;
        p.resource = "rr_" + stem + ".crf";
        const std::string crf = WriteCrf(m, w);
        if (!creature && !random::ParseMesh(crf, p.mesh, err)) { log("rosso: " + stem + ": " + err); return nullptr; }
        out["assets/" + p.resource] = crf;
        p.ok = true;
        return &p;
    }

    // The HD element to learn from, for those without one of the same name.
    const HdElement* Teacher(const OldElement& e) const {
        const auto id = [&](uint32_t i) { const auto it = hd.byId.find(i); return it == hd.byId.end() ? nullptr : &it->second; };
        const auto misc = [&] { return e.misc.empty() || e.misc[0].size() < 3 ? 0 : atoi(e.misc[0].c_str() + 2); };
        const std::string n = Norm(e.name), &t = e.type;
        if (t == "BONUS") return id(343u + uint32_t(misc()));
        if (t == "SAVEPOINT") return id(354);
        if (t == "EXTRALIFE") return id(355);
        if (t == "EXIT") return id(107);
        if (t == "BULLET") return id(0);
        if (t == "ENEMY_SHOOT") return id(16);
        if (t == "ENEMY_HEDGEHOG") return id(12);
        if (Starts(n, "rabe")) return id(t == "ELEVATORENEMY" ? 10 : 9);
        if (Starts(n, "carrot")) return id(t == "ELEVATORENEMY" ? 8 : 5);
        if (Starts(n, "hedgehog")) return id(1);
        if (n == "egg" || Starts(n, "easter_egg")) return id(2);
        if (n == "tree_pricks_death_below") return id(213);
        if (t == "MOVER" || t == "ELEVATOR" || t == "PILLAR_ELEVATOR") return id(232);
        const auto it = hd.byName.find(n);
        return it == hd.byName.end() ? nullptr : &it->second;
    }

    std::string Body(const OldElement& e, const Piece& p) {
        const std::string n = Norm(e.name);
        const bool square = e.type == "RECTFORM" || e.type == "WALL" || Starts(n, "board") || n == "exit_grass" || (e.type == "PILLAR" && Starts(n, "wall"));
        float r = e.radius, depth = std::max(-p.lo * e.scaling, 0.f);
        const bool mover = Travels(e);
        const char* mat = mover ? (r > 2 ? "MoverLight" : "Mover") : Starts(n, "snow") ? "Snow" : Starts(n, "wall") || Starts(n, "stone") ? "Pavement"
                        : Starts(n, "board") || Starts(n, "tree") || Starts(n, "stump") ? "Wood" : "Grass";
        if (square && r > 1.4f && r < 1.7f) r = 1.5f;       // the 3 m grid: neighbours meet
        if (square && r > 4.5f) r = 4.5f;
        if (r > 0.7f) depth = std::max(depth, 0.8f);
        if (!square && e.noCameraCollision && r > 0.7f && e.type == "PLATTFORM") depth = 0.8f;   // leaves, flowers, creepers: nothing below them to bump into
        const float h = std::max(depth, 0.2f) / 2;
        const bool stump = square && e.radius > 1.2f && e.radius < 1.4f;
        std::string name = std::string("RR_") + (stump ? "S" : square ? "B" : "R") + "_" + mat + "_" + F(r) + "_" + F(h);
        for (char& c : name) if (c == '.') c = 'p';
        if (!bodies.insert(name).second) return name;
        const auto box = [&](float x, float z, int turn) {
            newPhysics += std::string("\tShape Box \"") + mat + "\" " + F(x) + " " + F(h) + " " + F(z) + "\tPos 0 " + F(-h) + " 0" + (turn ? "\tRot 0 " + std::to_string(turn) + ".0 0" : "") + "\n";
        };
        newPhysics += "PhysicBody (\"" + name + "\")\n{\n";
        if (stump) box(1.2f, 1.5f, 0);                      // as the game's own Stump_1x1
        else if (square) box(r, r, 0);
        else if (r < 0.5f) box(r * 0.9f, r * 0.9f, 0);
        else { box(r / 2, r, 0); box(r, r / 2, 0); box(r * 0.3535f, r * 1.0605f, 45); box(r * 0.3535f, r * 1.0605f, -45); }   // as Large_Grass_Platform
        newPhysics += "}\n";
        return name;
    }

    bool Element(int index, bool stands) {
        const OldElement& e = old[size_t(index)];
        const Piece* p = Model3d(e);
        if (!p) return false;
        const HdElement* t = Teacher(e);
        const std::string n = Norm(e.name), &ty = e.type;
        static const std::map<std::string, const char*> cls = {
            { "RECTFORM", "Rectform" }, { "WALL", "Wall" }, { "PILLAR", "Pillar" }, { "PLATTFORM", "Platform" }, { "DECO", "Decoration" }, { "MOVER", "Mover" }, { "ELEVATOR", "Mover" },
            { "PILLAR_ELEVATOR", "Mover" }, { "JUMPER", "Jumper" }, { "ELEVATORENEMY", "EnemyElevator" }, { "ENEMY", "Enemy" }, { "ENEMY_WL", "EnemyWaylist" }, { "ENEMY_SHOOT", "EnemyShooting" },
            { "ENEMY_HEDGEHOG", "EnemyRollOver" }, { "BULLET", "Bullet" }, { "EXIT", "Exit" }, { "BONUS", "Bonus" }, { "SAVEPOINT", "Savepoint" }, { "EXTRALIFE", "Extralife" } };
        const auto c = cls.find(ty);
        if (c == cls.end()) { log("rosso: " + e.name + ": unknown type " + ty); return false; }
        std::string k = c->second;
        if (stands) k = ty == "ELEVATORENEMY" ? "Enemy" : "Platform";
        const bool creature = p->clips > 0, solid = k == "Rectform" || k == "Wall" || k == "Pillar" || k == "Platform" || k == "Mover" || k == "Jumper" || k == "Exit";
        std::string b;
        const auto line = [&](const std::string& s) { b += "\t" + s + "\n"; };
        line("Resource \"" + p->resource + "\"");
        const bool ani = e.file.size() > 4 && e.file.compare(e.file.size() - 4, 4, ".ani") == 0;
        line("Scaling " + F(e.scaling * (ani ? 100.f : 1.f)));
        if (k == "Exit") line("Radius 1.35 0");
        else if (k == "Bonus" || k == "Savepoint" || k == "Extralife") { for (auto& l : t->lines) if (Starts(l, "Radius ")) line(l); }
        else if (k != "Decoration" && k != "Rectform" && k != "Wall") line("Radius " + F(e.radius) + " 0");
        if (solid) line("Physic \"" + Body(e, *p) + "\"");
        if (e.type == "PLATTFORM" && e.radius < 0.7f) line("CCTBehaviour Slide");
        if (e.speed > 0 && !stands) line("Speed " + F(e.speed));
        if (creature) {
            const std::string clip = "rr_" + Stem(e.file) + "_";
            const auto play = [&](const char* what, int i, const char* rate) { if (i < p->clips) line(std::string("Animation ") + what + " \"" + clip + std::to_string(i) + ".caf\" " + rate); };
            if (ty == "ENEMY_SHOOT") { play("Idle", 0, "0.6"); play("Attack", 1, "0.6"); }
            else if (Starts(n, "carrot")) play("Jump", 0, "0.6");
            else { play("Walk", 0, n.find("rolling") != std::string::npos ? "1.0" : Starts(n, "hedgehog") ? "0.55" : Starts(n, "rabe") ? "1.0" : "0.7"); if (ty == "ENEMY_HEDGEHOG") play("Attack", 1, "0.7"); }
        }
        if (ty == "ENEMY_SHOOT") line("Child \"RR_Chick_Shoot\"");
        // Numbers a class reads: Rosso's own, or those of the game's piece of the same kind.
        bool misc = false;
        if (ty == "BONUS") { const int i = atoi(e.misc.empty() || e.misc[0].size() < 3 ? "0" : e.misc[0].c_str() + 2); line("Misc 0 " + std::to_string(i)); misc = true; }
        else for (auto& m : e.misc) { line("Misc " + m); misc = true; }
        if (e.range > 0) line("Range " + F(e.range));
        if (e.jumpHeight > 0) line("JumpHeight " + F(e.jumpHeight));
        static const std::map<std::string, const char*> voice = { { "egg", "RR_Egg" }, { "easter_egg", "RR_Egg" }, { "carrot", "RR_Carrot" }, { "chick", "RR_Chick" } };
        const char* own = nullptr;
        for (auto& [who, set] : voice) if (Starts(n, who.c_str()) && ty != "BONUS" && ty != "BULLET") own = set;
        if (t) for (auto& l : t->lines) {
            if (!misc && Starts(l, "Misc")) { line(l); continue; }
            if (!Inherits(l)) continue;
            if (own && Starts(l, "Sound")) {
                if (Starts(l, "Sound Footsteps")) continue;
                const auto q = l.find('"'), z = l.find('"', q + 1);
                if (q == std::string::npos || z == std::string::npos) continue;
                if (Starts(l, "Sound Jump") && ty == "ENEMY_SHOOT") continue;
                line(l.substr(0, q + 1) + own + l.substr(z));
                continue;
            }
            line(l);
        }
        const auto flag = [&](bool on, const char* f) { if (on && b.find(std::string("\t") + f) == std::string::npos) line(f); };
        flag(e.noCameraCollision, "NoCameraCollision");
        flag(e.noShadow, "NoShadow");
        flag(e.noRotation, "NoRotation");
        const bool lit = !creature && (k == "Rectform" || k == "Wall" || k == "Pillar" || k == "Platform" || k == "Exit" || k == "Decoration");
        if (n == "flowers" && lit) { flag(true, "IgnoreAOReceive"); flag(true, "IgnoreAOCasting"); }
        std::string name = "RR_" + e.name;
        for (char& ch : name) if (ch == ' ' || ch == '.') ch = '_';
        newElements += "Element (" + std::to_string((stands ? kStillId : kFirstId) + uint32_t(index)) + ", \"" + name + (stands ? "_Still" : "") + "\", " + k + ")\n{\n" + b + "}\n";
        return true;
    }

    std::string Sounds() {
        std::string t;
        const auto set = [&](const char* name, const char* numbers, std::initializer_list<const char*> files) {
            int i = 0;
            std::string pre = std::string(name);
            for (char& c : pre) c = char(tolower(uint8_t(c)));
            for (const char* f : files) {
                std::string wav;
                char n[8];
                std::snprintf(n, sizeof n, "_%02d", ++i);
                if (src.rosso->Read(std::string("sfx/") + f + ".wav", wav)) out["audio/sounds/" + pre + n + ".wav"] = wav;
            }
            t += std::string("Set3D (\"") + name + "\", " + numbers + ")\n{\n\tFiles \"" + pre + "_\"\n}\n\n";
        };
        set("RR_Egg", "0.9, 20,\t\t3, 15", { "egg01", "egg02" });
        set("RR_Carrot", "0.8, 10,\t\t6, 22", { "carrot" });
        set("RR_Chick", "1.2, 6,\t\t6, 25", { "bird" });
        return t;
    }

    static std::string Sky(float floor, int i) {
        // A spring day: clear in the morning of each chapter, warmer towards its end. The fog keeps to the depths.
        static const char* const sun[4] = { "1.00 0.93 0.76\t0.62", "1.00 0.90 0.68\t0.64", "1.00 0.86 0.60\t0.66", "1.00 0.78 0.50\t0.68" };
        static const char* const angles[4] = { "100.0\t-52.0", "110.0\t-46.0", "120.0\t-40.0", "130.0\t-32.0" };
        const size_t k = size_t(i % 4);
        return std::string("AmbientLightColor 0\t0.33 0.38 0.45\t0.90\nAmbientLightColor 1\t0.20 0.23 0.17\t0.90\nDirectionalLightColor\t") + sun[k] + "\nDirectionalLightAngles\t" + angles[k] +
               "\nFogColor\t0.60 0.75 0.82\nFogDepthRanges\t90  60\nFogHeightRanges\t" + F(floor - 14.f) + "  14\nSkyColors\t2.2 3.6 4.4\t2.6 3.4 3.4\nSkySunColors\t2.4 2.2 1.6\t0.8 0.7 0.5\n" +
               "SnowFieldLowerYLimit\t" + std::to_string(int(std::floor(floor / 14.f))) + "\n";
    }

    bool Level(int i) {
        const int file = i < 18 ? i : i + 2;                                  // 0-17, 20-22
        const int chapter = kRossoChapters + (i < 16 ? i / 4 : i < 18 ? 4 : 5);
        const int slot = i < 16 ? 601 + i % 4 : i < 18 ? 603 + (i - 16) : 602 + (i - 18);   // a short chapter ends the slot, so its last level ends it
        level::Level lv;
        std::vector<LitPiece> lit;
        float floor = 1e9f, exit[3] = { 0, 0, 0 };
        bool haveExit = false;
        int presents = 0;
        for (auto& r : levels[size_t(i)].records) {
            if (r.element < 0 || size_t(r.element) >= old.size()) continue;
            const OldElement& e = old[size_t(r.element)];
            if (Dropped(e)) continue;
            const bool stands = Travels(e) && Same(r);
            level::Record q;
            q.element = (stands ? kStillId : kFirstId) + uint32_t(r.element);
            q.index = int32_t(lv.records.size());
            q.a = { r.a[0], r.a[1], r.a[2] };
            q.b = { r.b[0], r.b[1], r.b[2] };
            q.rotation = uint8_t(r.rot & 3);
            q.path = r.path;
            const std::string& ty = e.type;
            if (ty == "EXIT") { std::copy(r.a, r.a + 3, exit); haveExit = true; }
            presents += ty == "BONUS";
            if (ty == "RECTFORM" || ty == "PLATTFORM") floor = std::min(floor, r.a[1]);
            const Piece& p = pieces.at(Stem(e.file));
            const bool isLit = (ty == "RECTFORM" || ty == "WALL" || ty == "PILLAR" || ty == "PLATTFORM" || ty == "DECO" || ty == "EXIT") && p.clips == 0 && p.hi - p.lo > 0.05f;
            const bool sheet = Norm(e.name) == "flowers";
            if (isLit || (sheet && !p.mesh.parts.empty())) {
                LitPiece l;
                l.mesh = &p.mesh;
                l.at.turns = q.rotation;
                l.at.scale = e.scaling;
                l.at.at = { r.a[0], r.a[1], r.a[2] };
                l.record = uint32_t(lv.records.size());
                l.casts = !sheet;
                const std::string name = Norm(e.name);
                for (const char* a : { "fir_tree", "leaf", "flower", "creeper", "blade", "blume" }) l.airy |= name.find(a) != std::string::npos;
                if (!sheet) for (float s : p.side) l.side.push_back(s * e.scaling);
                lit.push_back(std::move(l));
            } else if (ty == "RECTFORM" && p.hi - p.lo <= 0.05f && p.clips == 0) {   // flat floors
                LitPiece l;
                l.mesh = &p.mesh;
                l.at.turns = q.rotation;
                l.at.scale = e.scaling;
                l.at.at = { r.a[0], r.a[1], r.a[2] };
                l.record = uint32_t(lv.records.size());
                for (float s : p.side) l.side.push_back(s * e.scaling);
                lit.push_back(std::move(l));
            }
            lv.records.push_back(q);
        }
        for (auto& w : levels[size_t(i)].paths) {
            level::Path p;
            p.id = w.id;
            for (auto& x : w.points) p.points.push_back({ x[0], x[1], x[2] });
            lv.paths.push_back(std::move(p));
        }
        const uint32_t head[2] = { 1, i < 16 ? 600u : 720u };
        const float start[4] = { 0, 18, 0, 90 };
        memcpy(lv.trailer, head, 8);
        memcpy(lv.trailer + 8, start, 16);
        const std::string dir = "hard/" + std::to_string(chapter) + "/", base = dir + "levels/" + std::to_string(slot);
        std::map<std::string, std::string> pages;
        const level::Lightmap lm = BakeLevel(lit, slot, pages);
        for (auto& [n, d] : pages) out[dir + n] = std::move(d);
        out[base + ".dat"] = level::Pack(lv);
        out[base + ".lmd"] = level::WriteLightmap(lm);
        out[base + ".txt"] = Sky(floor, i);
        std::string& info = out[dir + "chapter.txt"];
        if (info.empty()) info = "seed 1\nhard " + std::to_string(chapter) + "\nversion " + std::to_string(kRossoVersion) + "\n";
        if (haveExit) info += "exit " + std::to_string(slot) + " " + F(exit[0]) + " " + F(exit[1]) + " " + F(exit[2]) + "\n";
        log("rosso level " + std::to_string(file) + ": " + std::to_string(lv.records.size()) + " pieces, " + std::to_string(presents) + " presents, " + std::to_string(lm.pages.size()) + " light pages" + (haveExit ? "" : ", NO EXIT"));
        return true;
    }
};
} // namespace

bool ImportRosso(const Sources& s, Files& out, const LogFn& log) { return s.rosso && Importer(s, out, log).Run(); }
} // namespace scit::importer
