#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
int main(){
 sandboxRun=true;
 int minPress=100,minBelt=100,missing=0;
 for(unsigned seed=1;seed<=128;seed++){
  start(Hammer,seed);court.floor=4;advanceFloor(Route::Foundry);resetEnemyDoors();
  Mesh m;bakeFloorReliefs(m,FloorTheme::Boilerworks);
  minPress=std::min(minPress,int(forgeBays.size()));minBelt=std::min(minBelt,int(castingRuns.size()));
  const auto original=forgeBays.size();
  assert(original);
  const auto wall=forgeBays.front().wall;
  hitScenery(wall.center+wall.inward*.42f,.6f,false);
  m.clear();bakeFloorReliefs(m,FloorTheme::Boilerworks);
  assert(forgeBays.size()+1==original);
  for(auto& press:forgeBays)assert(press.wall.center!=wall.center);
  int entrance=0;
  for(auto c:castingRuns)if(glm::length(c.center)<5.f)entrance++;
  if(!entrance)missing++;
  assert(entrance==2);
  assert(dungeon.fits(1.27f,-.51f,.72f)&&dungeon.fits(-1.27f,.49f,.52f));
  for(auto& c:castingRuns)for(auto p:hotPlates())
   assert(fabsf(c.center.x-p.center.x)>=3.4f||fabsf(c.center.z-p.center.y)>=1.28f);
 }
 fprintf(stderr,"128 Foundries: minimum %d presses, %d conveyors, %d blank lift bays\n",minPress,minBelt,missing);
}
