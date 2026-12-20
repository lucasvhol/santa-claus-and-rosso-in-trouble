#include "shooter/view_mesh.hpp"
#include "shooter/paint.hpp"
#include "shooter/sfx_synth.hpp"
#include <fstream>
#include <filesystem>
using namespace scit::shooter;
namespace {
std::ofstream rc, out;
void start(int id) {
    if(out.is_open()) out.close();
    auto path=std::filesystem::absolute("asset"+std::to_string(id)+".bin").generic_string();
    rc << id << " RCDATA \"" << path << "\"\n";
    out.open(path,std::ios::binary);
}
template<class T> void write(const T& x) {
    static_assert(std::is_trivially_copyable_v<T>);
    out.write(reinterpret_cast<const char*>(&x),sizeof(x));
}
template<class T> void array(const std::vector<T>& a) {
    write(uint32_t(a.size()));
    if(!a.empty()) out.write(reinterpret_cast<const char*>(a.data()),a.size()*sizeof(T));
}
}
int main() {
    rc.exceptions(std::ios::badbit|std::ios::failbit);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    rc.open("blizzard.rc");
    for(int look : {1,2}) {
        vm::SetLook(look);
        for(int i=0;i<int(math::Gun::Count);++i) {
            const auto& m=vm::Weapon(math::Gun(i));
            start(500+look*10+i);
            write(static_cast<const vm::RigData&>(m));
            write(uint32_t(m.parts.size()));
            for(auto& p:m.parts) {
                write(p.id); write(p.glow); write(p.mat); write(p.arm); write(p.hand);
                array(p.v); array(p.ix);
            }
        }
    }
    for(int i=0;i<paint::kMats;++i) {
        if(i==paint::kSanta) continue;
        std::vector<uint32_t> px;
        paint::Make(paint::Mat(i),px);
        start(600+i); array(px);
    }
    for(int i=0;i<int(sfx::Id::Count);++i) {
        if(i<=16){start(800+i); array(sfx::Refined(sfx::Id(i)));}
        start(700+i); array(sfx::Make(sfx::Id(i)));
    }
    out.close(); rc.close();
}
