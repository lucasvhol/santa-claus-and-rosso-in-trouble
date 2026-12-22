// Everything the importer makes, in one call: for definitive-import and for the installer.
#include "importer/importer.hpp"
#include <filesystem>
namespace scit::importer {
namespace fs = std::filesystem;

OldGames FindOldGames(const std::wstring& folder) {
    OldGames g;
    std::error_code ec;
    if (folder.empty() || !fs::is_directory(folder, ec)) return g;
    int seen = 0;
    for (auto it = fs::recursive_directory_iterator(folder, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (++seen > 60000) break;   // a whole drive was chosen: enough
        std::wstring n = it->path().filename().wstring();
        for (wchar_t& c : n) c = wchar_t(towlower(c));
        std::wstring* to = n == L"bb.xpk" ? &g.rosso : n == L"xmas.xpk" ? &g.classic : n == L"m3.wav" ? &g.rossoMusic : n == L"m02b.wav" ? &g.classicMusic : nullptr;
        if (to && to->empty()) *to = it->path().wstring();
    }
    return g;
}

bool ImportAll(const std::wstring& hdFolder, const OldGames& old, int onlyLevel, Files& out, const LogFn& log) {
    std::string err;
    random::GameData hd;
    if (!hd.Open(hdFolder, err)) { log("HD game: " + err); return false; }
    Xpk classic, rosso;
    const bool haveC = !old.classic.empty() && classic.Open(old.classic, err), haveR = !old.rosso.empty() && rosso.Open(old.rosso, err);
    log(std::string("Santa Claus in Trouble (2002): ") + (haveC ? "found" : "not found"));
    log(std::string("Rosso Rabbit in Trouble (2004): ") + (haveR ? "found" : "not found"));
    const Sources src{ &hd, haveC ? &classic : nullptr, haveR ? &rosso : nullptr, onlyLevel };
    bool ok = ImportHeroes(src, out, log);
    if (haveR) ok &= ImportRosso(src, out, log);
    ok &= ImportExtras(src, old.classicMusic, old.rossoMusic, out, log);
    return ok;
}
}
