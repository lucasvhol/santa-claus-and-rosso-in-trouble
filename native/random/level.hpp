#pragma once
// Ported from the author's earlier santa-patcher project (patcher/level.h), v9 Random chapter.
// Santa Claus in Trouble level files (levels/NNN.dat). Format notes: docs/levels.md.
#include <cstdint>
#include <string>
#include <vector>

namespace level {

struct Vec3 { float x = 0, y = 0, z = 0; };

struct Record {
    uint8_t  kind = 1;        // 1 = element, 0 = empty slot (1 byte in the file)
    uint32_t element = 0;     // id in settings/elements.txt
    int32_t  index = 0;       // editor id / group (version 3 files only)
    Vec3     a, b;            // position; b = end position for movers, == a otherwise
    uint8_t  rotation = 0;    // quarter turns
    int32_t  path = -1;       // waypoint path id, -1 = none
};

struct Path {
    int32_t id = 0;
    std::vector<Vec3> points;
};

struct Level {
    uint8_t version = 3;
    std::vector<Record> records;
    std::vector<Path> paths;
    std::string extra;        // decompressed bytes after the paths (none in the shipped levels)
    uint8_t trailer[24] = {}; // uncompressed: u32 theme?, u32 time?, vec3 spawn?, f32 yaw?
};

// levels/NNN.lmd: baked lightmap placement. u32 count, count x {u32 record (index in the .dat record
// list), u32 part, f32 x, y, w, h (0..1 in the page), u32 page}, then u32 pageCount and that many
// {u32 len, char name[len]} texture names ("lmaps_201_03" -> textures/lmaps_201_03.dds).
struct LightEntry { uint32_t record = 0, part = 0; float x = 0, y = 0, w = 0, h = 0; uint32_t page = 0; };
struct Lightmap {
    std::vector<LightEntry> entries;
    std::vector<std::string> pages;
};
bool ParseLightmap(const std::string& file, Lightmap& lm, std::string& err);
std::string WriteLightmap(const Lightmap& lm);

// FastLZ, levels 1 and 2 (level from the first byte). Returns false on a malformed stream.
bool Decompress(const uint8_t* src, size_t len, size_t rawSize, std::string& out);
// Valid FastLZ level-1 stream made of literal runs only (no compression).
std::string StoreLiteral(const std::string& raw);

bool Unpack(const std::string& file, std::string& raw, Level* parsed, std::string& err);  // .dat -> body
bool ParseBody(const std::string& raw, Level& lv, std::string& err);
std::string WriteBody(const Level& lv);
std::string Pack(const Level& lv);  // full .dat file

}  // namespace level
