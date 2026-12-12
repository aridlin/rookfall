// Fixed-position load probe. Invulnerability keeps weak builds alive long
// enough to measure the saturated board. Not a player survival estimate.
#include "renderer.hpp"
#include "simulation.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>

int main(){
 for(int floor:{1,5,10})for(int greed:{0,3}){
  start(Cards,117);
  while(court.floor<floor)advanceFloor();
  g.x=g.z=0;g.goal=1e7f;g.levels[Cards]=3;
  ranks[ArcLance]=2;ranks[LoadedDice]=4;
  greedTier=greed;
  court.summoned=court.defeated=true;
  leaveDrop(Loot::Crown,0,-2);drops.back().age=3;
  assert(startOvertime());
  std::array<double,7200> times{};
  int peak=0,early=0,late=0;
  for(int n=0;n<7200;++n){
   g.inv=2;
   auto start=std::chrono::steady_clock::now();
   tick(1.f/60,0,0);
   times[n]=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
   assert(g.mode==1&&drops.size()<=128);
   int alive=std::count_if(units,units+kingSlot,[](const Unit& u){return u.hp>0;});
   peak=std::max(peak,alive);
   if(n<900)early+=alive;
   if(n>=6300)late+=alive;
   for(auto& d:enemyDoors)assert(d.queued<=6);
  }
  std::sort(times.begin(),times.end());
  printf("F%d greed %d mean alive first/last 15s %.1f/%.1f peak %d kills %d p95 %.1f us\n",
   floor,greed,early/900.,late/900.,peak,court.captures,times[6840]);
 }
}
