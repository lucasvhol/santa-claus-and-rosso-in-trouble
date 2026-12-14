#pragma once
// v10 Hard chapters: the design's version. scit-levels.exe writes it into each Hard chapter's chapter.txt;
// the mod rebuilds a chapter whose version differs (bump it whenever BuildHardChapter's output changes).
namespace scit::random {
constexpr int kHardVersion = 2;   // v12: obstacles, cross-chapter stretches, a level backwards
}
