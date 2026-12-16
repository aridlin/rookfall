#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include <cassert>
#include <cstdio>

int main(){
 for(int seed=1;seed<=64;++seed){
  start(Hammer,seed);
  auto original=dungeon.floor;
  const auto fixtures=wallFixtures();
  auto bay=fixtures.front();
  assert(bay.score!=-1000);
  vec2 spot=bay.center+bay.inward*.8f;
  hitScenery(bay.center-bay.inward*.5f,1.f,false);
  assert(!battleDamage.broken);
  ranks[Bomb]=1;
  bomb={spot,spot,bombFuse-.01f,4};
  stepBomb(.02f);
  assert(battleDamage.broken&1u);
  assert(battleDamage.next==1&&glm::distance(blastCenter(battleDamage.marks[0]),spot)<.03f);
  unsigned version=damageRevision;
  hitScenery(spot,.9f,true);
  assert(version==damageRevision&&dungeon.floor==original);
  auto state=captureRun();
  auto damage=battleDamage;
  start(Hammer,seed+7);
  assert(!battleDamage.broken&&!battleDamage.next);
  assert(unpack(state,true)&&battleDamage.broken==damage.broken&&battleDamage.marks==damage.marks);
  assert(wallFixtures()[0].center==bay.center);
  RunSave header;
  std::memcpy(&header,state.data(),sizeof header);
  damage.next=damage.marks.size();
  std::memcpy(state.data()+state.size()-sizeof(NightShift)-sizeof(Mastery)-sizeof(Consequences)-sizeof(FieldState)-sizeof damage,&damage,sizeof damage);
  header.checksum=digest(state);std::memcpy(state.data(),&header,sizeof header);
  assert(!unpack(state,true)&&battleDamage.next==1);
  advanceFloor();
  assert(!battleDamage.broken&&!battleDamage.next);
 }
 puts("64 floors passed blast, occlusion, repeat, restore, corrupt state and floor transition checks.");
}
