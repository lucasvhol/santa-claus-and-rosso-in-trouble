#pragma once
// v27 Hard levels of their own: a level drawn as a plan (random/blueprints/*.inc) is turned into a real one.
//
// Units: x and z in cells of 3 m (the size of a floor tile), y in metres. One command a line, # starts a comment.
//   level <601..604> like <NNN> time <s> face <degrees> name <text>
//                                         the level whose settings and sky it takes; Santa starts at 0 0
//   floor x z nx nz y [d<metres>] [ice]   tiles, x z = the first one; d = brick fronts below, that deep
//   road y x z x z ... [d<m>] [ice]       a path one tile wide along these corners
//   hop <stone|ice|pillar|snow|snowS|iceS|iceL|ground|groundS> [d<m>] x z y  x z y ...   single places to stand
//   ring x z nx nz <type> <from> <count> <stride> <y> <rise> [d<m>] [ccw]
//                                         places around a building (x z nx nz = its tiles), clockwise from its south-west corner
//   lift <S|L> x z y  x z y [once]        a moving platform; once = it doesn't go back and forth by itself
//   jump x z y                            a jump pad
//   trap <A|B> x z y                      a platform that flips over
//   exit x z y | save x z [y] | life x z [y]
//   a|b|c [@y] x z  x z ...               presents, 1 m above the highest floor there (@y: that isn't above y)
//   row <a|b|c> x z y  x z y  n           n presents along a line, 1 m above these heights
//   walk <creature> x z y  x z y ...      a creature walking up and down these points
//   foe <element> x z y <n|e|s|w>         a creature or hazard standing there
//   line <element> x z y  x z y           one moving straight between two points
//   prop <element> x z y [quarter turns]
//   rail <n|e|s|w> x z n y                a fence of n tiles along that side
//   sign <n|e|s|w> x z y
//   side ... endside                      what is between is only for Santa's new moves (checked with their reach)
//   woods <seed> <trees> <houses> <y>     scenery around it all, on a ground at height y
#include "random/levelgen.hpp"

namespace scit::random {

struct BlueprintReport {
    int number = 0;
    std::string name;
    int tiles = 0, walls = 0, records = 0, presents[3] = {}, creatures = 0, saves = 0;
    float length = 0;                        // m from the start to the exit, the shortest way
    std::vector<std::string> problems;       // empty = fine
    std::string route;                       // the places of the shortest way (for the designer)
};

// The plans of a Hard chapter (four levels), or empty when it has none yet.
std::string BlueprintOf(int chapter);
// Builds levels 601-604 from plans. False only when it can't be built; design mistakes are in the reports.
bool BuildBlueprints(const levelgen::ReadFn& read, const std::string& plans, levelgen::Chapter& out,
                     std::vector<BlueprintReport>& reports, std::string& err);

} // namespace scit::random
