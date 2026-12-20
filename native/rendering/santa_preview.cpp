#include "rendering/santa_preview.hpp"
#include "anim/preview_scene.hpp"
#include <future>
#include <memory>

namespace scit::rendering {
namespace {
struct Studio {
    Assets actor;
    std::vector<uint8_t> source,finished;
    int finish=-1;
    Shot shot;
    std::string spec;
    ULONGLONG start=0,last=0;
};
std::unique_ptr<Studio> OpenStudio(){
    wchar_t file[MAX_PATH]{};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    std::wstring dir=file;
    auto s=std::make_unique<Studio>();
    if(!Load(dir.substr(0,dir.find_last_of(L"\\/")),s->actor) || s->actor.bones.size()!=48)return {};
    s->source=s->actor.tex;
    s->finished=s->source;
    FinishSuit(s->finished,s->actor.tw,s->actor.th);
    return s;
}
}
bool PreviewFrame(IDirect3DDevice9* device,IDirect3DTexture9*& texture,const menu::SantaView& v,const core::ModConfig& cfg){
    static auto loading=std::async(std::launch::async,OpenStudio);
    static std::unique_ptr<Studio> studio;
    if(loading.valid()){
        if(loading.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return false;
        try{studio=loading.get();}catch(...){return false;}
    }
    if(!studio)return false;
    auto& s=*studio;
    const auto now=GetTickCount64();
    if(texture && now-s.last<40)return true;
    auto& a=s.actor;
    const int hue=cfg.suit_colour==4?int(now/900%18)*20:std::array<int,4>{0,120,222,44}[std::clamp(cfg.suit_colour,0,3)];
    int key=(cfg.plusSuit?400:0)+hue;
    if(key!=s.finish){
        a.tex=cfg.plusSuit?s.finished:s.source;
        a.tailored=cfg.plusSuit;

        if(hue)anim::skin::RecolourSuit(a.tex,a.tw,a.th,float(hue));
        s.finish=key;
    }
    bool plus=cfg.santa_anims==3;
    const char* speed[]={"1.7","6","9"};
    std::string spec;
    switch(v.clip){
        case 0:spec=plus?"plusstand:0":cfg.santa_anims?"stand:0":"idle";break;
        case 1:case 2:case 3:spec=cfg.santa_anims?std::string(plus?"plus:":cfg.santa_anims==1?"step:":"go:")+speed[v.clip-1]:"run";break;
        case 4:spec=plus?"plusarc":cfg.santa_anims?"jump":"oldjump";break;
        case 5:spec=plus?"plusstand:3":"stand:3";break;
        default:spec="move:"+std::to_string(kMvSwipe1);
    }
    if(s.spec!=spec){
        s.shot={};
        if(!MakeShot(a,spec,s.shot))return false;
        s.spec=spec;s.start=now;
    }
    float time=float(now-s.start)*.001f;
    float phase=std::fmod(time*s.shot.rate/std::max(.01f,s.shot.clip.duration),1.f);
    float yaw=v.angle==4?180+std::fmod(time*36,360.f):std::array<float,4>{180,135,90,0}[v.angle];
    constexpr int n=256;
    Image frame{n,n,std::vector<uint8_t>(n*n*3),std::vector<float>(n*n,1e9f)};
    Draw(a,s.shot,phase,time*s.shot.mps/kScale,{yaw,8},frame,0,0,n,n);
    if(!texture && FAILED(device->CreateTexture(n,n,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&texture,nullptr)))return false;
    D3DLOCKED_RECT lock{};
    if(FAILED(texture->LockRect(0,&lock,nullptr,0)))return false;
    for(int y=0;y<n;++y){
        auto* row=reinterpret_cast<uint32_t*>(static_cast<char*>(lock.pBits)+y*lock.Pitch);
        for(int x=0;x<n;++x){
            auto* q=&frame.rgb[(y*n+x)*3];
            if(frame.z[y*n+x]>1e8f){
                int glow=std::max(0,80-std::abs(x-128)/3-std::abs(y-120)/3);
                const int dx=x-128,dy=y-218;
                if(y>198){
                    const int shade=std::max(0,62-(dx*dx+dy*dy*14)/76);
                    row[x]=0xffdeefff-shade*0x010101;
                }else{
                    bool flake=((x*191+y*79+x*y*17)%593)==0;
                    row[x]=flake?0xffb5e5ff:0xff102449+glow*0x010101;
                }
            }else row[x]=0xff000000u|(q[0]<<16)|(q[1]<<8)|q[2];
        }
    }
    texture->UnlockRect(0);s.last=now;return true;
}
}
