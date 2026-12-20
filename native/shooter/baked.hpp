#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
#include <type_traits>
namespace scit::shooter::baked {
// Private resources compiled into the same module as the reader.
struct Reader {
    const unsigned char* p;
    size_t left;
    template<class T> bool read(T* dst, size_t n=1) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (n>left/sizeof(T)) return false;
        if(n) std::memcpy(dst,p,sizeof(T)*n);
        p+=sizeof(T)*n; left-=sizeof(T)*n;
        return true;
    }
    template<class T> bool array(std::vector<T>& dst) {
        uint32_t count;
        if(!read(&count) || count>left/sizeof(T)) return false;
        dst.resize(count);
        return read(dst.data(),count);
    }
};
Reader resource(int id);
}
