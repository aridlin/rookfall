// c++ -std=c++17 -O2 -Isrc -Iinclude tools/verify_defeats.cpp -lGLESv2 -o /tmp/verify-defeats
// Fixed encounter positions isolate combat from enemy AI. The weapons use their
// normal targeting, wind-up, contact and reward paths. No renderer is required.
#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include <cassert>

static constexpr int castleSource=weaponKinds;
static constexpr float step=1.f/60;
static void stageRun(int weapon,bool paired){
 coopActive=paired;networkCoop=false;
 spoolUnlocked=true;
 start(weapon==castleSource?Hammer:weapon,717);
}

static void attackStationaryTarget(int weapon){
 const vec2 right(1,0);
 if(weapon==BombSlot)assert(throwBomb(right));
 if(weapon==castleSource)assert(launchCastle(right));
 for(int i=0;i<60;++i){
  if(weapon==castleSource){
   const vec2 before(g.x,g.z);
   stepCastle(step,right.x,right.y);checkCharge(before);
  }else if(weapon==BombSlot)stepBomb(step);
  else if(weapon==ArcSlot)stepArc(step);
  else stepFighterWeapons(step,.8f,right.x,right.y);
 }
}

static void ordinaryCapture(int weapon,int seat){
 stageRun(weapon,true);
 auto& bishop=units[0];
 {
  GuestFighter attacker(seat==1);
  bishop={};bishop.kind=1;bishop.phase=-1;bishop.wind=.8f;
  bishop.x=g.x+.8f;bishop.z=g.z;bishop.hp=bishop.maxHp=1;
  attackStationaryTarget(weapon);
  assert(bishop.hp<=0&&bishop.dead>0&&bishop.wind==0&&bishop.burst==0);
  // A later contact with this occupied corpse slot must not repeat its rewards.
  damage(bishop,1,1,0,1,0);
 }
 assert(court.captures==1&&marks==1);
 assert(g.kills==(seat==0?1:0)&&guestRook.kills==(seat==1?1:0));
 assert(drops.size()==1&&drops.front().type==Loot::Shard&&drops.front().value==2);
}

static void monarchCapture(int weapon,int floor){
 stageRun(weapon,false);
 court.floor=floor;dungeon.generateDistrict(court.seed,floor);
 summonKing();
 auto& king=units[kingSlot];
 // These fixtures jump past the entrance since they advance weapons directly.
 king.x=g.x+.8f;king.z=g.z;king.hp=1;king.y=0;king.wait=0;
 court.warning=0;
 attackStationaryTarget(weapon);
 assert(court.defeated&&court.warning==0&&court.strike==0&&court.target.empty());
 assert(king.dead>0&&g.kills==1&&court.captures==0);
 assert(drops.size()==1&&drops[0].type==Loot::Crown);
 const vec2 crown(drops[0].x,drops[0].z);
 assert(crown==vec2(king.x,king.z));

 const auto saved=captureRun();
 start(Hammer,91);
 assert(unpack(saved,true));
 assert(court.defeated&&g.kills==1&&units[kingSlot].dead>0&&drops.size()==1);
 assert(drops[0].type==Loot::Crown&&crown==vec2(drops[0].x,drops[0].z));
 g.x=crown.x;g.z=crown.y;
 gather(crownSettleTime-.02f);
 assert(g.mode==1&&drops.size()==1);
 gather(.03f);
 assert(g.mode==(floor==runFinalFloor?7:5)&&drops.empty()&&marks==8&&g.kills==1);
}

int main(){
 for(int weapon=Hammer;weapon<=castleSource;++weapon)
  for(int seat:{0,1})ordinaryCapture(weapon,seat);
 // Floor 3's Arbiter resolves a chess puzzle. These four monarchs take weapon damage.
 for(int weapon=Hammer;weapon<weaponKinds;++weapon)
  for(int floor:{1,2,4,8})monarchCapture(weapon,floor);
 stageRun(Hammer,false);summonKing();
 auto& king=units[kingSlot];king.x=g.x+.8f;king.z=g.z;king.wind=.8f;king.wait=0;
 const float before=king.hp;
 attackStationaryTarget(castleSource);
 assert(king.hp==before&&castleChecks==0&&!court.defeated);
 puts("16 two-seat captures and 28 monarch defeats passed, including crown checkpoint and pickup timing.");
}
