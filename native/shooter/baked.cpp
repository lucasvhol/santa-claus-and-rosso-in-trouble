#include "shooter/baked.hpp"
#include <windows.h>
extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace scit::shooter::baked {
Reader resource(int id) {
    auto mod=reinterpret_cast<HMODULE>(&__ImageBase);
    auto res=FindResourceW(mod,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
    if (!res) return {};
    auto data=static_cast<const unsigned char*>(LockResource(LoadResource(mod,res)));
    return {data,data ? SizeofResource(mod,res) : 0u};
}
}
