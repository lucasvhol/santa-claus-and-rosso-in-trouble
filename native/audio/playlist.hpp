#pragma once
// v35: which track plays and from where, without FMOD (music_player.cpp does the playing, tests/native_tests check it).
// A track that is interrupted (back to the menu, another soundtrack) goes on where it stopped; only one that played to
// its end makes room for the next.
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace scit::audio::music {

struct Track {
    std::wstring path;   // empty = the game's own track
    bool menu = false;   // a front-end track (classic "Menu"): always from its beginning
};

class Deck {
public:
    struct Cue { Track track; unsigned ms = 0; };

    // What plays now for this soundtrack, in a level or in the menus. `list` is never empty.
    Cue Start(const std::vector<Track>& list, int source, bool level, bool shuffle) {
        Place& p = places_[{ source, level }];
        for (const Track& t : list) if (p.on && t.path == p.path) return { t, Position(t) };
        const Track t = Next(list, p, shuffle);
        p = { true, true, t.path };
        return { t, Position(t) };
    }
    void Interrupted(int source, bool level, const std::wstring& path, unsigned ms) {
        places_[{ source, level }] = { true, true, path };
        at_[path] = ms;
    }
    void Ended(int source, bool level, const std::wstring& path) {
        places_[{ source, level }] = { false, true, path };
        at_.erase(path);
    }

private:
    struct Place { bool on = false, any = false; std::wstring path; };   // on: still in the middle of `path`; any: `path` was the last one

    unsigned Position(const Track& t) const {
        const auto it = at_.find(t.path);
        return t.menu || it == at_.end() ? 0 : it->second;
    }
    Track Next(const std::vector<Track>& list, const Place& p, bool shuffle) {
        if (list.size() == 1) return list[0];
        size_t last = list.size();
        for (size_t i = 0; p.any && i < list.size(); ++i) if (list[i].path == p.path) last = i;
        if (!shuffle) return list[last == list.size() ? 0 : (last + 1) % list.size()];
        if (last == list.size()) return list[std::uniform_int_distribution<size_t>(0, list.size() - 1)(rng_)];
        const size_t i = std::uniform_int_distribution<size_t>(0, list.size() - 2)(rng_);   // any but the last one
        return list[i < last ? i : i + 1];
    }

    std::map<std::pair<int, bool>, Place> places_;
    std::map<std::wstring, unsigned> at_;   // where an interrupted track stopped, ms
    std::mt19937 rng_{ std::random_device{}() };
};

} // namespace scit::audio::music
