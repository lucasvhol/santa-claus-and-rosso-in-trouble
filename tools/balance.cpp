#include "shooter/enemy_brain.hpp"
#include <cstdio>
using namespace scit::shooter;
int main(){
 for(int c=1;c<=5;c++) for(int l=0;l<4;l++) for(int r=0;r<6;r++){
    auto role=enemy::Role(r);
    int hp=enemy::HealthAt(role,c,l), hit=enemy::TouchAt(enemy::Of(role).touch,l);
    for(int i=0;i<8;i++){
        auto gun=math::Gun(i);
        auto d=math::Def(gun);
        auto f=math::FeelOf(gun);
        for(int m:{2,6,12,24,35}) for(int state=0;state<4;state++){
            if(m>d.range) continue;
            enemy::HitOn target{role,state==1,state==2,state==2,state==3,state==3,float(m)};
            int dmg=enemy::Dealt(d.flies?enemy::BlastDamage(d.damage,0,d.blast):math::AtRange(d,float(m)),{gun,d.flies,false},target);
            printf("[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%g,%g,%d",c,l,r,i,m,state,hp,dmg,d.pellets,d.perShot,f.clip,d.interval,f.reload,hit);
            for(int a:{0,50,100}){
                int health=100,n=0;
                while(health>0){math::Hurt(health,a,hit);++n;}
                printf(",%d",n);
            }
            puts("],");
        }
    }
 }
}
