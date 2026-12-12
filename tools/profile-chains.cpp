// Fixed-seed, deliberately dense open room. Timings cover one bomb step
// (including capture bookkeeping), not projectile flight or presentation.
#include "renderer.hpp"
#include "simulation.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
int main(){
 start(Cards,117);
 for(int x=1;x<Dungeon::side-1;++x)for(int z=1;z<Dungeon::side-1;++z)
  dungeon.floor[Dungeon::index(x,z)]=1;
 dungeon.rebuildClearance();
 for(int floor:{4,9})for(int count:{15,kingSlot})for(int mask:{0,1,7}){
  constexpr int samples=500;
  std::array<double,samples> times{};
  int kills=0,maxCards=0;
  for(int n=0;n<samples;n++){
   rng=117+n;court={};court.floor=floor;spawnCount=0;g.kills=0;
   ranks[Bomb]=ranks[ArcLance]=1;
   ranks[MutualDestruction]=mask&1;ranks[LiveWire]=(mask>>1)&1;ranks[LastDeal]=(mask>>2)&1;
   resetBursts();drops.clear();battleDamage={};
   for(auto& card:shots)card={};
   for(auto& u:units)u={};
   for(int i=0;i<count;i++){
    auto& u=units[i];u=makeReinforcement({1,0});
    const float a=i*2.4f, radius=std::sqrt(float(i))*(count==15?1.38f:.86f);
    u.x=std::cos(a)*radius;u.z=std::sin(a)*radius;
   }
   bomb={{0,0},{0,0},bombFuse-.001f,10};
   auto t=std::chrono::steady_clock::now();
   stepBomb(.016f);
   times[n]=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count();
   kills+=int(g.kills);
   maxCards=std::max(maxCards,int(std::count_if(shots,shots+P,[](const Shot& s){return s.life>0;})));
   assert(g.kills<=count&&chainBudget[0]>=0&&chainTraceIndex<=16&&maxCards<=16);
  }
  std::sort(times.begin(),times.end());
  printf("F%d %2d enemies mask %d captures %.2f cards <=%d p95 %.1f us\n",floor,count,mask,kills/double(samples),maxCards,times[samples*95/100]);
 }
}
