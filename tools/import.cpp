// definitive-import: reads the older games from the player's own folders and writes what the HD game needs of them.
//
//   definitive-import <HD game folder> <folder with the old games> [out folder = the game's bin_win32] [only this level of Rosso's]
#include "importer/importer.hpp"
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
using namespace scit::importer;

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) { std::cerr << "usage: definitive-import <HD game folder> <old games folder> [out folder]\n"; return 2; }
    const fs::path game = argv[1], old = argv[2], out = argc > 3 ? fs::path(argv[3]) : game / "bin_win32";
    const LogFn log = [](const std::string& s) { std::cout << s << std::endl; };
    std::error_code ec;
    Files files;
    const bool ok = ImportAll(game.wstring(), FindOldGames(old.wstring()), argc > 4 ? _wtoi(argv[4]) : -1, files, log);
    if (files.empty()) return 1;
    size_t bytes = 0;
    for (auto& [name, data] : files) {
        const fs::path p = out / name;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream f(p, std::ios::binary | std::ios::trunc);
        if (!f.write(data.data(), std::streamsize(data.size()))) { log("can't write " + p.string()); return 1; }
        bytes += data.size();
    }
    // The chapter in the playing slot is a copy of an older import: without its note it is put there again.
    fs::remove(out / "levels" / "random_chapter.txt", ec);
    log(std::to_string(files.size()) + " files, " + std::to_string(bytes / 1024) + " KB");
    return ok ? 0 : 1;
}
