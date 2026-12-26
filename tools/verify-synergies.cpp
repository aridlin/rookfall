#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include <cassert>

static constexpr float frame=1.f/60;
static void arena(int weapon,bool coop=false){
 coopActive=coop;networkCoop=false;
 spoolUnlocked=true;
 start(weapon,707);
 for(auto& u:units)u={};
 for(int x=1;x<Dungeon::side-1;++x)for(int z=1;z<Dungeon::side-1;++z)
  dungeon.floor[Dungeon::index(x,z)]=1;
 dungeon.rebuildClearance();
}
static Unit& piece(int slot,float x,float z=0){
 auto& u=units[slot];u={};u.x=x;u.z=z;u.hp=u.maxHp=20;
 return u;
}
static void wall(int east){
 const int mid=Dungeon::side/2;
 for(int z=mid-3;z<=mid+3;++z)dungeon.floor[Dungeon::index(mid+east,z)]=0;
 dungeon.rebuildClearance();
}
static void previews(){
 for(const auto& pair:weaponPairs){
  for(int first:{pair.a,pair.b}){
   arena(Hammer);g.levels[Hammer]=0;
   int second=first==pair.a?pair.b:pair.a;
   assert(!pairPreview(first)&&!pairActive(pair));
   applyLevelReward(first);
   assert(pairPreview(second)==&pair&&!pairActive(pair));
   applyLevelReward(second);
   assert(!pairPreview(first)&&!pairPreview(second)&&pairActive(pair));
  }
 }
 assert(!pairPreview(-1)&&!pairPreview(UpgradeCount)&&!pairPreview(Recovery));
 arena(Chair);
 applyLevelReward(Counterweight);applyLevelReward(Bomb);applyLevelReward(ArcLance);
 assert(pairPreview(GrandArsenal)==&weaponPairs[WallPin]);
 applyLevelReward(GrandArsenal);assert(pairActive(weaponPairs[WallPin]));
 arena(BombSlot);whiteDeal=WhiteDeal::OpenSeason;
 assert(!pairPreview(Plating));applyLevelReward(Plating);
 assert(!pairActive(weaponPairs[BlastGuard]));
 arena(Hammer);applyRoyalRelic(QuietBell);
 assert(pairPreview(Bomb)==&weaponPairs[BlastGuard]);
}
static void reel(){
 arena(SpoolSlot);applyLevelReward(Hammer);
 auto& near=piece(0,1);auto& far=piece(1,3.4f);
 cool[Hammer]=1;cool[SpoolSlot]=.8f;
 attack(SpoolSlot,1,0);stepSpool(0,spoolTurn);
 assert(near.hp==19&&far.hp==19&&cool[Hammer]==1);
 stepSpool(spoolReturn,.46f);
 assert(far.hp==18&&near.hp==19&&cool[Hammer]==0&&cool[SpoolSlot]==.8f);
 // A second hit on the same return cannot buy another hammer swing.
 cool[Hammer]=1;
 stepSpool(.46f,spoolCatch);assert(near.hp==18&&cool[Hammer]==1);
 arena(SpoolSlot);piece(0,1);cool[Hammer]=1;
 attack(SpoolSlot,1,0);stepSpool(0,spoolTurn);stepSpool(spoolReturn,spoolCatch);
 assert(cool[Hammer]==1);
 // Under ordinary rank-one timings, the return advances an actual attack.
 // The same swing still has to wait on its usual cooldown if the throw misses.
 for(bool connect:{false,true}){
  arena(Hammer);applyLevelReward(SteelSpool);
  auto& pawn=piece(0,1);
  for(int tick=0;tick<87;++tick){
   if(g.weapon==SpoolSlot&&g.phase>=spoolTurn)pawn.z=connect?0:1;
   attackNearest(frame);
  }
  assert(g.serial==(connect?3:2));
 }
}
static void shove(){
 arena(Chair);wall(2);attack(Chair,1,0);
 const float edge=1.5f*Dungeon::tile;
 auto& victim=piece(0,edge-.64f);
 assert(strikeMelee(1)&&victim.vx>0&&victim.stun<1);
 applyLevelReward(RivetGun);
 mastery.preset(Chair);mastery.form[Chair]=2;
 piece(0,edge-.64f);auto& open=piece(1,.5f,-1);
 auto& braced=piece(2,edge-.66f,.4f);
 braced.kind=2;braced.phase=-2;braced.wind=.5f;
 assert(strikeMelee(1));
 assert(victim.x>edge-.64f&&dungeon.fits(victim.x,victim.z,.28f));
 assert(victim.stun>=1&&victim.vx==0&&victim.vy>0);
 assert(open.stun<1&&open.vx>0&&braced.wind>0&&braced.stun==0);
 assert(!(pendingFeats&featBit(Pinboard)));
 victim.stun=.1f;
 assert(strikeMelee(1)&&victim.stun<1); // No chain pins on stunned units.

 arena(Chair);applyLevelReward(RivetGun);
 const int mid=Dungeon::side/2;
 for(int x=mid-1;x<=mid+2;++x)dungeon.floor[Dungeon::index(x,mid+2)]=0;
 dungeon.rebuildClearance();
 night.event=Disturbance::Lockdown;night.age=3.1f;
 dungeon.roomAt[Dungeon::index(mid,mid+1)]=1;
 dungeon.roomAt[Dungeon::index(mid+1,mid+1)]=-1;
 auto& door=piece(0,.60f,1.35f);
 attack(Chair,0,1);assert(strikeMelee(1));
 assert(door.stun>=1&&Dungeon::cell(door.x,door.z).x==mid);
}
static int guides(){
 return std::count_if(shots,shots+P,[](const Shot& shot){return bool(shot.touched&arcGuide);});
}
static void bank(){
 arena(Cards);wall(1);piece(0,0,2);arcTarget=0;
 attack(Cards,0,1);assert(!guides()); // No lance when fired.
 applyLevelReward(ArcLance);assert(!guides());
 arena(Cards);wall(1);piece(0,0,2);arcTarget=0;
 applyLevelReward(ArcLance);applyLevelReward(SplitDeck);
 attack(Cards,0,1);assert(guides()==1);
 auto& wing=shots[2];
 assert((wing.touched&arcGuide)&&!(wing.touched&forkReady)&&wing.vx>4);
 creditCardHit(wing,1);
 auto saved=captureRun();wing={};
 assert(unpack(saved,true)&&guides()==1&&arcLocked());
 wall(1); // Loading regenerates the district, so put the fixture wall back.
 for(int i=0;i<12;++i)stepCards(frame);
 assert(!guides()&&chainTraceIndex==1&&wing.vx<0&&wing.vz>5);
 assert((wing.touched&cardCredits)&&!(wing.touched&banked));
 assert(std::abs(std::hypot(wing.vx,wing.vz)-6.6f)<.001f);
 for(int i=0;i<20;++i)stepCards(frame);
 assert(wing.life==0&&(wing.touched&1)&&units[0].hp<=18&&chainTraceIndex==1);
 // A missing lock spends the guide at the first wall, never on a later bounce.
 arena(Cards);wall(1);piece(0,0,2);arcTarget=0;applyLevelReward(ArcLance);
 attack(Cards,0,1);arcTarget=-1;
 for(int i=0;i<12;++i)stepCards(frame);
 assert(!guides()&&!chainTraceIndex&&shots[2].vx<-4);
 // The beam can see around a corner where the bounced card cannot.
 arena(Cards);applyLevelReward(ArcLance);piece(0,0,2);arcTarget=0;
 const int mid=Dungeon::side/2;
 dungeon.floor[Dungeon::index(mid+1,mid+1)]=0;dungeon.rebuildClearance();
 auto& side=shots[0];side.x=2;side.vx=-6.6f;
 assert(arcLocked());guideBank(side);assert(side.vz==0&&!chainTraceIndex);
}
static void blast(){
 arena(BombSlot,true);
 applyLevelReward(Plating);applyLevelReward(Overclock);guardTimer=6;
 {
  GuestFighter guest;
  assert(!pairActive(weaponPairs[BlastGuard]));
  applyRoyalRelic(QuietBell);guardTimer=7;
  assert(pairActive(weaponPairs[BlastGuard]));
  piece(0,1).wind=piece(1,1.3f).wind=.45f;
  bomb={{0,0},{0,0},bombFuse-.01f,2};stepBomb(frame);
  assert(guardTimer==5&&units[0].wind==0&&units[1].wind==0);
 }
 assert(guardTimer==6&&guestBuild.guard==5);
 piece(0,1).wind=piece(1,1.3f).wind=.45f;
 bomb={{0,0},{0,0},bombFuse-.01f,2};stepBomb(frame);
 assert(guardTimer==4&&guestBuild.guard==5);
 units[0].wind=.4f;
 bomb.age=bombFuse+bombRepeatDelay-.01f;stepBomb(frame);
 assert(units[0].wind==0&&guardTimer==4); // Overclock repeat.
 piece(0,1);piece(1,1.3f);
 bomb.age=bombFuse-.01f;stepBomb(frame);assert(guardTimer==4);
 units[1].wind=.4f;guardTimer=.25f;
 bomb.age=bombFuse-.01f;stepBomb(frame);assert(guardTimer==0);
}
int main(){
 previews();reel();shove();bank();blast();
 std::puts("Four pair previews, one-shot triggers, bank checkpoint, wall control and co-op isolation passed.");
}
