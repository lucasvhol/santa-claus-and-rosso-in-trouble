#pragma once
// v10 Hard chapters: the design's version. scit-levels.exe writes it into each Hard chapter's chapter.txt;
// the mod rebuilds a chapter whose version differs.
//
// v27: a Hard chapter goes by an id. 1-5 = Remix (the original levels made longer, BuildHardChapter),
// 11-15 = New (levels of their own, blueprint.hpp). Folder, records and the co-op message all use the id.
#include <string>

namespace scit::random {
constexpr int kHardVersion = 2;   // Remix: bump whenever BuildHardChapter's output changes (v12)
constexpr int kPlanBuilder = 2;   // New: bump when BuildBlueprints or its light changes; a changed plan shows by itself

constexpr int kNewHard = 10;
constexpr int HardChapterOf(int id) { return id > kNewHard ? id - kNewHard : id; }
constexpr bool IsNewHard(int id) { return id > kNewHard; }

bool HardExists(int id);               // 1-5, and 11-15 where there is a plan
int HardVersionOf(int id);             // what chapter.txt must say (0: no such chapter)
unsigned HardFingerprint();            // all of them in one number: both sides of a co-op game must have the same
std::string HardChapterTitle(int id);  // "Moonlit Towers", "Frozen Wilds", ... (New only, else empty)
std::string HardLevelNames(int id);    // "Twin Towers, The High Wall, ..." (New only)
}
