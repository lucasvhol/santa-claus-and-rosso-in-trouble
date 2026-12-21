#pragma once
#include <algorithm>
#include <vector>
#include <cstdint>
namespace scit::rendering {
inline void FinishSuit(std::vector<uint8_t>& rgba,unsigned w,unsigned h){
    if(w<3 || h<3 || rgba.size()!=size_t(w)*h*4)return;
        // Keep baked shading and alpha. Restore fine edges in the diffuse map.
        const auto src=rgba;
        for(unsigned y=1;y<h-1;++y)for(unsigned x=1;x<w-1;++x){
            size_t p=4*(size_t(y)*w+x);
            int r=src[p],g=src[p+1],b=src[p+2];
            bool velvet=r>g*1.65 && r>b*1.55 && r>55 && abs(g-b)<36;
            bool cream=r>145 && abs(r-g)<22 && abs(b-g)<26;
            // Stagger the two halves of each knitted stitch. Midtones carry
            // the pattern, keeping the deep folds and bright trim smooth.
            const int column=int(x%12), row=int((y+6*(x/12%2)+abs(column-6))%12);
            constexpr int yarn[]={-7,-5,-2,1,4,6,5,3,1,0,-1,-4};
            const int knit=yarn[row]*std::clamp(std::min(r-55,245-r),0,60)/60;
            const int grain=int(((x*31u+y*97u)^(x*y*73u))%7)-3;
            for(int ch=0;ch<3;++ch){
                auto i=p+ch;
                int detail=4*src[i]-src[i-4]-src[i+4]-src[i-w*4]-src[i+w*4];
                // A soft fabric grain on the coat, warm reflected light on brass
                // and restrained highlights on the leather. The engine still lights the material.
                bool brass=r>110 && g>65 && g<r && b<g*.65;
                int tint=velvet?(ch==0?7:ch==1?-4:3):cream?(ch==0?4:ch==2?-5:1):0;
                if(velvet)tint+=grain/2+(r-125)/12+(ch==0?knit:knit/3);
                else if(cream)tint+=grain+(r-180)/10+std::clamp(detail/9,-4,4);
                else if(brass)tint+=ch==2?-4:std::max(0,(r-125)/6);
                else if(r<90 && b<90 && g<90)tint+=std::clamp(detail/12,-3,5);
                rgba[i]=uint8_t(std::clamp(int(src[i])+std::clamp(detail/7,-12,12)+tint,0,255));
            }
        }
 }
}
