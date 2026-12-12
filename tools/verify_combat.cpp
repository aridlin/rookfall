#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
static constexpr bool accessibilityMode=false;
#include "variation_art.hpp"
#include "capture_art.hpp"
#include <cassert>

static constexpr float frame=1.f/60;
static void arena(int weapon){
 coopActive=networkCoop=false;
 spoolUnlocked=true;
 start(weapon,707);
 // Leave a margin of closed cells. The campaign's collision and clearance
 // routines still decide every hit; this fixture controls the wall positions.
 for(int x=1;x<Dungeon::side-1;++x)for(int z=1;z<Dungeon::side-1;++z)
  dungeon.floor[Dungeon::index(x,z)]=1;
 dungeon.rebuildClearance();
}
static Unit& piece(int slot,float x,float z,int hp=20){
 auto& unit=units[slot];unit={};unit.x=x;unit.z=z;unit.hp=unit.maxHp=hp;
 return unit;
}
static void wall(int east){
 const int mid=Dungeon::side/2;
 for(int z=mid-3;z<=mid+3;++z)dungeon.floor[Dungeon::index(mid+east,z)]=0;
 dungeon.rebuildClearance();
}
static int aliveShots(){
 return std::count_if(shots,shots+P,[](const Shot& shot){return shot.life>0;});
}

static void drive(){
 arena(Hammer);ranks[PileDriver]=1;
 auto& body=piece(0,1,0,1);
 auto& target=piece(1,2.1f,0);auto& rear=piece(2,2.6f,0);
 attack(Hammer,1,0);assert(strikeMelee(1));
 assert(body.hp<=0&&target.hp==20&&driven.slot==0);
 auto saved=captureRun();driven={};
 assert(unpack(saved,true)&&driven.slot==0&&driven.life>.4f);
 for(int i=0;i<30&&driven.slot>=0;++i){
  move(body.x,body.z,body.vx*frame,0,.28f);
  stepDrivenPiece(frame);
 }
 assert(driven.slot<0&&target.hp==17&&rear.hp==20);
 for(int i=0;i<30;++i)stepDrivenPiece(frame);
 assert(target.hp==17&&rear.hp==20);

 arena(Hammer);coopActive=true;resetPartner();
 {GuestFighter fighter;
  ranks[PileDriver]=1;g.x=g.z=0;piece(0,1,0);
  attack(Hammer,1,0);assert(strikeMelee(1)&&driven.slot==0);
 }
 assert(driven.slot==-1&&guestBuild.driven.slot==0&&!ranks[PileDriver]);
 for(int slot=SpoolSlot;slot<weaponKinds;++slot){
  start(slot,707);
  assert(guestRook.weapon==slot&&guestBuild.ranks[weaponUpgradeIds[slot]]==1);
 }
 coopActive=false;
}
static void foldAndSweep(){
 arena(Chair);ranks[Counterweight]=1;
 auto& left=piece(0,1,-1);auto& right=piece(1,1,1);
 auto& behind=piece(2,-1,0);
 attack(Chair,1,0);assert(strikeMelee(1));
 assert(left.vz>0&&right.vz<0&&behind.hp==20);
 ranks[Counterweight]=0;ranks[WideSweep]=1;
 assert(strikeMelee(1)&&behind.hp<20);
}
static void bank(){
 for(int rank:{1,2}){
  arena(Cards);ranks[SplitDeck]=rank;wall(1);
  attack(Cards,1,0);assert(aliveShots()==3);
  assert(std::count_if(shots,shots+P,[](const Shot& s){return bool(s.touched&forkReady);})==1);
  for(int i=0;i<15;++i)stepCards(frame);
  assert(aliveShots()==3+2*rank);
  assert(std::none_of(shots,shots+P,[](const Shot& s){return bool(s.touched&forkReady);}));
  for(int i=0;i<150;++i)stepCards(frame);
  assert(aliveShots()==0);
 }
 // A full pool must neither replace live cards nor recursively multiply.
 arena(Cards);wall(1);ranks[SplitDeck]=2;
 for(int shot=0;shot<P;++shot)attack(Cards,1,0);
 assert(aliveShots()==P);
 for(int i=0;i<160;++i)stepCards(frame);
 assert(aliveShots()==0);
}
static void tetherAndStaple(){
 arena(SpoolSlot);ranks[ShortReel]=1;
 attack(SpoolSlot,1,0);
 auto& side=piece(0,spool.endX,.90f);
 for(int i=0;i<22;++i)stepSpool(i*frame,(i+1)*frame);
 assert(side.stun>.50f&&side.vz<0);
 arena(SpoolSlot);ranks[LongString]=1;ranks[RatchetReturn]=1;
 attack(SpoolSlot,1,0);auto& hook=piece(0,1.3f,.81f);
 for(int i=0;i<41;++i)stepSpool(i*frame,(i+1)*frame);
 assert(hook.hp==18&&hook.vx<0&&hook.vz<0);
 arena(RivetSlot);ranks[PneumaticBolt]=1;wall(2);
 const float edge=1.5f*Dungeon::tile;
 auto& pin=piece(0,edge-.64f,0);
 fireRivet();assert(pin.stun>1.3f&&pin.vx==0&&dungeon.fits(pin.x,pin.z,.28f));
 assert(pin.x>edge-.64f&&pin.x<edge);
}
static void chargeAndFuses(){
 arena(ArcSlot);ranks[ArcFocus]=1;
 auto& bishop=piece(0,1.4f,0);bishop.kind=1;bishop.wind=.8f;
 for(int i=0;i<59;++i)stepArc(frame);
 assert(bishop.wind>.7f);
 for(int i=0;i<3;++i)stepArc(frame);
 assert(bishop.wind==0&&bishop.hp==14);

 arena(BombSlot);ranks[BellowsBomb]=1;auto& wing=piece(0,1.8f,0);
 assert(throwBomb({1,0}));bomb.target={0,0};
 for(int i=0;i<12;++i)stepBomb(frame);
 assert(wing.hp==20&&wing.vx<0);
 for(int i=0;i<20;++i)stepBomb(frame);
 assert(wing.hp<20&&wing.vx>0);

 arena(BombSlot);ranks[PercussionFuse]=1;
 auto& ram=piece(0,1.8f,0);ram.kind=2;ram.phase=-2;ram.wind=.6f;
 assert(throwBomb({1,0}));
 for(int i=0;i<12;++i)stepBomb(frame);
 assert(ram.hp<20&&ram.wind==0&&bomb.cooldown<bombPeriod()*.5f&&bomb.age>=bombFuse);
}
static void royals(){
 // A stationary rook can share a tile with the monarch on arrival or after
 // recoil. Tiny offsets must not turn a valid hammer arc into a zero vector.
 arena(Hammer);
 auto& overlapped=piece(kingSlot,.000001f,0,20);overlapped.kind=4;
 g.heading=Pi;attack(Hammer,.00001f,0);
 assert(std::hypot(g.dirX,g.dirZ)>.99f&&strikeMelee(.000001f)&&overlapped.hp<20);
 arena(Hammer);ranks[CrownBreaker]=1;
 auto& king=piece(kingSlot,1.f,0,20);king.hp=11;king.kind=4;court.kingHealth=20;
 court.target.push_back(Dungeon::cell(0,0));court.warning=.7f;
 damage(king,1,1,0,0,0);
 assert(king.hp==10&&court.target.empty()&&court.warning==0&&court.timer>1.5f);
 court.warning=.6f;damage(king,1,1,0,0,0);assert(court.warning>.5f);
 arena(Hammer);carriedRelics|=1u<<QuietBell;
 auto& close=piece(0,2,0);auto& distant=piece(1,3.8f,0);
 close.wind=distant.wind=.7f;
 hurtRook(0,1,2);
 assert(close.wind==0&&distant.wind>.6f&&guardTimer>0&&g.hp==6);

 arena(Hammer);g.levels[Cards]=g.levels[Chair]=1;
 assert(compatibleUpgrade(GrandArsenal)&&!canEquipUpgrade(Bomb));
 banishedUpgrades.set(Bomb);
 assert(arsenalCommission()==ArcLance);
 applyLevelReward(GrandArsenal);
 assert(weaponCapacity()==4&&equippedWeaponCount()==4&&ranks[ArcLance]==1&&!canEquipUpgrade(RivetGun));
 assert(!compatibleUpgrade(GrandArsenal));
 arena(Cards);ranks[Overclock]=1;
 stepFighterWeapons(frame,2,1,0);assert(g.serial==1);
 for(int i=0;i<23;++i)stepFighterWeapons(frame,2,1,0);
 assert(g.serial==2&&aliveShots()==6);
 for(int i=0;i<25;++i)stepFighterWeapons(frame,2,1,0);
 assert(g.serial==2);

 arena(BombSlot);ranks[Overclock]=1;
 auto& victim=piece(0,1.3f,0,40);
 assert(throwBomb({1,0}));
 for(int i=0;i<32;++i)stepBomb(frame);
 const float afterFirst=victim.hp;
 assert(afterFirst<40);
 for(int i=0;i<30;++i)stepBomb(frame);
 assert(victim.hp==afterFirst-(1+ranks[Bomb]));
 for(int i=0;i<150;++i)stepBomb(frame);
 assert(victim.hp==afterFirst-(1+ranks[Bomb]));

 arena(Hammer);ranks[Counterplay]=ranks[Bomb]=ranks[Plating]=1;
 bomb.cooldown=8.f;guardTimer=6.f;cool[Hammer]=1.4f;
 auto& windup=piece(0,.70f,0);windup.wind=.5f;
 assert(launchCastle({1,0}));
 vec2 before(g.x,g.z);stepCastle(frame,0,0);checkCharge(before);
 assert(castleChecks==1&&cool[Hammer]<=0&&guardTimer==0&&bomb.cooldown==0);
}
static void captureReadability(){
 arena(ArcSlot);
 // Each of the four ordinary types has a three-part cue. A nonlethal hit
 // leaves the full actor available; even a continuous lethal pulse clears
 // the old bishop line and never awards another capture on a later pulse.
 spriteBounds.fill({16,12,96,98});
 const vec3 eye(0,3.8f,4);
 for(int kind=0;kind<4;++kind){
  auto& unit=piece(kind,1,0,4);unit.kind=kind;unit.wind=.54f;
  damage(unit,1,0,1,0,0,false,true,ArcSlot);
  Mesh fragments;captureFragments(fragments,unit,kind,{},eye,false);
  assert(fragments.empty()&&unit.hp==3&&unit.wind>0);
  const float kills=g.kills;
  damage(unit,3,0,1,0,0,true,true,ArcSlot);
  assert(g.kills==kills+1&&unit.wind==0&&unit.burst==0&&unit.dead==unitDeathHold);
  assert(worldBursts[(nextWorldBurst-1)%worldBursts.size()].kind==BurstKind::Shatter);
  damage(unit,4,0,1,0,0);
  assert(g.kills==kills+1);
  captureFragments(fragments,unit,kind,{},eye,false);
  assert(fragments.size()==18);
  for(auto& vertex:fragments)assert(vertex.variant==static_cast<uint8_t>(PieceSize::Flat));
  Mesh reduced,next;
  captureFragments(reduced,unit,kind,{},eye,true);
  unit.dead-=.09f;
  captureFragments(next,unit,kind,{},eye,true);
  assert(next.size()==18&&next.size()==reduced.size());
  for(size_t j=0;j<next.size();++j)assert(next[j].p==reduced[j].p);
  unit.dead=unitDeathHold-.35f;
  fragments.clear();captureFragments(fragments,unit,kind,{},eye,false);
  captureFragments(fragments,unit,kind,{},eye,true);
  assert(fragments.empty()&&unit.dead>0);
 }
}
static void variantTelegraphs(){
 const float before=6;
 for(int kind:{SweeperKind,MortarKind,BellKind}){
  arena(Hammer);
  auto& enemy=piece(0,0,0);enemy.kind=kind;
  const vec2 aim(kind==MortarKind?3.4f:2.f,0.f);
  const auto wind=[&]{
   g.hp=before;g.inv=0;g.x=aim.x;g.z=aim.y;
   enemy.wind=enemy.burst=enemy.wait=0;
   stepVariant(enemy,frame,aim,aim,glm::length(aim),true);
   assert(enemy.wind>0&&g.hp==before);
  };
  const auto release=[&]{
   for(int f=0;f<120&&enemy.wind>0;++f)
    stepVariant(enemy,frame,{g.x,g.z},{g.x,g.z},std::hypot(g.x,g.z),true);
   assert(enemy.burst>0);
  };
  wind();release();assert(g.hp==before-1);
  wind();
  if(kind==SweeperKind){g.x=0;g.z=2.f;}
  if(kind==MortarKind)g.z=mortarRadius+.18f;
  if(kind==BellKind)g.x=bellRadius+.18f;
  release();
  assert(g.hp==before);
  g.x=aim.x;g.z=aim.y;
  for(int f=0;f<6;++f)stepVariant(enemy,frame,aim,aim,glm::length(aim),true);
  assert(g.hp==before);
  wind();
  damage(enemy,1,1,0,1,0,true);
  assert(enemy.wind==0&&enemy.burst==0&&enemy.stun>0);
 }
}
// Include the far side of the wind-up and the first recoil frame at each
// elevation. A single clipped pose produces a very visible pop in motion.
static void variantSilhouettes(){
 constexpr std::array<unsigned char,tileSize*tileSize> intact{};
 for(int kind:{SweeperKind,MortarKind,BellKind}){
  for(int frame=0;frame<variationFramesPerActor;++frame){
   const auto model=variantPose(kind,frame);
   for(int tier:{0,2,3})for(int angle=0;angle<variationAngles;++angle){
    SpriteBounds bounds{};
    generateChessAtlas(intact,false,&model,&bounds,variationCell,tier*views+angle*views/variationAngles);
    assert(bounds.right>bounds.left&&bounds.bottom>bounds.top);
    assert(bounds.left>=2&&bounds.top>=2);
    assert(bounds.right<variationCell.width-1&&bounds.bottom<variationCell.height-1);
   }
  }
 }
}
static void committedAttacks(){
 for(float offset:{0.f,hopperRadius-.01f,hopperRadius+.01f}){
  arena(Hammer);g.levels[Hammer]=0;spawn=30;
  auto& hopper=piece(0,0,0);hopper.kind=3;hopper.ax=1;hopper.wind=.01f;
  g.x=hopperReach*.5f;
  for(int i=0;i<20;i++)tick(frame,0,0);
  assert(g.hp==6&&hopper.y>0&&hopper.burst>0);
  g.x=hopperReach;g.z=offset;
  for(int i=0;i<12;i++)tick(frame,0,0);
  assert(absf(hopper.x-hopperReach)<.001f&&hopper.y==0&&hopper.stun>0);
  assert(g.hp==(offset<hopperRadius?4:6));
 }
 arena(Hammer);g.levels[Hammer]=0;spawn=30;
 auto& a=piece(0,3,0);auto& b=piece(1,0,3);
 a.kind=b.kind=1;a.phase=b.phase=-1;
 tick(frame,0,0);
 assert(a.wind>0&&b.wind==0);
 for(int i=0;i<24;i++)tick(frame,0,0);
 assert(b.wind-a.wind>.25f);
}
int main(){
 committedAttacks();
 variantSilhouettes();
 drive();foldAndSweep();bank();tetherAndStaple();chargeAndFuses();royals();captureReadability();variantTelegraphs();
 std::puts("Seven weapon specialties, bounded chains, co-op ownership, in-flight checkpoint Royals and capture readability passed.");
}
