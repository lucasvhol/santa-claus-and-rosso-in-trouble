#pragma once
#include <algorithm>
#include <vector>
#include <cstdint>
namespace scit::rendering {
inline void FinishSuit(std::vector<uint8_t>& rgba,unsigned w,unsigned h){
    if(w<3 || h<3 || rgba.size()!=size_t(w)*h*4)return;
        // Keep baked shading and alpha. Restore fine edges in the diffuse map.
        const auto src=rgba;
        for(int y=1;y<h-1;++y)for(int x=1;x<w-1;++x){
            size_t p=4*(size_t(y)*w+x);
            int r=src[p],g=src[p+1],b=src[p+2];
            bool velvet=r>g*1.55 && r>b*1.45;
            bool cream=r>145 && abs(r-g)<22 && abs(b-g)<26;
            for(int ch=0;ch<3;++ch){
                auto i=p+ch;
                int detail=4*src[i]-src[i-4]-src[i+4]-src[i-w*4]-src[i+w*4];
                // A soft fabric grain on the coat, warm reflected light on brass
                // and restrained highlights on the leather. The engine still lights the material.
                int grain=int(((x*31u+y*97u)^(x*y*73u))%7)-3;
                bool brass=r>110 && g>65 && g<r && b<g*.65;
                int tint=velvet?(ch==0?7:ch==1?-4:3):cream?(ch==0?4:ch==2?-5:1):0;
                if(velvet)tint+=grain+(r-125)/12;
                else if(cream)tint+=grain/2+(r-180)/10;
                else if(brass)tint+=ch==2?-4:std::max(0,(r-125)/6);
                else if(r<90 && b<90 && g<90)tint+=std::clamp(detail/12,-3,5);
                rgba[i]=uint8_t(std::clamp(int(src[i])+detail/7+tint,0,255));
            }
        }
 }
}
