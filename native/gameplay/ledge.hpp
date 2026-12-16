#pragma once
// v19.1: finds edges to hold on to, with rays against the level's fixed geometry (moving boards are not in it). The
// rules are in exp_math.hpp, the moves themselves in moves.cpp. Call only inside Santa's controller move.
namespace scit::gameplay::ledge {

struct Edge {
    float toX = 0.f, toZ = 1.f;      // straight toward the wall, unit
    float top = 0.f;                 // the edge's height
    float dist = 0.f;                // from the searching point to the wall, along the search
    float x = 0.f, z = 0.f;          // a place on top, 0.3 m behind the edge
};
struct Look { float wallAt = 1.0f, reach = 0.8f, topFrom = 2.4f; };   // above the feet, ahead, above the feet

// A wall ahead (dx, dz: unit) of a point at (x, feet, z), and a flat top on it.
bool Find(void* controller, float x, float feet, float z, float dx, float dz, const Look& look, Edge& out);
bool Room(void* controller, const Edge& e, float height);              // nothing above the top for `height`
bool Drop(void* controller, float x, float y, float z, float depth);   // no floor within `depth` below

} // namespace scit::gameplay::ledge
