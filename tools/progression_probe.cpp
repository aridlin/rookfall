// Fixed-input, invulnerable combat samples. Use -I<checkout>/src to compare revisions.
#include "renderer.hpp"
#include "simulation.hpp"
#include <cstdio>

int main(){
 puts("seed,tier,floor,starter,seconds,kills,xp,mean_living,first3_s,first24_s");
 constexpr float step=1.f/60;
 for(unsigned seed:{19u,74u,707u})for(int tier:{0,4})for(int floor:{1,4,8})
 for(int weapon:{int(Hammer),int(Cards),ArcSlot}){
  start(weapon,seed,tier);
  while(court.floor<floor)advanceFloor();
  g.clock=(floor-1)*35.f;
  // Hold the floor and loadout fixed so all curves see the same XP stream.
  court.issued=court.quota();
  g.goal=1000000;
  if(floor>1){
   if(weapon==ArcSlot)ranks[ArcLance]=3;
   else g.levels[weapon]=3;
   g.levels[Chair]=2;
   court.temper=floor>=8?3:1;
  }
  int livingSamples=0;
  float first3=-1,first24=-1;
  for(int frame=0;frame<60*60;frame++){
   float t=frame*step;
   vec2 target{1.8f*std::cos(.64f*t),1.8f*std::sin(.64f*t)};
   vec2 offset=target-vec2(g.x,g.z);
   vec2 direction=offset/std::max(.05f,glm::length(offset));
   g.inv=1.f;
   tick(step,direction.x,direction.y);
   if(first3<0&&g.xp>=3)first3=(frame+1)*step;
   if(first24<0&&g.xp>=24)first24=(frame+1)*step;
   if(frame%60==0)for(const auto& unit:units)livingSamples+=unit.hp>0;
  }
  std::printf("%u,%d,%d,%d,60,%.0f,%.0f,%.2f,%.2f,%.2f\n",seed,tier,floor,weapon,g.kills,g.xp,livingSamples/60.f,first3,first24);
 }
}
