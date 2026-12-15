#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include <cassert>
#include "legacy-rank-fixture.hpp"
#include <cstdio>

int main(){
 static_assert(levelGoal(20)==49&&levelGoal(30)==64&&levelGoal(50)==94);
 for(int i=1;i<levelLimit;i++)assert(levelGoal(i+1)>levelGoal(i));
 for(auto choice:{Route::Foundry,Route::Treasury,Route::Archive,Route::Subbasement})for(unsigned seed=1;seed<=128;++seed){
  start(Hammer,seed);court.floor=4;advanceFloor(choice);
  assert(route==choice&&court.floor==5);
  auto layout=dungeon.floor;
  auto checkpoint=captureRun();
  start(Hammer,seed+7);
  assert(route==Route::Regular&&unpack(checkpoint,true));
  assert(dungeon.floor==layout&&route==choice);
  if(choice==Route::Foundry){
   assert(!hotPlates().empty());
   for(auto p:hotPlates())assert(dungeon.fits(p.center.x,p.center.y,plateHalf));
   auto p=hotPlates().front();g.x=p.center.x;g.z=p.center.y;
   g.clock=8-p.offset;g.inv=0;court.arrival=0;
   units[0]={};units[0].x=g.x;units[0].z=g.z;units[0].hp=2;
   balance::recording=true;balance::floor={};
   stepHotPlates(g.clock-.01f);
   assert(balance::floor.received[5]==1);
   balance::recording=false;
   assert(g.hp==5&&units[0].hp<=0&&lastContact.source==hotPlateSource&&drops.front().value==2);
   g.inv=0;ranks[Plating]=1;g.clock+=4;
   stepHotPlates(g.clock-.01f);assert(g.hp==5&&lastContact.guarded);
  }else if(choice==Route::Archive||choice==Route::Subbasement){
   const bool archive=choice==Route::Archive;
   court.arrival=0;
   for(unsigned i=0;i<landmarks.size();++i){
    assert(landmarks[i].kind==(archive?ArchiveReader:CircuitBreaker));
    auto p=landmarks[i].center;
    if(!archive){
     vec2 rail=railCenter(i);
     for(float x:{-railHalfWidth,railHalfWidth})assert(dungeon.fits(rail.x+x,rail.y,railHalfDepth));
     g.clock=railPeriod*2-railOffset(i)+.01f;
     g.x=rail.x;g.z=rail.y;g.inv=0;
     float hp=g.hp;
     stepRails(g.clock-.02f);
     assert(g.hp==hp-1&&lastContact.source==circuitSource);
    }
    g.x=p.x;g.z=p.y;dungeon.updateFlow(g.x,g.z);
    assert(useLandmark()==int(i)&&useLandmark()==-1);
    auto resumed=captureRun();
    assert(unpack(resumed,true)&&landmarkUsed(i)&&useLandmark()==-1);
    if(archive){
     assert(court.issued==int(i+1));
     gather(.21f);assert(court.seals==int(i+1));
     assert(court.summoned==(i+1==landmarks.size()));
    }
    else{
     auto rail=railCenter(i);g.x=rail.x;g.z=rail.y;g.inv=0;
     float hp=g.hp;stepRails(g.clock-.02f);assert(g.hp==hp);
    }
   }
  }else{
   int before=marks;units[0]={};units[0].hp=1;
   damage(units[0],1,0,0,0,0);assert(marks==before+2);
  }
  if(choice==Route::Subbasement){
   assert(reserveOpen()&&reserveStep==0);
   int before=marks;
   for(unsigned step=0;step<3;step++){
    auto p=reserveContact(step);
    assert(dungeon.fits(p.x,p.y,.63f));
    g.x=p.x;g.z=p.y;g.freeze=0;
    stepReserve(.01f);stepReserve(.01f);
    assert(reserveStep==step+1);
    auto resumed=captureRun();start(Hammer,97);
    assert(unpack(resumed,true)&&reserveStep==step+1&&reserveOpen());
   }
   stepReserve(.01f);assert(marks==before+40);
  }
  advanceFloor();assert(route==Route::Regular&&!reserveOpen()&&!reserveStep);
 }
 start(Hammer,17);court.floor=4;debt.marks=4;debt.due=5;
 advanceFloor(Route::Treasury);assert(debt.active);
 auto pending=captureRun();start(Hammer,52);assert(unpack(pending,true)&&debt.active);
 advanceFloor();assert(route==Route::Treasury&&court.floor==5&&!debt.active);
 start(Hammer,1);g.level=30;g.goal=76;
 auto old=captureV27();old.resize(old.size()-sizeof(BattleDamage)-2);RunSave s;std::memcpy(&s,old.data(),sizeof s);
 s.version=23;s.bytes=old.size();s.checksum=digest(old);std::memcpy(old.data(),&s,sizeof s);
 assert(unpack(old,true)&&route==Route::Regular&&g.goal==64);
 start(Hammer,1);g.levels[Hammer]=3;ranks[QuickCastle]=1;ranks[Bomb]=1;mastery.preset(Hammer);
 bomb={{0,0},{1,0},.47f,1};stepBomb(.02f);assert(echoAt>0&&echoX==1);
 start(Chair,2);g.levels[Chair]=3;ranks[Boots]=1;g.levels[Cards]=1;mastery.preset(Chair);g.dirX=1;g.dirZ=0;
 for(int i=0;i<2;++i){units[i].x=1;units[i].z=i*.3f;units[i].hp=8;}
 assert(strikeMelee(1));assert(std::count_if(shots,shots+P,[](const Shot& s){return s.life>0;})==4);
 start(ArcSlot,3);ranks[ArcLance]=3;ranks[FieldCoil]=1;ranks[SteelSpool]=1;mastery.preset(ArcSlot);
 spool.x=1;units[0].x=1;units[1].x=1;units[1].z=1;units[0].hp=units[1].hp=8;
 stepSpool(.39f,.42f);assert(units[1].hp==7);
 // A resumed trial must preserve the ticking clock, captures and paid HP.
 for(int depth:{2,5})for(unsigned seed=1;seed<=32;++seed){
  start(Hammer,seed);court.floor=depth-1;
  advanceFloor(depth==5?Route::Foundry:Route::Regular);
  g.x=trialCenter.x;g.z=trialCenter.y;dungeon.updateFlow(g.x,g.z);
  g.hp=1;assert(!beginTrial());
  g.hp=4;assert(beginTrial()&&g.hp==3&&!beginTrial());
  court.captures+=3;stepTrial(1);
  auto state=captureRun();start(Hammer,91);
  assert(unpack(state,true)&&trial.phase==TrialPhase::Running);
  assert(trial.time==trialDuration()-1&&g.hp==3&&court.captures-trial.captures==3);
  stepTrial(trial.time);assert(trial.phase==TrialPhase::Expired&&!beginTrial()&&g.xp==0);
  assert(unpack(state,true));
  court.captures=trial.captures+trialTarget();stepTrial(.01f);stepTrial(.01f);
  assert(trial.phase==TrialPhase::Won&&!beginTrial()&&g.xp==g.goal);
 }
 coopActive=true;start(Chair,173);court.floor=4;advanceFloor(Route::Subbasement);
 usedLandmarks=landmarkMask;
 for(unsigned step=0;step<3;++step){
  auto p=reserveContact(step);guestRook.x=p.x;guestRook.z=p.y;
  guestRook.hp=0;stepReserve(.01f);assert(reserveStep==step);
  guestRook.hp=5;stepReserve(.01f);assert(reserveStep==step+1);
 }
 start(Chair,173);advanceFloor();
 guestRook.x=trialCenter.x;guestRook.z=trialCenter.y;
 {GuestFighter fighter;assert(beginTrial());}
 court.captures+=trialTarget();stepTrial(.01f);
 assert(g.xp==0&&guestRook.xp==guestRook.goal&&guestRook.hp==5);
 puts("64 trial restores, timeout, win and co-op reward ownership passed");
 puts("512 route restores, plate damage, guard, rewards, XP migration and three combinations passed");
}
