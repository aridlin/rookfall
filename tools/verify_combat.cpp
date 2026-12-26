#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include "legacy-rank-fixture.hpp"
static constexpr bool accessibilityMode=false;
static constexpr bool barePiecesMode=false;
#include "piece_material.hpp"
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
  auto& center=*std::find_if(shots,shots+P,[](const Shot& s){return bool(s.touched&forkReady);});
  center.touched|=bankReady;
  creditCardHit(center,0);creditCardHit(center,3);
  for(int i=0;i<15;++i)stepCards(frame);
  assert(aliveShots()==3+2*rank);
  // Only the card that actually hit these pieces keeps its credit across the bank.
  assert((center.touched&banked)&&(center.touched&cardCredits));
  assert(std::count_if(shots,shots+P,[](const Shot& s){return bool(s.touched&cardCredits);})==1);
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
static void formationChecks(){
 arena(Hammer);
 for(auto& u:units)u={};
 court.floor=3;
 const vec2 player(0,0);
 auto aim=[&](int i){
  return formationTarget(i,player,{},player,glm::length(vec2(units[i].x,units[i].z)));
 };
 auto& guard=piece(0,3,0);guard.kind=2;guard.wait=1;
 piece(1,3.8f,0).kind=1;
 auto& other=piece(2,5,0);other.kind=2;other.wait=1;
 assert(std::abs(aim(0).x-2.63f)<.01f&&aim(2)==player);
 guard.wind=.3f;assert(aim(0)==player);
 guard.wind=0;units[1].hp=0;assert(aim(0)==player);
 piece(0,3,0);piece(1,3,0);piece(2,3,0);
 assert(aim(0).y>.9f&&aim(1)==player&&aim(2).y<-.9f);
 auto& knight=piece(3,3,0);knight.kind=3;knight.wait=1;
 assert(std::abs(aim(3).y)>2.f);
 knight.burst=.2f;assert(aim(3)==player);
 knight.burst=0;wall(2);assert(aim(3)==player);
 court.floor=2;assert(aim(0)==player);
}
static void stackChecks(){
 arena(Hammer);
 g.x=g.z=0;
 for(auto& u:units)u={};
 auto& target=piece(0,0,4);
 auto& covered=piece(1,4,0);
 auto& far=piece(2,0,6);
 wall(1);
 auto pulse=[](int rank){
  ranks[Aftershock]=rank;echoX=echoZ=0;echoAt=.001f;
  prepareFighter(frame);prepareFighter(frame);
 };
 pulse(2);assert(target.hp==20);
 pulse(10);assert(target.hp==10&&covered.hp==20&&far.hp==20);
 drops={{Loot::Shard,0,4,1,1},{Loot::Shard,4,0,1,1}};
 ranks[FieldCoil]=2;gather(frame);assert(drops[0].z==4);
 ranks[FieldCoil]=10;gather(frame);assert(drops[0].z<4&&drops[1].x==4);
 ranks[QuickCastle]=3;float before=castlePeriod();
 ranks[QuickCastle]=10;assert(castlePeriod()<before&&castlePeriod()>castleDuration);
 assert(springPeriod(1.f,1.f,10)<springPeriod(1.f,1.f,3));
 puts("Stacked echo, wall occlusion, pickup range and cooldown progression passed.");
}
static void chainChecks(){
 auto kill=[](int i,int source){damage(units[i],1,1,0,0,0,false,false,source);};
 auto lane=[](){
  arena(Cards);g.x=g.z=0;
  for(auto& u:units)u={};
  for(int i=0;i<12;++i)piece(i,0,i*1.5f,1);
 };
 lane();kill(0,Cards);assert(g.kills==1&&chainTraceIndex==0);
 lane();ranks[MutualDestruction]=ranks[Bomb]=1;
 balance::floor={};balance::recording=true;
 kill(0,BombSlot);
 assert(g.kills==7&&chainTraceIndex==6&&chainBudget[0]==2);
 kill(7,BombSlot);
 assert(g.kills==10&&chainTraceIndex==8&&!chainBudget[0]);
 assert(balance::floor.kills[BombSlot]==10&&balance::floor.damage[BombSlot]==10);
 balance::recording=false;
 lane();ranks[LiveWire]=ranks[ArcLance]=1;
 wall(1);piece(1,2.4f,0,1);
 kill(0,ArcSlot);
 assert(units[1].hp==1&&units[2].hp==0&&chainTraceIndex==6);
 lane();ranks[MutualDestruction]=ranks[Bomb]=ranks[LiveWire]=ranks[ArcLance]=ranks[LastDeal]=1;
 balance::floor={};balance::recording=true;
 kill(0,Cards);
 assert(balance::floor.kills[Cards]==1&&balance::floor.kills[BombSlot]&&balance::floor.kills[ArcSlot]);
 assert(aliveShots()==12&&chainTraceIndex<=12);
 balance::recording=false;
 lane();ranks[LastDeal]=1;kill(0,Cards);
 assert(aliveShots()==2&&(shots[0].touched&secondaryCard));
 piece(1,shots[0].x+shots[0].vx*frame,shots[0].z+shots[0].vz*frame,1);
 stepCards(frame);
 assert(g.kills==2&&aliveShots()==1&&chainBudget[0]==7);
 // A full deck must never evict a live projectile.
 for(auto& shot:shots){shot.life=.42f;shot.touched=bankReady;}
 kill(2,Cards);
 for(const auto& shot:shots)assert(shot.life==.42f&&shot.touched==bankReady);
 lane();coopActive=true;guestRook={};guestBuild={};
 {GuestFighter fighter;g.levels[Cards]=ranks[LastDeal]=1;kill(0,Cards);}
 assert(guestRook.kills==1&&!g.kills&&!aliveShots()&&guestBuild.cards[0].life>0);
 assert(chainBudget[0]==8&&chainBudget[1]==7);
 coopActive=false;start(Cards,117);
 ranks[MutualDestruction]=ranks[LiveWire]=ranks[LastDeal]=ranks[Bomb]=ranks[ArcLance]=1;
 piece(0,g.x,g.z,1);kill(0,Cards);
 assert(aliveShots()==2);
 auto saved=captureRun();start(Hammer,117);
 assert(unpack(saved,true)&&ranks[MutualDestruction]&&ranks[LiveWire]&&ranks[LastDeal]);
 assert(aliveShots()==2&&(shots[0].touched&secondaryCard)&&!chainTraceIndex);
 puts("Bounded chain, blocked arcs, card provenance, full deck, co-op ownership, attribution and save checks passed.");
}
static void greedChecks(){
 coopActive=networkCoop=false;
 start(Hammer,119);
 assert(!greedTier);
 int site=-1;
 for(int i=0;i<4;i++)if(landmarks[i].kind==GreedAltar){assert(site<0);site=i;}
 assert(site>=0);
 vec2 center=landmarks[site].center;
 g.x=center.x;g.z=center.y;
 court.defeated=true;assert(useLandmark()<0);court.defeated=false;
 for(int i=1;i<=3;i++){
  if(i==2){
   coopActive=true;guestRook.mode=1;guestRook.hp=4;guestRook.x=center.x;guestRook.z=center.y;
   {GuestFighter fighter;assert(useLandmark()==site);}
   coopActive=false;
  }else assert(useLandmark()==site);
  assert(useLandmark()<0&&greedTier==i);
  auto data=captureRun();start(Hammer,57);
  assert(unpack(data,true)&&greedTier==i&&!reserveStep&&!endingEvidence);
  assert(landmarks[site].kind==GreedAltar&&landmarkUsed(site)==(i==3));
  auto u=makeReinforcement({1,0});
  assert(u.hp>pieceHealth(u,court.floor,g.clock,runDifficulty));
 }
 assert(useLandmark()<0);
 drops.clear();marks=0;
 for(int i=0;i<4;++i)damage(piece(i,g.x,g.z,1),1,1,0,0,0,false,false,Hammer);
 int value=0;
 for(auto d:drops)if(d.type==Loot::Shard)value+=d.value;
 assert(marks==7&&value==7);
 advanceFloor();assert(!greedTier&&!reserveStep);
 puts("Greed tiers, guest activation, checkpoint isolation, payouts and floor reset passed.");
}
static void fortuneChecks(){
 coopActive=networkCoop=false;
 start(Hammer,117);
 const unsigned initial=rng;
 assert(critMultiplier(0)==1&&critMultiplier(4)==2&&critMultiplier(8)==3&&initial==rng);
 int triple=0,scheduled[3]={},royal[2]={},bonus=0;
 constexpr int samples=20000;
 for(int i=0;i<samples;++i)triple+=critMultiplier(5)==3;
 assert(triple>4750&&triple<5250);
 g.level=9;
 for(int i=0;i<samples;i++){
  const unsigned seed=unsigned(i)*2654435761u;
  int date=whiteEncounterFloor(seed,4);
  assert(date>=4&&date<=6);
  scheduled[date-4]++;
  uint32_t next=seed;
  for(int floor=4;floor<=15;floor++){
   assert((whiteEncounterFloor(next,floor)==floor)==(date==floor));
   next=1664525u*next+1013904223u;
  }
  for(int j=0;j<2;j++){
   ranks[LuckyPenny]=4*j;
   rng=seed;
   std::fill(previousOffers,previousOffers+3,-1);
   assert(draft()&&offers[2]>=0);
   royal[j]+=catalog[offers[2]].rarity==Rarity::Royal;
  }
 }
 for(int count:scheduled)assert(count>6000&&count<7300);
 assert(royal[1]>royal[0]+3000);
 start(Hammer,119);ranks[LuckyPenny]=4;
 for(int i=0;i<samples;++i){
  drops.clear();
  damage(piece(0,0,0,1),1,1,0,0,0,false,false,Hammer);
  for(auto& d:drops)bonus+=d.type==Loot::Shard&&d.value==2;
 }
 assert(bonus>4550&&bonus<5050);
 printf("Per %d samples: 125%% triples %d, bonus shards %d, Black %d/%d/%d, Royal wildcards %d -> %d.\n",samples,triple,bonus,scheduled[0],scheduled[1],scheduled[2],royal[0],royal[1]);
 start(Hammer,117);ranks[LoadedDice]=8;ranks[CompoundInterest]=1;
 auto& victim=piece(0,0,0,100);
 for(int cash:{99,100,199,200}){
  marks=cash;
  assert(weaponDamage(1,Hammer,victim)==3*(1+cash/100));
  assert(weaponDamage(1,weaponKinds,victim)==1);
 }
 damage(victim,1,1,0,0,0,false,false,Hammer);
 assert(victim.hp==91&&critStamp.multiplier==3);
 coopActive=true;resetPartner();
 {GuestFighter fighter;
  ranks[LoadedDice]=0;ranks[CompoundInterest]=0;
  assert(weaponDamage(1,Hammer,victim)==1);
 }
 assert(weaponDamage(1,Hammer,victim)==9);
 coopActive=false;
 start(Hammer,117);ranks[LoadedDice]=5;ranks[LuckyPenny]=4;ranks[CompoundInterest]=1;marks=240;
 auto data=captureRun();
 const int roll=critMultiplier(5);
 start(Hammer,119);
 assert(unpack(data,true)&&ranks[LoadedDice]==5&&ranks[LuckyPenny]==4&&ranks[CompoundInterest]&&marks==240);
 assert(critMultiplier(5)==roll);
 data=captureV34();
 RunSave h;std::memcpy(&h,data.data(),sizeof h);
 size_t offset=sizeof h+h.lootCount*sizeof(Drop)+h.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras)+sizeof(MintState);
 data.erase(data.begin()+offset+v29RankBytes,data.begin()+offset+sizeof(RankExtension)+sizeof(PassState)+sizeof(MiracleState));
 h.version=29;h.bytes=data.size();h.checksum=digest(data);std::memcpy(data.data(),&h,sizeof h);
 assert(unpack(data,true)&&!ranks[LoadedDice]&&!ranks[LuckyPenny]&&!ranks[CompoundInterest]);
}
static void chestChecks(){
 coopActive=networkCoop=false;
 start(Hammer,119);
 int missed=0,royal[2]={},rare[2]={};
 for(int floor=1;floor<=10;floor++)for(unsigned seed=0;seed<100;seed++){
  court.floor=floor;court.seed=seed;
  dungeon.generateDistrict(seed,floor);placeMint();placeTrial();placeDiscoveries();placeLandmarks();placeChest();
  if(!treasure.placed){++missed;continue;}
  g.x=treasure.at.x;g.z=treasure.at.y+1.16f;
  assert(nearChest()&&dungeon.fits(g.x,g.z,rookFootprint));
  placeWhite();assert(!whitePlaced||!overlapsChest(whiteCenter));
 }
 printf("Chests missing %d / 1000\n",missed);
 assert(!missed);
 start(Cards,119);
 for(unsigned seed=0;seed<10000;seed++){
  court.seed=seed;
  for(int j=0;j<2;j++){
   ranks[LuckyPenny]=4*j;
   int id=treasureReward();assert(id>=0&&rankAvailable(id)&&keepsWeaponCount(id));
   rare[j]+=catalog[id].rarity!=Rarity::Standard;
   royal[j]+=catalog[id].rarity==Rarity::Royal;
  }
 }
 assert(royal[1]>royal[0]+900&&rare[1]>rare[0]+2000);
 printf("10000 chests rare or better %d -> %d, royal %d -> %d\n",rare[0],rare[1],royal[0],royal[1]);
 start(Cards,119);marks=chestPrice();
 assert(!buyChest());
 const vec2 center=treasure.at;
 g.x=center.x;g.z=center.y+1.16f;
 --marks;assert(!buyChest()&&marks==chestPrice()-1&&!discoveryOpened(chestBit));++marks;
 auto before=captureRun();int id=treasureReward(),prior=rankOf(id);
 assert(buyChest()&&rankOf(id)==prior+1&&marks==0);
 marks=200;assert(!buyChest()&&marks==200);
 float clock=g.clock;tick(frame,0,0);assert(g.clock==clock);
 auto after=captureRun();
 start(Hammer,5);
 assert(unpack(before,true)&&treasure.at==center&&treasureReward()==id&&buyChest());
 assert(unpack(after,true)&&treasure.at==center&&marks==200&&!buyChest()&&rankOf(id)==prior+1);
 advanceFloor();assert(!discoveryOpened(chestBit)&&treasure.reward<0);
 coopActive=true;start(Cards,119);marks=200;
 g.x=guestRook.x=treasure.at.x;g.z=guestRook.z=treasure.at.y+1.16f;
 {GuestFighter guest;assert(buyChest()&&treasure.seat==1&&rankOf(id)==prior+1);}
 assert(!buyChest()&&marks==200-chestPrice()&&rankOf(id)==prior);
 coopActive=false;
 puts("Chest price, reach, hitstop, deterministic restore, floor reset and guest ownership passed.");
}
static void curseChecks(){
 coopActive=networkCoop=false;
 auto ready=[](unsigned seed){
  start(Cards,seed);marks=50;
  g.x=treasure.at.x;g.z=treasure.at.y+1.16f;
  assert(buyChest()&&!signContract());treasure.age=3;
 };
 for(unsigned seed:{119u,2167u}){
  ready(seed);assert(signContract()&&!signContract());
  auto data=captureRun();start(Hammer,5);
  assert(unpack(data,true)&&bossCursed()&&!signContract());
  dungeon.updateFlow(g.x,g.z);summonKing();
  auto& boss=units[kingSlot];boss.wait=0;
  assert(court.kingHealth==(armoredCourt()?18:12));
  court.timer=1;stepKing(boss,.10f,false,9,{g.x,g.z});
  assert(std::abs(court.timer-(armoredCourt()?.90f:.85f))<.001f);
  court.warning=1;stepKing(boss,.10f,false,9,{g.x,g.z});
  assert(std::abs(court.warning-.90f)<.001f);
  int reward=treasureReward(true);
  assert(reward>=0&&catalog[reward].rarity!=Rarity::Standard);
  int old=rankOf(reward);
  damage(boss,100,1,0,0,0,false,false,Cards);
  damage(boss,100,1,0,0,0,false,false,Cards);
  assert(court.defeated&&treasure.prize&&rankOf(reward)==old+1);
  assert(!startOvertime());
  treasure.age=3;
  auto& crown=drops.back();assert(crown.type==Loot::Crown);
  crown.age=1;crown.x=g.x;crown.z=g.z-1.6f;
  assert(startOvertime()&&!startOvertime()&&overtimeTier()==1);
  court.timer=59.99f;
  spawn=0;unsigned posted=postedWaves;
  tick(frame,0,0);
  assert(postedWaves>posted&&overtimeTier()==5&&court.timer==60);
  auto after=captureRun();start(Hammer,5);
  assert(unpack(after,true)&&overtimeTier()==5&&rankOf(reward)==old+1);
  int cash=marks;
  damage(piece(0,g.x,g.z,1),1,1,0,0,0,false,false,Cards);
  assert(marks==cash+2&&drops.back().value==2);
  for(auto& d:drops)if(d.type==Loot::Crown){g.x=d.x;g.z=d.z;}
  gather(frame);assert(g.mode==5);
  advanceFloor();assert(!overtime()&&!bossCursed()&&overtimeTier()==0);
 }
 ready(119);court.floor=3;assert(!signContract());
 ready(119);coopActive=true;resetPartner();
 guestRook.x=g.x;guestRook.z=g.z;
 {GuestFighter guest;assert(signContract());}
 summonKing();auto& king=units[kingSlot];king.wait=0;
 int id=treasureReward(true),before=rankOf(id);
 damage(king,100,1,0,0,0,false,false,Cards);
 assert(treasure.seat==1&&rankOf(id)==before);
 {GuestFighter guest;assert(rankOf(id)==before+1);}
 coopActive=false;
 puts("Both curses, warning duration, one payout, signer ownership, overtime pressure, save and crown exit passed.");
}
int main(){
 curseChecks();
 chestChecks();
 fortuneChecks();
 greedChecks();
 chainChecks();
 stackChecks();
 formationChecks();
 committedAttacks();
 variantSilhouettes();
 drive();foldAndSweep();bank();tetherAndStaple();chargeAndFuses();royals();captureReadability();variantTelegraphs();
 std::puts("Seven weapon specialties, bounded chains, co-op ownership, in-flight checkpoint Royals and capture readability passed.");
}
