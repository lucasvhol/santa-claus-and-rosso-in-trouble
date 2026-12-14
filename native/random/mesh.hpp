#pragma once
// The game's static meshes (.crf, "fknc"), as far as the Random chapter's relighting needs them:
// positions, normals and the lightmap UV stream of every part.
//
// Layout (checked on all 342 meshes in data_assets_win32.pak; 326 static, the rest skinned creatures and
// the sky): "fknc", u32 1, ..., u32 partCount at 0x18, f32 min[3] max[3] at 0x1C. Then per part, in order:
//   u32 vertexCount, u32 triangleCount, u16 indices[3 * triangleCount],
//   9-byte vertex format (02 21 80 01 0C 20 00 00 00 = static; 03 = skinned),
//   32-byte vertices: f32 pos[3], u8 normal[4] (n = (b - 128) / 127), tangent, 2 x i16 uv pairs, colour,
//   8-byte stream header (00 00 08 00 08 00 00 00), f32 lightmapUv[2] per vertex (0..1 in the piece's
//   lightmap rectangle of the .lmd), then the part's bounds and material chunk before the next part.
// A mesh has as many parts as its pieces have .lmd entries (21711 of 21711 lit pieces of the 20 chapter
// levels); which part is which entry is file order except for five meshes (MeshPartForLightmapPart).
#include <cstdint>
#include <string>
#include <vector>

namespace scit::random {

struct V3 { float x = 0, y = 0, z = 0; };

struct MeshPart {
    std::vector<V3> pos, normal;
    std::vector<float> lu, lv;          // lightmap UV per vertex
    std::vector<uint16_t> index;        // 3 per triangle
};

struct Mesh {
    std::vector<MeshPart> parts;
    V3 bmin, bmax;
    bool skinned = false;
};

// Which mesh part a .lmd part number means. File order for all but five meshes, measured with
// scit_level_tool partmap (our bake against the shipped texels for every pairing, all 20 chapter levels:
// 0.91-0.97 for the pairing below, 0.0-0.5 for file order). resourceLower: "house04.crf".
int MeshPartForLightmapPart(const std::string& resourceLower, int lmdPart);

// False (with why) for anything that is not a static mesh of this layout.
bool ParseMesh(const std::string& crf, Mesh& out, std::string& why);

} // namespace scit::random
