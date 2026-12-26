// Fixed-step game simulation shared through WebAssembly linear memory.
#pragma once
#include "dungeon.hpp"
#include "run_preset.hpp"
#include "balance_stats.hpp"
#include "weapon_feats.hpp"
static float sqrtf_(float a){return __builtin_sqrtf(a);}
static float absf(float x){return x<0?-x:x;}
static float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
static const int N=38, P=48;
#include "enemy_variants.hpp"
static constexpr float unitDeathHold=1.2f;
struct Unit {float x,z,kind,hp,vx,vz,y,vy,stun,dust,maxHp,heading,dead,phase,wait,wind,burst,ax,az;};
struct Shot {float x,z,vx,vz,life,bounces,pierce; unsigned long long touched;};
// Spare bits travel with the saved projectile. Cards already airborne on upgrade
// or migrated from older builds finish the throw with their original behavior.
static constexpr unsigned long long secondaryCard=1ull<<61,forkReady=1ull<<59,doubleFork=1ull<<60,bankReady=1ull<<62,banked=1ull<<63;
// Keep the first two distinct hits separate from the collision mask. A bank
// resets collision eligibility while a fork starts a new card's achievement.
static_assert(N<=46);
static constexpr uint64_t arcGuide=1ull<<46;
static constexpr uint64_t cardCredits=0xfffull<<47;
static void creditCardHit(Shot& card,int index){
 const unsigned hit=index+1,first=(card.touched>>47)&63,second=(card.touched>>53)&63;
 if(hit==first||hit==second)return;
 if(!first||!second)card.touched|=uint64_t(hit)<<(first?53:47);
 else performFeat(StraightLine);
}
struct Run {float x,z,heading,hp,inv,clock,kills,xp,goal,level,mode,weapon,phase,dirX,dirZ,serial,swing,freeze,score,levels[3],wave;};
static int fractureStage(float hp,float maxHp){
 if(hp>=maxHp||maxHp<=0)return 0;
 if(hp*3<=maxHp)return 3;
 return hp*3<=2*maxHp?2:1;
}
static bool elite(const Unit& unit){return (unit.kind==1||unit.kind==2)&&unit.phase==-2.f;}
static float pinRange(const Unit& unit){return elite(unit)?7.7f:7.f;}
static float pinWidth(const Unit& unit){return elite(unit)?.36f:.32f;}
static constexpr float hopperReach=2.68f,hopperRadius=.74f;
static float chargeRange(const Unit& unit){
 return unit.kind==1?2.45f:unit.kind==2?(elite(unit)?4.f:3.15f):hopperReach;
}
static vec2 enemyChargeDirection(int kind,vec2 aim){
 const float x=aim.x>0?1.f:-1.f,z=aim.y>0?1.f:-1.f;
 const bool horizontal=absf(aim.x)>absf(aim.y);
 if(kind==1)return {x*.7071f,z*.7071f};
 if(kind==2)return horizontal?vec2(x,0):vec2(0,z);
 return {x*(horizontal?.8944f:.4472f),z*(horizontal?.4472f:.8944f)};
}
static constexpr float enemyWind(int kind,bool pin,bool reinforced){
 return pin?(reinforced?1.14f:.86f):kind==1?.48f:kind==2?(reinforced?.86f:.72f):.54f;
}
static constexpr float enemyBurst(int kind,bool pin,bool reinforced){
 return pin?.17f:kind==1?.36f:kind==2?(reinforced?.50f:.45f):.48f;
}
static constexpr float enemyRushSpeed(int kind,bool reinforced){
 return kind==1?6.6f:kind==2?(reinforced?8.f:7.f):5.45f;
}
static int eliteStartFloor(int tier){return tier>=3?2:4;}
static unsigned eliteCaptures;
struct RivetShot {
 vec2 origin{},end{};
 std::array<vec2,3> hits{};
 unsigned serial=0;
 int count=0;
};
static RivetShot rivetShot;
static constexpr float rivetFireTime=.22f,rivetWindup=.10f,rivetFlashTime=.13f;
static Unit units[N]; static Shot shots[P]; static Run g;static unsigned rng;static float spawn,recoil;
static int arcTarget=-1;
static float arcAge=0;
// One launched body per fighter. Its slot cannot respawn during this short flight.
struct DrivenPiece {int slot=-1;float life=0;};
static DrivenPiece driven;
struct BombState {vec2 origin{},target{};float age=-1,cooldown=0;};
static BombState bomb;
static constexpr float bombFuse=.48f,bombBlastDuration=2.45f,bombRepeatDelay=.42f;
static float random01(){rng=rng*1664525u+1013904223u;return (rng>>8)/16777216.f;}
#include "upgrades.hpp"

static float cool[weaponKinds]{};
enum class WhiteDeal : uint8_t { None, ThreeHearts, BloodCastle, FirstClaim, OpenSeason, RedLedger, BorrowedTime };
#include "coop.hpp"
#include "playable.hpp"
#include "night_shift.hpp"
static WhiteDeal whiteDeal=WhiteDeal::None;
static bool whiteCastlePending=false;
#include "relics.hpp"
#include "trade.hpp"
struct SpoolState { float x,z,endX,endZ; unsigned long long outbound,returning; };
static SpoolState spool;
static unsigned spoolStrikes,cardStrikes;
static float guardTimer,echoAt,echoX,echoZ;
static unsigned spawnCount;
static int featuredKind=0,featuredBoss=0;
static void move(float &x,float &z,float dx,float dz,float radius){
 if(dx!=0&&!crossesShutter(x,z,x+dx,z)&&dungeon.fits(x+dx,z,radius))x+=dx;
 if(dz!=0&&!crossesShutter(x,z,x,z+dz)&&dungeon.fits(x,z+dz,radius))z+=dz;
}
#include "bursts.hpp"
enum ChallengeRule : unsigned { Rush=1, IronRanks=2, ThinShell=4, HeavyCastle=8 };
static unsigned challengeRules=0;
#include "castle.hpp"
static bool bossCursed();
static bool armoredCourt();
static int overtimeTier();
static void convoyArmour();
// Even an instant reload must leave the single live projectile slot occupied
// through the last detonation. The lingering blast graphic can be replaced.
static float pendingBombTime(){
 if(bomb.age<0)return 0.f;
 const float lastHit=bombFuse+(ranks[Overclock]?bombRepeatDelay:0.f);
 return std::max(0.f,lastHit-bomb.age);
}
#include "court.hpp"
#include "scooter.hpp"
#include "pomeranian.hpp"
#include "coop_build.hpp"
#include "kwietek.hpp"
static bool buyCounterItem(int slot,int shelf=0,bool onCredit=false){
 if(g.mode!=counterMode||slot<0||slot>=counterStockSize||shelf<0||shelf>1)return false;
 const int item=counterItemAt(court.floor,court.seed,slot,shelf);
 const auto& offer=counterOffers[item];
 if(ownsCounterItem(item)||!counterItemCompatible(item))return false;
 const int gap=offer.price-marks;
 if(gap>0){
  if(!onCredit||!counterCreditAvailable(gap))return false;
  debt={gap,court.floor+3+int((court.seed>>7)&1u),0};
 }
 marks=std::max(0,marks-offer.price);
 if(item==ScooterItem){ranks[Kukirin]=1;mountScooter();}
 else if(item==KikoItem){ranks[Pomeranian]=1;callPomeranian();}
 else carriedRelics|=1u<<offer.relic;
 return true;
}
static bool toggleLoadout(int gear){
 if(g.mode!=4)return false;
 if(gear==Kukirin&&ranks[Kukirin]){
  disabledLoadout^=scooterDisabled;
  if(ridingScooter())mountScooter();
  else{
   travelDirection=scooterDirection(scooter.yaw);
   castleCooldown=castlePeriod();castleTime=0;castleCanCheck=false;castleChain={};scooterContact=false;
  }
  return true;
 }
 if(gear==Pomeranian&&ranks[Pomeranian]){
  disabledLoadout^=kikoDisabled;callPomeranian();return true;
 }
 return false;
}
static int greedTier=0;
static int pieceHealth(const Unit& unit,int floor,float clock,int difficulty){
 int base=unit.kind==SweeperKind?4:unit.kind==MortarKind?3:unit.kind==BellKind?5:elite(unit)?6:unit.kind==2?4:unit.kind?2:1;
 return base+floor/2+int(clock/120)+difficulty/2;
}
static Unit makeReinforcement(vec2 inward){
 Unit u{};
 u.vx=inward.x*2.7f;u.vz=inward.y*2.7f;u.stun=.16f;
 u.heading=atan2f(inward.x,inward.y);
 static constexpr int opening[]={0,1,3};
 u.kind=spawnCount<3?opening[spawnCount]:random01()<.55f?0:random01()<.55f?1:3;
 // Regular file rams begin after the opening arrivals.
 if(spawnCount>=7&&spawnCount%(court.floor==1?5:3)==2)u.kind=2;
 ++spawnCount;u.phase=random01()*6.28f;
 if(u.kind==1&&((court.floor>=2&&u.phase>2.f)||(spawnCount>=8&&spawnCount%2==0)))u.phase=-1;
 const int mixFloor=court.floor+int(runPreset);
 const int eliteFloor=runPreset==RunPreset::Classic?eliteStartFloor(runDifficulty):3-int(runPreset);
 const int eliteCadence=mixFloor>=7?9:13-2*int(runPreset);
 if(court.floor>=eliteFloor&&spawnCount%eliteCadence==0&&
    std::count_if(units,units+kingSlot,[](const Unit& unit){return unit.hp>0&&elite(unit);})<2){
  u.kind=(spawnCount/eliteCadence)%2?2:1;
  u.phase=-2.f;
 }
 // Leave room to learn each warning before enemy groups layer them.
 const bool earlyVariety=runPreset==RunPreset::Classic&&court.floor<=4&&runDifficulty<4;
 int varietyCadence=3;
 if(earlyVariety)varietyCadence=runDifficulty<2&&court.floor<4?6:5;
 const int varietyLimit=earlyVariety?2:4;
 if(featuredKind&&featuredKind<SweeperKind&&spawnCount%4==0&&!elite(u)){
  u.kind=featuredKind;
  u.phase=featuredKind==1?-1.f:featuredKind==2?-2.f:0.f;
 }else if(mixFloor>=2&&!elite(u)&&spawnCount>=5&&(spawnCount-5)%varietyCadence==0&&
    std::count_if(units,units+kingSlot,[](const Unit& piece){return piece.hp>0&&variantKind(piece.kind);})<varietyLimit){
  const int variants=std::min(3,mixFloor-1);
  u.kind=featuredKind>=SweeperKind?featuredKind:SweeperKind+((spawnCount-5)/varietyCadence+int(court.seed%3))%variants;
  u.phase=0;
 }
 u.hp=u.maxHp=pieceHealth(u,court.floor,g.clock,runDifficulty);
 if(greedTier||overtimeTier())u.hp=u.maxHp+=std::ceil((.15f*greedTier+.20f*overtimeTier())*u.maxHp);
 if(challengeRules&IronRanks)u.hp=u.maxHp=std::ceil(1.5f*u.maxHp);
 u.wait=.4f+random01();return u;
}
#include "reinforcements.hpp"
#include "battle_damage.hpp"
static float guestMintRate(){return 1.f+.30f*guestBuild.ranks[MintDies];}
#include "mint.hpp"
#include "trial.hpp"
#include "discoveries.hpp"
#include "landmarks.hpp"
static bool overlapsChest(vec2 spot);
#include "white.hpp"
// Keep mutations here so a local draft, an online seat, and an automatic
// grant use exactly the same rank layout as workshop and checkpoint data.
static void raiseRank(int id){
 if(id<3)++g.levels[id];else ++ranks[id];
}
static void applyLevelReward(int id){
 if(id==Recovery){
  if(g.hp<court.maxHP())balance::heal(g.hp,std::min(g.hp+2,float(court.maxHP())));
  else earnMarks(1);
 }else{
  if(id==GrandArsenal){
   int commissioned=arsenalCommission();
   if(commissioned>=0)raiseRank(commissioned);
  }
  raiseRank(id);
 }
}
static void applyRoyalRelic(int id){
 if(id==IronSigil)++court.temper;
 else if(id==Heartwood)++court.vitality;
 else if(id==Lodestone)++court.magnet;
 else carriedRelics|=1u<<id;
}

#include "treasure.hpp"
#include "lost_recording.hpp"
#include "disturbances.hpp"
static void finishLevel(int automatic){
 g.xp-=g.goal;
 ++g.level;
 g.goal=levelGoal(int(g.level));
 if(guestFighterActive==balance::guestOnly)balanceLevel(int(g.level),automatic);
}
static bool relevantSupport(int id){
 if(id==MintDies)return ranks[MintDies]||mint.strokes||mint.brass;
 if(id==PatchKit)return ranks[PatchKit]||court.hits>0||g.hp<court.maxHP();
 if(id==Spring)return rankOf(Hammer)||rankOf(Chair)||rankOf(Cards)||rankOf(SteelSpool)||rankOf(RivetGun);
 return true;
}
static int minorReward(int level){
 // Two of every three ordinary level numbers prefer invested equipment.
 // Rotation breaks ties deterministically without spending combat RNG.
 int best=-1,score=-1,stack=-1;
 for(int offset=0;offset<UpgradeCount;++offset){
  int id=(level+offset)%UpgradeCount;
  bool support=chassisUpgrade(id);
  if(!rankAvailable(id)||(support?!relevantSupport(id):rankOf(id)==0))continue;
  // Finish ordinary ranks before granting extra stacks automatically.
  if(stackingRank(id)&&rankOf(id)>=catalog[id].cap){
   if(stack<0||extraStacks(id,rankOf(id))<extraStacks(stack,rankOf(stack)))stack=id;
   continue;
  }
  int value=(support==(level%3==1)?100:0)-rankOf(id)+10;
  if(value>score){best=id;score=value;}
 }
 return best>=0?best:stack;
}
static bool advanceEarnedLevels(){
 if(g.hp<=0||g.freeze>0)return false;
 // At most one milestone hand per tick. The small work budget also bounds
 // processing a huge carried XP award in a saturated Endless loadout.
 for(int i=0;i<majorInterval&&g.xp>=g.goal&&g.level<levelLimit;++i){
  int level=int(g.level)+1;
  if(nextMajorLevel(int(g.level))==level&&draft(-1,false))return true;
  int reward=minorReward(level);
  if(reward>=0)applyLevelReward(reward);
  else earnMarks(1);
  lastMinorUpgrade=reward>=0?reward:-2;
  ++minorGrantSerial;
  finishLevel(lastMinorUpgrade);
 }
 return false;
}
extern "C" {
void start(int weapon,unsigned seed,int difficulty=0,RunPreset preset=RunPreset::Classic){
 runPreset=preset;fieldPreview=false;night={};mastery={};consequences={};pendingFeats=0;miracles={};challengeRules=0;roles={};featuredKind=0;runWon=false;debt={};whiteDeal=WhiteDeal::None;whiteCastlePending=false;whitePlaced=false;marks=0;disabledLoadout=0;runDifficulty=difficulty;runFinalFloor=campaignLength(difficulty);carriedRelics=0;banishedUpgrades.reset();resetCastle();resetBursts();scooter={};scooterContact=false;dog={};g={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};rng=seed|1;for(auto &u:units)u={};for(auto &s:shots)s={};for(float &v:cool)v=0;
 resetField();teamPlay={};endingEvidence=0;battleDamage={};route=Route::Regular;court=Court{};court.seed=seed;court.arrival=1.5f;drops.clear();dungeon.generateDistrict(seed,court.floor);mint={};trial={};discoveries={};placeMint();placeTrial();placeDiscoveries();placeLandmarks();placeChest();spawnCount=0;guardTimer=0;echoAt=-1;
 std::fill(ranks,ranks+UpgradeCount,0);std::fill(previousOffers,previousOffers+3,-1);std::fill(offers,offers+3,-1);
 lastMinorUpgrade=-1;minorGrantSerial=0;
 recoil=0;g.hp=6;g.z=0;g.goal=levelGoal(1);g.level=1;g.mode=1;g.phase=5;
 driven={};spool={};g.weapon=weapon>=0&&weapon<weaponKinds&&(weapon!=SpoolSlot||spoolUnlocked)?weapon:Hammer;
 if(g.weapon>=SpoolSlot)ranks[weaponUpgradeIds[int(g.weapon)]]=1;else g.levels[int(g.weapon)]=1;
 spawn=.75f;
 if(coopActive){resetPartner();guestFlow.update();}
 queueEnemyWave(5);
}
void pick(int slot){
 if(g.mode!=2||slot<0||slot>=3||offers[slot]<0)return;
 int id=offers[slot];
 if(id>=UpgradeCount||(id!=Recovery&&!rankAvailable(id))||g.xp<g.goal||g.level>=levelLimit)return;
 applyLevelReward(id);
 finishLevel(-1);
 g.mode=1;
}
static void advanceFloor(Route choice=Route::Regular){
 resetField();
 const bool trip=consequences.power==PowerMode::Cut;
 consequences.ally=0;
 night.cellFlags&=Signal;
 night.echoSlot=0;night.won=0;night.played=0;night.event=Disturbance::Quiet;
 discoveries.opened&=~spillwayPaid;
 if(!debt.active)route=choice;
 if(balance::active)balance::flush(debt.active?"partial":"floor");
 if(!debt.active&&debt.due==court.floor+1){discoveries.opened&=~(curseMask|guestContract|overtimeMask);treasure={};startCollection();return;}
 if(debt.active)debt={};
 consequences={};
 night.spent=night.met=night.refused=0;
 night.tradedHere=false;
 resetCastle();resetBursts();scooterContact=false;++court.floor;court.captures=court.seals=court.issued=court.beat=0;
 court.summoned=court.defeated=false;court.warning=court.strike=court.hurt=court.block=0;
 teamPlay={};battleDamage={};court.arrival=1.5f;court.target.clear();drops.clear();
 court.seed=court.seed*1664525u+1013904223u;dungeon.generateDistrict(court.seed,districtDepth(court.floor));
 int mintBrass=mint.brass;mint={};mint.brass=mintBrass;trial={};discoveries.opened=0;placeMint();placeTrial();placeDiscoveries();placeLandmarks();placeChest();placeWhite();scheduleDisturbance();
 if(trip){night.event=Disturbance::Blackout;night.age=0;}
 for(auto &u:units)u={};for(auto &s:shots)s={};
 const auto healBetweenFloors=[]{
  const int healing=hasRelic(AmberVial)?3:runPreset==RunPreset::Brutal?0:1;
  const float hp=g.hp>0?g.hp+healing:court.maxHP()*.5f;
  balance::heal(g.hp,std::min(hp,float(court.maxHP())));
 };
 driven={};spool={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};g.x=g.z=0;if(coopActive){
  resetPartnerPosition();
  GuestFighter fighter;
  healBetweenFloors();g.mode=1;g.inv=1.3f;g.freeze=0;g.phase=5;
  resetCastle();for(float& v:cool)v=0;
  for(auto& shot:shots)shot={};
  driven={};spool={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};recoil=guardTimer=0;echoAt=-1;callPomeranian();
 }
 callPomeranian();g.inv=1.3f;g.freeze=0;g.phase=5;g.mode=1;
 healBetweenFloors();guardTimer=recoil=0;echoAt=-1;spawn=.9f;
 for(float &v:cool)v=0;
 if(coopActive)guestFlow.update();
 if(trip||!startConvoy())queueEnemyWave(4);
}
static void leaveRoyalDraft(){
 if(counterFloor(court.floor)){g.mode=counterMode;guestRook.mode=counterMode;}
 else advanceFloor();
}
void promote(int choice){
 if(g.mode!=5||choice<0||choice>2)return;
 applyRoyalRelic(relicOffer(court.seed,choice));
 leaveRoyalDraft();
}
void pauseGame(){if(g.mode==1)g.mode=4;else if(g.mode==4)g.mode=1;}
}
static int critMultiplier(int rank){
 const int quarters=rank%4;
 return 1+rank/4+int(quarters&&random01()<quarters*.25f);
}
static int weaponDamage(int amount,int source,const Unit& target){
 if(source<0||source>=weaponKinds)return amount;
 if(ranks[CompoundInterest])amount+=marks/100;
 if(pieceMove.promoted>0)amount*=2;
 const int multiplier=critMultiplier(ranks[LoadedDice]);
 if(multiplier>1){
  if(critStamp.age>=.16f||multiplier>critStamp.multiplier)
   critStamp={{target.x,target.z},multiplier,0};
  // Keep the entire hit inside signed arithmetic even on a deep endless save.
  amount=int(std::min<int64_t>(100000000,int64_t(amount)*multiplier));
 }
 if(whiteDeal==WhiteDeal::ThreeHearts)return 3*amount;
 if(whiteDeal==WhiteDeal::FirstClaim)
  return target.hp>=target.maxHp?2*amount:std::max(1,amount/2);
 return amount;
}
static void rechargeBloodCastle(){
 if(whiteDeal==WhiteDeal::BloodCastle)castleCooldown=0;
}
static void recordCapture(){
 ++g.kills;
 if(hasRelic(CounterRatchet)&&int(g.kills)%6==0)rearmAutoWeapons();
 if(!ridingScooter())pieceMove.rush.capture();
 rechargeBloodCastle();
 if(whiteDeal==WhiteDeal::RedLedger&&g.hp>0&&g.hp<court.maxHP()&&int(g.kills)%12==0){
  balance::heal(g.hp,std::min(float(court.maxHP()),g.hp+1.f));
  emitBurst(BurstKind::Repair,g.x,.36f,g.z);
 }
}
#include "team_play.hpp"
static void breakScreen(Unit&);
static Unit& interception(Unit&,int,float,float);
static bool frontPlate(const Unit&);
static void captureMiracle(const Unit&,bool);
static void captureChain(vec2 start,int source);
static void damage(Unit &recipient,int amount,float dx,float dz,float push,float lift,bool checked=false,bool continuous=false,int source=7,bool allowChain=true){
 Unit& u=interception(recipient,source,dx,dz);
 if(u.hp<=0||(u.kind==4&&u.wait>0))return;
 amount+=court.temper;
 if(u.y>.4f&&alternateForm(Chair)&&source>=0&&source<weaponKinds)amount+=3;
 const bool slam=u.kind!=4&&u.y>.40f&&hasRelic(CounterPunchDie);
 if(slam)amount+=2;
 if(hasRelic(CounterKnuckle)||hasRelic(CounterLongglass)){
  float dx=u.x-g.x,dz=u.z-g.z;
  bool close=dx*dx+dz*dz<2.1f*2.1f;
  if(close&&hasRelic(CounterKnuckle)){
   amount+=2;
   if(!slam)lift=std::max(lift,3.8f);
  }else if(!close&&hasRelic(CounterLongglass)){
   amount+=u.maxHp>0&&u.hp>=u.maxHp?3:2;
  }
 }
 if(debt.active&&u.kind==4){
  amount+=hasRelic(KingBrand)?2:0;
  amount=teamDamage(u,weaponDamage(amount,source,u));
  recordEncounter(u,amount,balance::KwietekEnemy);
  balance::hit(source,4,amount,int(u.hp),balance::KwietekEnemy);
  u.hp=std::max(0.f,u.hp-amount);
  if(u.hp==0){creditWeaponKill(source);rechargeBloodCastle();u.dead=kwietekWinTime;emitBurst(BurstKind::Royal,u.x,.9f,u.z);}
  return;
 }
 if(u.kind==4){
  amount+=hasRelic(KingBrand)?2:0;
  if(court.gatekeeper()&&court.warning>0)amount=std::max(1,(amount+2)/3);
  if(court.hollowKnight()&&u.y>.45f)return;
  // Later monarchs shrug off part of a clustered impact. The first
  // strike of each burst still gets full value, including promotion damage.
  if(court.floor>=3&&u.stun>0)amount=std::max(1,(amount+1)/2);
  else if(!continuous)u.stun=.20f;
  amount=teamDamage(u,weaponDamage(amount,source,u));
  recordEncounter(u,amount);
  balance::hit(source,legacyEnemyKind(u.kind),amount,int(u.hp),enemyStat(u));
  const float before=u.hp;
  u.hp-=amount;u.dust=.18f;
  if(field.plate&&before>court.kingHealth-field.plate&&u.hp<=court.kingHealth-field.plate)
   emitBurst(BurstKind::CrownBreak,u.x,.80f+u.y,u.z);
  if(ranks[CrownBreaker]&&u.hp>0){
   const int bands=ranks[CrownBreaker]>=2?3:2;
   const float full=std::max(u.maxHp,float(court.kingHealth));
   for(int i=1;i<bands;++i){
    const float threshold=full*i/bands;
    if(before>threshold&&u.hp<=threshold){
     court.warning=court.strike=0;court.target.clear();court.timer=std::max(court.timer,1.65f);
     u.y=0;emitBurst(BurstKind::CrownBreak,u.x,.9f,u.z);
     break;
    }
   }
  }
  if(!continuous||u.hp<=0)emitBurst(u.hp<=0?BurstKind::Royal:BurstKind::Heavy,u.x,.90f+u.y,u.z,{dx,dz});
  if(u.hp<=0){court.defeated=true;court.warning=court.strike=0;court.target.clear();
   u.dead=bossBreakDuration;creditWeaponKill(source);recordCapture();g.score+=1500*court.floor;leaveDrop(Loot::Crown,u.x,u.z);payContract();}
  return;
 }
 if(u.maxHp<=0)u.maxHp=u.hp;
 amount=teamDamage(u,weaponDamage(amount,source,u));
 if(u.kind==2&&!checked&&source!=BombSlot&&frontPlate(u)){
  amount=std::max(1,amount/3);push*=.25f;lift=0;
  if(!continuous)emitBurst(BurstKind::Guard,u.x,.62f,u.z,{dx,dz});
 }
 recordEncounter(u,amount);
 balance::hit(source,legacyEnemyKind(u.kind),amount,int(u.hp),enemyStat(u));
  u.hp-=amount;u.dust=.37f;
 if(slam){
  u.y=0;u.vy=0;u.wind=u.burst=0;u.stun=std::max(.50f,u.stun);
  checked=true;lift=0;
  emitBurst(BurstKind::Dust,u.x,.10f,u.z,{dx,dz});
 }
 auto spark=u.hp<=0?BurstKind::Shatter:checked?BurstKind::Check:push>=4.f?BurstKind::Heavy:BurstKind::Steel;
 if(!continuous||u.hp<=0)emitBurst(spark,u.x,.68f+u.y,u.z,{dx,dz},source);
 const bool recording=night.echoSlot && &u==&units[night.echoSlot-1];
 const bool braced=(recording||(elite(u)&&u.kind==2&&(u.wind>0||u.burst>0)))&&!checked&&u.hp>0;
 if(!continuous&&!braced){u.wind=u.burst=0;u.vx=dx*push;u.vz=dz*push;u.stun=std::max(u.stun,.38f+.035f*push);u.vy=lift;u.y=lift>0?.015f:0;}
 breakScreen(u);
 if(u.hp<=0){u.wind=u.burst=0;u.dead=unitDeathHold;creditWeaponKill(source);recordCapture();g.score+=u.kind?150:100;++court.captures;
  if(recording){
   night.echoSlot=0;night.won=1;
   int id=recordingPrize();
   if(id>=0){applyLevelReward(id);lastMinorUpgrade=id;++minorGrantSerial;}
   else earnMarks(25);
   emitBurst(BurstKind::Royal,u.x,.8f,u.z);
  }
  if(elite(u))++eliteCaptures;
  // Spread fractional rewards across captures without consuming simulation RNG.
  const int bonus=int(overtime())+greedTier*court.captures/4-greedTier*(court.captures-1)/4;
  earnMarks(bonus+(elite(u)?3:1)*(route==Route::Treasury?2:1)+int(hasRelic(CounterDividend)));
  leaveDrop(Loot::Shard,u.x,u.z,bonus+(elite(u)?6:u.kind?2:1)+int(route==Route::Foundry)+int(consequences.power==PowerMode::Overdrive));
  if(court.issued<court.quota()&&court.captures>=(court.issued+1-(route==Route::Archive?__builtin_popcount(usedLandmarks):0))*court.capturesPerSeal()){leaveDrop(Loot::Seal,u.x,u.z);++court.issued;}
  if(ranks[LuckyPenny]&&random01()<luckBonus())leaveDrop(Loot::Shard,u.x,u.z,2);
  if(court.captures%repairInterval()==0)leaveDrop(Loot::Repair,u.x,u.z);
  captureMiracle(u,allowChain);
  if(allowChain)captureChain({u.x,u.z},source);
 }
}
#include "chain.hpp"
#include "synergies.hpp"
static void fireMirrorGuard(){
 const vec2 origin(g.x,g.z);
 for(auto& unit:units){
  if(unit.hp<=0||unit.kind==4)continue;
  const vec2 gap=vec2(unit.x,unit.z)-origin;
  const float distance=glm::length(gap);
  if(distance>2.65f||!dungeon.clear(origin.x,origin.y,unit.x,unit.z,.045f))continue;
  const vec2 direction=gap/std::max(.01f,distance);
  damage(unit,2,direction.x,direction.y,4.f,.6f,true);
 }
}
static float bombPeriod(){return 10.f-.55f*std::max(0,ranks[Bomb]-1);}
static float bombReach(){return 4.0f+.18f*ranks[Bomb]+(hasRelic(CounterMortar)?1.f:0.f);}
static float bombThrowRange(){return hasRelic(CounterMortar)?4.85f:3.25f;}
static vec2 aimBomb(vec2 start,vec2 fallback,vec2 direction=vec2(0)){
 const float radius=bombReach(),radiusSquared=radius*radius;
 const float range=bombThrowRange(),searchRadius=range+radius;
 std::array<vec2,N> targets;
 int count=0;
 for(const auto& unit:units){
  if(unit.hp<=0)continue;
  const vec2 position(unit.x,unit.z),gap=position-start;
  if(glm::dot(gap,gap)<searchRadius*searchRadius)targets[count++]=position;
 }
 if(!count)return fallback;

 vec2 best=fallback;
 int bestHits=0;
 float bestSpread=0;
 auto consider=[&](vec2 landing){
  // While moving, a throw follows the input. Assist can center it on an
  // enemy pack in front, with no automatic turn into the opposite hallway.
  const vec2 gap=landing-start;
  if(glm::dot(direction,gap)<.38f*glm::length(direction)*glm::length(gap))return;
  if(!dungeon.clear(start.x,start.y,landing.x,landing.y,.10f))return;
  int hits=0;
  float spread=0;
  for(int i=0;i<count;++i){
   const vec2 target=targets[i],gap=target-landing;
   const float squared=glm::dot(gap,gap);
   if(squared>=radiusSquared||!dungeon.clear(landing.x,landing.y,target.x,target.y,.045f))continue;
   ++hits;
   spread+=squared;
  }
  if(hits>bestHits||(hits==bestHits&&spread<bestSpread-.001f)){
   best=landing;bestHits=hits;bestSpread=spread;
  }
 };
 consider(fallback);
 for(int i=0;i<count;++i){
  const vec2 gap=targets[i]-start;
  const float distance=glm::length(gap);
  consider(start+gap*(range/std::max(range,distance)));
 }
 // Sample between individual pieces so the throw can center on a whole pack.
 constexpr float diagonal=.70710678f;
 constexpr vec2 directions[]={{1,0},{diagonal,diagonal},{0,1},{-diagonal,diagonal},
                              {-1,0},{-diagonal,-diagonal},{0,-1},{diagonal,-diagonal}};
 for(const vec2 direction:directions){
  consider(start+direction*(range*.5f));
  consider(start+direction*range);
 }
 return best;
}
static bool throwBomb(vec2 motion){
 if((debt.active&&units[kingSlot].wait>0)||!ranks[Bomb]||g.mode!=1||g.hp<=0||bomb.cooldown>0||pendingBombTime()>0)return false;
 const vec2 start(g.x,g.z);
 const bool directed=glm::dot(motion,motion)>.012f;
 const vec2 aim=directed?glm::normalize(motion):travelDirection;
 vec2 end=start;
 for(int i=1;i<=20;++i){
  auto next=start+aim*(bombThrowRange()*i/20);
  if(!dungeon.clear(start.x,start.y,next.x,next.y,.10f))break;
  end=next;
 }
 bomb={start,aimBomb(start,end,directed?aim:vec2(0)),0,bombPeriod()};
 return true;
}
static void burstCards(vec2 center,vec2 flight){
 constexpr vec2 offsets[]={{1,0},{0,1},{-1,0},{0,-1}};
 const vec2 forward=glm::dot(flight,flight)>.001f?glm::normalize(flight):travelDirection;
 const vec2 side(-forward.y,forward.x);
 for(const auto offset:offsets){
  const vec2 direction=forward*offset.x+side*offset.y;
  const vec2 edge=center+direction*.52f;
  if(!dungeon.clear(center.x,center.y,edge.x,edge.y,.07f))continue;
  auto* shot=std::find_if(shots,shots+P,[](const Shot& s){return s.life<=0;});
  if(shot==shots+P)break;
  *shot={edge.x,edge.y,6.6f*direction.x,6.6f*direction.y,.85f,0.f,0.f,0};
 }
 emitBurst(BurstKind::Fork,center.x,.64f,center.y,forward);
}
static void fireSealRelics(){
 const vec2 center(g.x,g.z);
 if(hasRelic(CounterExitStamp))burstCards(center,travelDirection);
 if(hasRelic(CounterChit)&&ranks[Bomb])bomb.cooldown=pendingBombTime();
 // An unarmed build gets a single automatic shell without consuming a weapon slot.
 // Never replace a live throw or its delayed second detonation.
 if(hasRelic(CounterMortar)&&!ranks[Bomb]&&pendingBombTime()==0){
  bomb={center,aimBomb(center,center,vec2(0)),0,0};
 }
}
static void stepBomb(float dt){
 bomb.cooldown=std::max(0.f,bomb.cooldown-dt);
 if(bomb.age<0)return;
 const float previous=bomb.age;
 bomb.age+=dt;
 if(bomb.age>=bombFuse+bombBlastDuration){bomb.age=-1;return;}
 constexpr float priming=.16f;
 const float radius=bombReach();
 bool counter=false;
 if(previous<priming&&bomb.age>=priming&&(ranks[BellowsBomb]||ranks[PercussionFuse])){
  const bool bellows=ranks[BellowsBomb];
  for(auto& unit:units){
   if(unit.hp<=0||unit.kind==4||(!bellows&&unit.wind<=0))continue;
   const vec2 gap=bomb.target-vec2(unit.x,unit.z);
   const float reach=bellows?radius+.70f:radius;
   const float squared=glm::dot(gap,gap);
   if(squared>=reach*reach||!dungeon.clear(bomb.target.x,bomb.target.y,unit.x,unit.z,.045f))continue;
   if(!bellows){counter=true;break;}
   if(elite(unit)&&unit.kind==2&&(unit.burst>0||unit.wind>0))continue;
   const vec2 pull=gap*(std::min(5.5f/(std::sqrt(squared)+.001f),4.f));
   unit.vx=pull.x;unit.vz=pull.y;unit.stun=std::max(unit.stun,.30f);
  }
  if(bellows)emitBurst(BurstKind::Bellows,bomb.target.x,.22f,bomb.target.y);
  if(counter){bomb.age=bombFuse;bomb.cooldown=std::min(bomb.cooldown,bombPeriod()*.44f);}
 }
 const bool repeat=ranks[Overclock]&&previous<bombFuse+bombRepeatDelay&&bomb.age>=bombFuse+bombRepeatDelay;
 if(!repeat&&(previous>=bombFuse||bomb.age<bombFuse))return;
 if(!repeat){
  const auto intactBefore=battleDamage.broken;
  hitScenery(bomb.target,radius,true);
  if(battleDamage.broken!=intactBefore)performFeat(Renovator);
 }
 int blastCaptures=0;
 int interrupted=0;
 for(auto& unit:units){
  if(unit.hp<=0)continue;
  vec2 gap=vec2(unit.x,unit.z)-bomb.target;
  const float distance=glm::length(gap);
  if(distance>=radius||!dungeon.clear(bomb.target.x,bomb.target.y,unit.x,unit.z,.045f))continue;
  const float strength=1.f-distance/radius;
  const vec2 push=gap/(distance+.001f)*(alternateForm(BombSlot)?-1.f:1.f);
  const int power=repeat?1+ranks[Bomb]:2+ranks[Bomb]+int(strength*3)+(alternateForm(BombSlot)&&strength>.5f?2:0);
  const bool winding=unit.kind!=4&&unit.wind>0;
  damage(unit,power,push.x,push.y,3.8f+4*strength,1.2f+1.5f*strength,counter,false,BombSlot);
  if(winding&&unit.wind<=0)++interrupted;
  if(unit.hp<=0)++blastCaptures;
 }
 if(blastCaptures>=3)performFeat(BlastRadius);
 if(interrupted>=2)performFeat(QuietPlease);
 if(!repeat&&interrupted)rechargeBlastGuard();
 if(interrupted&&classicForm(BombSlot)&&!ridingScooter())castleCooldown*=.5f;
 if(interrupted>=2&&ranks[BlastSpring]&&!ridingScooter())castleCooldown=0;
 if(!repeat&&hasRelic(CounterExitStamp))burstCards(bomb.target,bomb.target-bomb.origin);
 if(!repeat&&classicForm(Hammer)&&echoAt<0){
  echoAt=.32f;echoX=bomb.target.x;echoZ=bomb.target.y;
  emitBurst(BurstKind::Ram,echoX,.20f,echoZ);
 }
 for(int i=0;i<9;++i){
  const float angle=i*2*Pi/9;
  const vec2 direction(cosf(angle),sinf(angle));
  const vec2 point=bomb.target+direction*(.28f+.14f*(i%3));
  emitBurst(BurstKind::Dust,point.x,.12f,point.y,direction);
 }
}
// A single check runs the same upgrade, cooldown and telemetry hooks for
// every fighter. A multi-target skill spends it on the first normal piece.
static void finishCheck(Unit* first,vec2 dir,bool interrupt,vec2 input,int power,float push){
 castleCanCheck=false;++castleChecks;
 castleChain.slots[castleChain.count++]=int(first-units);
 castleImpact={{first->x,first->z},interrupt,castleChain.count};
 if(activeRole()==PieceRole::Rook&&glm::dot(input,input)>.30f){
  // Redirect on impact, leaving room for a second and third distinct contact.
  castleDirection=glm::normalize(input);
  castleCanCheck=castleChain.count<int(castleChain.slots.size());
  castleTime=std::min(castleDuration,castleTime+.085f);
  castleChain.hop=.16f;
 }
 g.inv=std::max(g.inv,castleTime+.10f);
 if(balance::recording)++balance::floor.checks;
 if(hasRelic(RedThread)){g.xp+=2;balance::gainedXp(2);}
 damage(*first,power,dir.x,dir.y,push,1.35f,true);
 if(first->hp>0)first->stun=std::max(first->stun,.82f);
 castleCooldown=std::min(castleCooldown,castlePeriod()*.5f);
 if(castleChain.count>1)castleCooldown=std::min(castleCooldown,castlePeriod()*(castleChain.count==2?.33f:.2f));
 if(classicForm(Hammer)){echoX=first->x;echoZ=first->z;echoAt=.24f;}
 if(ranks[ChargeDie])cool[Hammer]=std::min(cool[Hammer],0.f);
 if(ranks[Counterplay]){
  for(float& wait:cool)wait=std::min(wait,0.f);
  guardTimer=0;bomb.cooldown=pendingBombTime();
 }
 if(hasRelic(CounterBridgeCoil)){
  emitBurst(BurstKind::Royal,first->x,.68f,first->z);
  for(auto& unit:units){
   if(&unit==first||unit.hp<=0||unit.kind==4)continue;
   vec2 spread(unit.x-first->x,unit.z-first->z);float range=glm::length(spread);
   if(range<=.01f||range>2.05f||!dungeon.clear(first->x,first->z,unit.x,unit.z,.03f))continue;
   damage(unit,2,spread.x/range,spread.y/range,3.8f,.55f);
  }
 }
}
#include "piece_combat.hpp"
// One contact per tick. Prefer a live threat when contact circles overlap.
static void checkCharge(vec2 before,vec2 input={}){
 vec2 after(g.x,g.z),path=after-before;float distance=glm::length(path);
 if(!castleCanCheck&&!whiteCastlePending)return;
 const vec2 dir=distance>.0001f?path/distance:castleDirection;
 Unit* first=nullptr;float closest=0;bool interrupt=false;
 for(auto& u:units){
  if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
  const bool checking=castleCanCheck&&u.kind!=4&&castleChain.count<int(castleChain.slots.size())&&!castleChain.contains(int(&u-units));
  const bool threat=u.wind>0||u.burst>0;
  if(!checking&&!whiteCastlePending)continue;
  vec2 offset=vec2(u.x,u.z)-before;
  float along=glm::dot(offset,dir);
  if(along<0)continue;
  const vec2 nearest=before+std::min(along,distance)*dir;
  const float touch=u.kind==4?.88f:.69f;
  if(glm::length(vec2(u.x,u.z)-nearest)>touch||!dungeon.clear(nearest.x,nearest.y,u.x,u.z,.08f))continue;
  whiteCastlePending=false;
  if(checking&&(!first||(threat&&!interrupt)||(threat==interrupt&&along<closest))){
   first=&u;closest=along;interrupt=threat;
  }
 }
 if(first)finishCheck(first,dir,interrupt,input,1,8.4f);
}
#include "arsenal.hpp"
static void attack(int w,float ax,float az){
 const float aimLength=std::hypot(ax,az);
 if(aimLength<.05f){ax=sinf(g.heading);az=cosf(g.heading);}
 else {ax/=aimLength;az/=aimLength;}
 int lv=weaponRank(w);g.weapon=w;g.dirX=ax;g.dirZ=az;g.phase=w==RivetSlot?rivetFireTime-rivetWindup:0.f;g.serial++;g.heading=atan2f(ax,az);
 if(w==SpoolSlot)castSpool();
 if(w==Cards){
  const int count=classicForm(Cards)?7:lv>=3?5:3;
  const float spread=ranks[StraightFlush]?.085f:.20f;
  const auto wing=bankWing(count,spread);
  for(int j=0;j<count;++j){
   auto* shot=std::find_if(shots,shots+P,[](const Shot& s){return s.life<=0;});
   if(shot==shots+P)break;
   const float angle=g.heading+(j==wing.card?wing.spread:(j-count/2)*spread);
   uint64_t flags=bankShotUnlocked()?bankReady:0;
   if(j==wing.card)flags|=arcGuide;
   if(j==count/2&&ranks[SplitDeck])flags|=forkReady|(ranks[SplitDeck]>1?doubleFork:0);
   *shot={g.x,g.z,6.6f*sinf(angle),6.6f*cosf(angle),1.8f,1.f+(lv/2),float(ranks[Piercing]+ranks[StraightFlush]),flags};
  }
 }
}
static float rivetReach(){return 5.85f+1.5f*ranks[PneumaticBolt];}
static bool rivetAvailable(const Unit& target){
 return target.hp>0&&(target.kind!=4||!court.hollowKnight()||target.y<=.45f);
}
static void fireRivet(){
 int limit=(ranks[BoredBarrel]||alternateForm(RivetSlot))?3:1;
 vec2 origin(g.x,g.z),direction(g.dirX,g.dirZ);
 float reach=rivetReach(),closest=reach*reach;
 // Reacquire from the current position when the piston releases.
 for(const auto& unit:units){
  if(!rivetAvailable(unit))continue;
  vec2 offset=vec2(unit.x,unit.z)-origin;
  float distance=glm::dot(offset,offset);
  if(distance>=closest||distance<.0001f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.045f))continue;
  closest=distance;direction=offset/std::sqrt(distance);
 }
 g.dirX=direction.x;g.dirZ=direction.y;g.heading=atan2f(g.dirX,g.dirZ);
 auto clearTo=[&](float distance){
  vec2 end=origin+distance*direction;
  return dungeon.clear(origin.x,origin.y,end.x,end.y,.045f);
 };
 if(!clearTo(reach)){
  float wall=reach;reach=0;
  for(int i=0;i<8;i++){
   float mid=(reach+wall)*.5f;
   if(clearTo(mid))reach=mid;else wall=mid;
  }
 }
 int targets[3]={-1,-1,-1};
 float ranges[3]={reach,reach,reach};
 for(int i=0;i<N;++i){
  auto& unit=units[i];
  if(!rivetAvailable(unit))continue;
  vec2 offset=vec2(unit.x,unit.z)-origin;
  float along=glm::dot(offset,direction),across=offset.x*direction.y-offset.y*direction.x;
  if(along<0||std::abs(across)>.35f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.045f))continue;
  for(int j=0;j<limit;++j)if(along<ranges[j]){
   for(int k=limit-1;k>j;--k){ranges[k]=ranges[k-1];targets[k]=targets[k-1];}
   ranges[j]=along;targets[j]=i;break;
  }
 }
 rivetShot={origin,origin+reach*direction,{},unsigned(g.serial),0};
 int pierced=0;
 for(int j=0;j<limit&&targets[j]>=0;++j){
  auto& unit=units[targets[j]];
  const float before=unit.hp;
  rivetShot.hits[rivetShot.count++]={unit.x,unit.z};
  const bool breach=j==0&&classicForm(RivetSlot)&&unit.kind!=4&&(unit.wind>0||unit.burst>0);
  damage(unit,2+ranks[RivetGun]+3*ranks[PneumaticBolt]+(alternateForm(RivetSlot)?j:-j),g.dirX,g.dirZ,
         ranks[PneumaticBolt]?5.4f:3.3f,.35f,breach,false,RivetSlot);
  if(unit.hp<before){
   if(++pierced==3)performFeat(ThreeDeep);
   if(ranges[j]>=5.f&&unit.hp<=0)performFeat(LongShot);
  }
  if(breach&&unit.hp>0)unit.stun=std::max(unit.stun,.89f);
  if(ranks[PneumaticBolt]&&pinAtWall(unit,{g.dirX,g.dirZ},true))performFeat(Pinboard);
 }
 if(rivetShot.count==limit)rivetShot.end=origin+ranges[limit-1]*direction;
}
static void stepCards(float dt){
 if(std::none_of(shots,shots+P,[](const Shot& card){return card.life>0;}))return;
 uint64_t alive=0;
 for(int i=0;i<N;++i)if(units[i].hp>0)alive|=uint64_t{1}<<i;
 for(auto& card:shots){
  if(card.life<=0)continue;
  float x=card.x+card.vx*dt,z=card.z+card.vz*dt;
  float before=card.bounces;
  if(!dungeon.fits(x,card.z,.07f)){card.vx=-card.vx;--card.bounces;x=card.x;}
  if(!dungeon.fits(x,z,.07f)){card.vz=-card.vz;--card.bounces;z=card.z;}
  card.x=x;card.z=z;card.life-=dt;
  if(card.bounces<0||card.life<=0){card.life=0;continue;}
  if(card.bounces<before){
   const uint64_t flags=card.touched;
   if(alternateForm(Cards)&&!(flags&banked)){
    const vec2 gap=vec2(g.x-x,g.z-z);
    if(glm::length(gap)>.05f){
     const vec2 back=gap*(8.f/glm::length(gap));
     card.vx=back.x;card.vz=back.y;card.life=1.5f;
     card.touched=banked|(flags&(cardCredits|secondaryCard));
     emitBurst(BurstKind::Fork,x,.67f,z,gap);
    }
   }else if(flags&bankReady)card.touched=banked|(flags&cardCredits);
   card.touched&=~(forkReady|doubleFork|arcGuide);
   if(flags&arcGuide)guideBank(card);
   if(flags&forkReady){
    // Only the centre card branches. Its children inherit its remaining flight
    // and contact history; the fixed pool caps simultaneous projectiles.
    const int count=flags&doubleFork?4:2;
    for(int child=0;child<count;++child){
     auto* free=std::find_if(shots,shots+P,[](const Shot& s){return s.life<=0;});
     if(free==shots+P)break;
     *free=card;free->touched&=~cardCredits;
     const float angle=(child%2?1.f:-1.f)*(child<2?.36f:.69f);
     free->vx=card.vx*cosf(angle)-card.vz*sinf(angle);
     free->vz=card.vx*sinf(angle)+card.vz*cosf(angle);
    }
    emitBurst(BurstKind::Fork,x,.67f,z,{card.vx/6.6f,card.vz/6.6f});
   }
  }
  for(uint64_t candidates=alive&~card.touched;candidates;candidates&=candidates-1){
   int j=__builtin_ctzll(candidates);
   auto& unit=units[j];
   if(unit.hp<=0)continue;
   uint64_t bit=uint64_t{1}<<j;
   float dx=unit.x-x,dz=unit.z-z;
   if(dx*dx+dz*dz>=.24f)continue;
   float hpBefore=unit.hp;
   int power=1+int(g.levels[Cards])/3+int((card.touched&banked)!=0);
   damage(unit,power,card.vx/6.6f,card.vz/6.6f,2.2f,0,false,false,Cards,!(card.touched&secondaryCard));
   if(unit.hp<=0){
    alive&=~bit;
    if(card.touched&banked)performFeat(BankJob);
    if(card.touched&secondaryCard)performFeat(PartingGift);
   }
   if(unit.hp<hpBefore)creditCardHit(card,j);
   ++cardStrikes;
   card.touched|=bit;if(card.pierce--<=0)card.life=0;break;
  }
 }
}
#include "passant.hpp"
#include "miracles.hpp"
static void advanceHammerWave(float dt){
 auto& wave=hammerWave;
 if(wave.age>=HammerWave::duration)return;
 const float previous=wave.radius();
 wave.age=std::min(HammerWave::duration,wave.age+dt);
 const float front=wave.radius();
 for(int i=0;i<N;++i){
  auto& u=units[i];
  const uint64_t bit=uint64_t(1)<<i;
  if(u.hp<=0||(wave.touched&bit))continue;
  const vec2 gap=vec2(u.x,u.z)-wave.center;
  const float distance=glm::length(gap);
  if(distance>front||distance+.35f<previous||
     !dungeon.clear(wave.center.x,wave.center.y,u.x,u.z,.04f))continue;
  wave.touched|=bit;
  const vec2 out=distance>.001f?gap/distance:vec2(g.dirX,g.dirZ);
  const float force=1.f-distance/HammerWave::reach;
  damage(u,1,out.x,out.y,3.8f+3.1f*force,1.45f+1.3f*force,false,false,Hammer);
 }
}
static void prepareFighter(float dt){
 advanceHammerWave(dt);
 stepCuts(dt);stepMiracles(dt);
 if(recoil>.02f){move(g.x,g.z,-g.dirX*recoil*dt,-g.dirZ*recoil*dt,.35f);recoil*=1.f/(1+dt*13.f);}
 guardTimer=std::max(0.f,guardTimer-dt);
 if(echoAt>=0&&(echoAt-=dt)<0){
  for(auto &e:units)if(e.hp>0){
   float dx=e.x-echoX,dz=e.z-echoZ,d=sqrtf_(dx*dx+dz*dz)+.0001f;
   if(d<echoRadius(ranks[Aftershock])&&dungeon.clear(echoX,echoZ,e.x,e.z,.03f))damage(e,std::max(1,ranks[Aftershock]),dx/d,dz/d,3.8f,0,false,false,Hammer);
  }
 }
}
static void fireDeadbolt(){
 for(auto& unit:units){
  if(unit.hp<=0||unit.kind==4)continue;
  const vec2 gap(unit.x-g.x,unit.z-g.z);
  const float distanceSquared=glm::dot(gap,gap);
  if(distanceSquared>1.85f*1.85f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.045f))continue;
  const vec2 direction=distanceSquared>.001f?gap/std::sqrt(distanceSquared):castleDirection;
  damage(unit,2,direction.x,direction.y,4.4f,1.05f,true);
 }
 emitBurst(BurstKind::Check,g.x,.25f,g.z,castleDirection);
}
// Resolve on the simulation tick, never on a camera or movement prediction.
// A roll can clip several targets. The poke commits to one visible target.
static void strikeFlourish(){
 const int swing=knightHop.streak>=3?flourishSwing(knightHop.spin):0;
 if(swing!=knightHop.activeSwing){
  knightHop.activeSwing=swing;knightHop.trickHits=0;
 }
 const bool poke=swing==pokeSwing;
 if(!swing||(poke&&knightHop.trickHits))return;
 int closest=-1;
 float range2=poke?2.45f*2.45f:1.50f*1.50f;
 for(int i=0;i<N;++i){
  auto& u=units[i];
  if(u.hp<=0||(knightHop.trickHits&(1ull<<i)))continue;
  if(u.kind==4&&(u.wait>0||(court.hollowKnight()&&u.y>.45f)))continue;
  const vec2 gap(u.x-g.x,u.z-g.z);
  const float d2=glm::dot(gap,gap);
  if(d2>=range2||!dungeon.clear(g.x,g.z,u.x,u.z,.04f))continue;
  if(poke){closest=i;range2=d2;continue;}
  knightHop.trickHits|=1ull<<i;
  // Light contact doesn't pin the enemy in a perpetual stun.
  damage(u,1,0,0,0,0,false,true);
  if(u.hp>0)emitBurst(BurstKind::Steel,u.x,u.y+.68f,u.z);
 }
 if(closest<0)return;
 auto& u=units[closest];
 knightHop.trickHits|=1ull<<closest;
 knightHop.pokeContact={u.x,u.y+.68f,u.z};knightHop.pokeAge=0;
 const vec2 dir=range2>.001f?vec2(u.x-g.x,u.z-g.z)/std::sqrt(range2):castleDirection;
 emitBurst(BurstKind::PassSlash,u.x,u.y+.68f,u.z,dir);
 damage(u,8,dir.x,dir.y,4.6f,1.4f);
}
static void moveFighter(float dt,float mx,float mz){
 if(ridingScooter()){pieceMove.rush={};stepScooter(dt,mx);}
 else{
  const bool knight=activeRole()==PieceRole::Knight;
  if(knight&&knightHop.queued&&knightHop.air==0)launchCastle({mx,mz});
  const float dashBefore=castleTime;
  const bool scooping=activeRole()==PieceRole::Fishguy&&dashBefore>0;
  vec2 beforeCastle(g.x,g.z);bool castling=castleTime>0;
  bool crossed=castleChain.crossed;
  const bool blinking=pieceMove.blink,orbiting=pieceMove.orbitLeft>0;
  stepCastle(dt,mx,mz);
  travelFighter(g.x,g.z,walkVelocity,{mx,mz},ranks[Boots],dt,activeRole(),knightHop,pieceMove,castleTime,ranks[IllegalMove]!=0,castleChain.crossed);
  if(knight&&knightHop.step(dt,vec2(g.x,g.z)-beforeCastle,{mx,mz})){
   emitBurst(BurstKind::Dust,g.x,.04f,g.z);
   if(knightHop.charged){
    for(auto& u:units){
     if(u.hp<=0||u.kind==4||glm::distance(vec2(u.x,u.z),vec2(g.x,g.z))>1.32f)continue;
     if(dungeon.clear(g.x,g.z,u.x,u.z,.06f))u.stun=std::max(u.stun,.62f);
    }
   }
  }
  if(castling){
   if(!crossed&&castleChain.crossed){
    breachImpact(beforeCastle);
    beforeCastle={g.x,g.z};
   }
   if(ranks[EnPassant])markPass(beforeCastle);
   if(activeRole()==PieceRole::Pawn){
    if(castleTime<=0)releaseParry();
   }else if(activeRole()==PieceRole::Bishop){
    if(blinking)cutBlink(beforeCastle);
   }else if(scooping)strikeScoop(dashBefore);
   else if(activeRole()!=PieceRole::Queen)checkCharge(beforeCastle,{mx,mz});
  }
  if(activeRole()==PieceRole::Queen&&pieceMove.orbitLeft>0)strikeOrbit();
  if(pieceMove.rush.pending&&(!knight||knightHop.air<=0)&&(!scooping||PieceMove::scoopPhase(castleTime)>=.47f)&&
     (activeRole()!=PieceRole::Pawn||castleTime<=0))fireCrownRush();
  if(castling&&castleTime<=0&&hasRelic(CounterDeadbolt))fireDeadbolt();
  if((castling||orbiting)&&castleTime<=0&&pieceMove.orbitLeft<=0){
   castleCanCheck=false;
   settleWhiteCastle();
   if(g.hp<=0)return;
  }
  if(knight&&g.hp>0)strikeFlourish();
  const vec2 facing=knight&&knightHop.sliding()?walkVelocity:vec2(mx,mz);
  if(scooping)g.heading=atan2f(castleDirection.x,castleDirection.y);
  else if(g.phase>.6f&&facing!=vec2(0))g.heading=atan2f(facing.x,facing.y);
 }
}
static float arcReach(){return 4.55f+.35f*ranks[ArcLance];}
static constexpr float arcPulseInterval=.20f;
static bool arcCanReach(int slot){
 const auto& target=units[slot];
 if(target.hp<=0||(target.kind==4&&(target.wait>0||(court.hollowKnight()&&target.y>.45f))))return false;
 const vec2 gap(target.x-g.x,target.z-g.z);
 return glm::dot(gap,gap)<arcReach()*arcReach()&&dungeon.clear(g.x,g.z,target.x,target.z,.04f);
}
static bool arcLocked(){
 return ranks[ArcLance]&&g.hp>0&&castleTime<=0&&arcTarget>=0&&arcTarget<N&&arcCanReach(arcTarget);
}
static int arcDanger(const Unit& unit){
 if(unit.kind==4)return 7;
 if(elite(unit))return unit.kind==1?6:5;
 if(unit.kind==1&&unit.phase<0)return 4;
 if(unit.burst>0||unit.wind>0)return 3;
 return unit.kind==2?2:unit.kind==0?0:1;
}
static int pickArcTarget(){
 int best=arcLocked()?arcTarget:-1;
 int priority=best<0?-1:arcDanger(units[best]);
 float nearest=100;
 for(int i=0;i<N;++i){
  if(units[i].hp<=0)continue;
  const int danger=arcDanger(units[i]);
  if(danger<priority||(danger==priority&&best==arcTarget))continue;
  const float distance=std::hypot(units[i].x-g.x,units[i].z-g.z);
  if((danger==priority&&distance>=nearest)||!arcCanReach(i))continue;
  best=i;priority=danger;nearest=distance;
 }
 return best;
}
static int arcNeighbor(){
 const bool crosswire=classicForm(ArcSlot)&&arcAge>=1.f&&int(arcAge/arcPulseInterval)%5==0;
 if((!ranks[ArcBridge]&&!crosswire)||arcTarget<0||arcTarget>=N)return -1;
 const auto& source=units[arcTarget];
 float range=crosswire&&ranks[ArcBridge]?2.45f:1.65f;
 int neighbor=-1;
 for(int i=0;i<N;++i){
  if(i==arcTarget||units[i].hp<=0)continue;
  const auto& target=units[i];
  float distance=std::hypot(target.x-source.x,target.z-source.z);
  if(distance>=range||!dungeon.clear(source.x,source.z,target.x,target.z,.04f))continue;
  range=distance;neighbor=i;
 }
 return neighbor;
}
static void stepArc(float dt){
 if(g.hp<=0||castleTime>0){arcTarget=-1;arcAge=0;return;}
 const int chosen=pickArcTarget();
 if(chosen!=arcTarget){arcTarget=chosen;arcAge=0;}
 if(arcTarget<0)return;
 auto& target=units[arcTarget];
 const float previous=arcAge;
 arcAge+=dt;
 const int pulse=int(arcAge/arcPulseInterval);
 if(pulse<=int(previous/arcPulseInterval))return;
 const vec2 aim(target.x-g.x,target.z-g.z);
 const vec2 heading=aim/(glm::length(aim)+.001f);
 const int neighbor=arcNeighbor();
 const bool interrupt=ranks[ArcFocus]&&pulse%5==0&&target.kind!=4&&(target.wind>0||target.burst>0);
 const int power=1+int(ranks[ArcFocus]&&pulse%5==0)+int(ranks[Overclock]&&pulse%2==0)+int(alternateForm(ArcSlot)&&arcAge>=.8f);
 damage(target,power,heading.x,heading.y,0,0,interrupt,!interrupt,ArcSlot);
 if(interrupt)performFeat(CutPower);
 if(interrupt)emitBurst(BurstKind::ShortCircuit,target.x,.68f,target.z,heading);
 if(neighbor>=0&&units[neighbor].hp>0){
  damage(units[neighbor],1,heading.x,heading.y,0,0,false,true,ArcSlot);
  if(units[neighbor].hp<=0)performFeat(JumpStart);
 }
 if(arcAge>10.f)arcAge-=8.f;
}
static void stepDrivenPiece(float dt){
 if(driven.slot<0)return;
 auto& body=units[driven.slot];
 driven.life-=dt;
 const vec2 velocity(body.vx,body.vz);
 const float speed=glm::length(velocity);
 if(driven.life<=0||speed<1.f||(body.hp<=0&&body.dead<=0)){driven={};return;}
 const vec2 origin(body.x,body.z),direction=velocity/speed;
 const float travel=dt*speed;
 float closest=travel+.55f;
 Unit* next=nullptr;
 for(auto& unit:units){
  if(&unit==&body||unit.hp<=0)continue;
  const vec2 gap=vec2(unit.x,unit.z)-origin;
  const float along=glm::dot(gap,direction);
  if(along<0||along>=closest||std::abs(gap.x*direction.y-gap.y*direction.x)>.50f)continue;
  if(!dungeon.clear(body.x,body.z,unit.x,unit.z,.10f))continue;
  closest=along;next=&unit;
 }
 const vec2 end=origin+velocity*dt;
 if(!next&&dungeon.fits(end.x,end.y,.28f))return;
 driven={};
 if(next){
  const float before=next->hp;
  damage(*next,3+int(g.levels[Hammer])/2,direction.x,direction.y,4.2f,1.3f,false,false,Hammer);
  if(next->hp<before)performFeat(Cannonball);
 }
 else if(body.hp>0)damage(body,2,0,0,0,0,false,false,Hammer);
 body.vx*=.20f;body.vz*=.20f;
 emitBurst(BurstKind::Ram,next?next->x:body.x,.62f,next?next->z:body.z,direction);
}

static bool strikeMelee(float nearest){
 const bool hammer=g.weapon==Hammer;
 const int level=int(g.levels[hammer?Hammer:Chair]);
 const vec2 front(g.dirX,g.dirZ);
 const bool drive=hammer&&ranks[PileDriver],fold=!hammer&&ranks[Counterweight];
 const float reach=(hammer?2.85f:2.60f)+.09f*level+.26f*(!hammer&&ranks[WideSweep]>1);
 const float rearReach=!hammer&&classicForm(Chair)?1.65f:.43f;
 const float cone=drive?.68f:hammer?.27f:fold?-.20f:ranks[WideSweep]?-1.01f:-.42f;
 float first=reach;
 Unit* primary=nullptr;
 int swept=0;
 bool hit=false;
 int captures=0;
 const Unit* struck=nullptr;
 uint64_t hammerHits=0;
 float focusDistance=reach;
 auto noteHammer=[&](const Unit& unit,float before,float distance){
  if(unit.hp>=before)return;
  hammerHits|=uint64_t(1)<<(&unit-units);
  if(unit.hp<=0){
   if(++captures==3)performFeat(HammerTriple);
   if(unit.kind==4&&!debt.active)performFeat(RoyalGavel);
  }
  // Focus the stamp on a capture even in a mixed sweep. Among
  // equally important contacts, anchor the ink on the nearest struck piece.
  if(struck&&(struck->hp<=0)!=(unit.hp<=0)){
   if(struck->hp<=0)return;
  }else if(distance>=focusDistance)return;
  struck=&unit;focusDistance=distance;
 };
 for(auto& unit:units){
  if(unit.hp<=0)continue;
  const vec2 gap(unit.x-g.x,unit.z-g.z);
  const float distance=glm::length(gap);
  if(distance>=reach||(distance>rearReach&&glm::dot(gap,front)<cone*distance)||!dungeon.clear(g.x,g.z,unit.x,unit.z,.03f))continue;
  if(drive){if(distance<first){first=distance;primary=&unit;}continue;}
  vec2 shove=distance>.001f?gap/distance:front;
  if(fold){
   // Fold both wings onto a point ahead of the rook. A follow-up lance,
   // drilled rivet or straight flush can now work down the same file.
   const vec2 lane=front*3.0f-gap;
   shove=lane/(glm::length(lane)+.001f);
  }
  const int power=(hammer?2:1)+level/2+int(fold);
  const float lift=hammer&&distance<nearest+.52f?clamp(4.3f-.53f*distance,2.1f,3.35f):(!hammer&&alternateForm(Chair)?3.65f:0);
  const float before=unit.hp;
  const bool alreadyStunned=unit.stun>0;
  damage(unit,power,shove.x,shove.y,(hammer?7.8f:fold?7.f:4.7f)*(1.15f-.12f*distance),lift,false,false,hammer?Hammer:Chair);
  if(hammer)noteHammer(unit,before,distance);
  else if(unit.hp<before){
   pinChairShove(unit,shove,alreadyStunned);
   if(++swept==4)performFeat(SeatingPlan);
   if(unit.hp<=0&&glm::dot(gap,front)<0)performFeat(BlindSide);
   if(unit.hp<=0&&elite(unit))performFeat(FrontRow);
  }
  hit=true;
 }
 if(primary){
  const bool braced=elite(*primary)&&primary->kind==2&&(primary->wind>0||primary->burst>0);
  const float before=primary->hp;
  damage(*primary,3+level/2,front.x,front.y,10.8f,3.15f,false,false,Hammer);
  noteHammer(*primary,before,first);
  if(primary->kind!=4&&(!braced||primary->hp<=0))driven={int(primary-units),.42f};
  hit=true;
 }
 if(struck){
  if((activeRole()==PieceRole::Knight&&knightHop.air>0)||(alternateForm(Hammer)&&captures))
   hammerWave={{struck->x,struck->z},0,hammerHits};
  hitScenery({struck->x,struck->z},1.42f,false);
  const vec3 point(struck->x,struck->y+(struck->kind==4?.90f:.62f),struck->z);
  const bool finish=captures>=2||(struck->hp<=0&&(elite(*struck)||struck->kind==4));
  hammerContact[guestFighterActive]={point,front,0,++nextHammerContact,struck->hp<=0,true,finish};
 }
 if(swept>=2&&classicForm(Chair)&&g.levels[Cards]>0)burstCards({g.x,g.z},front);
 if(hit&&fold)emitBurst(BurstKind::Fold,g.x+front.x,.72f,g.z+front.y,front);
 return hit;
}

static float autoWeaponRange(int slot){
 if(slot==SpoolSlot)return spoolReach();
 if(slot==Cards)return 6.8f;
 if(slot==RivetSlot)return rivetReach();
 return (slot==Chair?2.45f:2.5f)+.09f*weaponRank(slot);
}
static void stepFighterWeapons(float dt,float nearest,float ax,float az){
 float previous=g.phase;g.phase+=dt;
 float recharge=hasRelic(CounterEscapement)&&2*g.hp<=court.maxHP()?1.28f:1.f;
 if(whiteDeal==WhiteDeal::OpenSeason)recharge*=1.5f;
 for(float &v:cool)v-=dt*recharge;
 if(g.weapon==SpoolSlot&&g.serial>0&&previous<spoolCatch)stepSpool(previous,g.phase);

 // Odd serials may spend one early repeat. The repeat advances the serial,
 // so neither damage nor captures can recursively schedule further swings.
 const bool repeat=ranks[Overclock]&&g.weapon<ArcSlot&&std::fmod(g.serial,2.f)==1.f&&
      g.phase>(g.weapon==SpoolSlot?spoolCatch:.34f)&&nearest<autoWeaponRange(int(g.weapon));
 if(repeat||g.phase>.67f){
  int best=repeat?int(g.weapon):-1;
  if(!repeat){
   for(int w=0;w<ArcSlot;++w){
    if(weaponRank(w)>0&&cool[w]<=0&&nearest<autoWeaponRange(w)&&(best<0||cool[w]<cool[best]))best=w;
   }
  }
  if(best>=0){
   attack(best,ax,az);
   constexpr float periods[]={1.62f,1.20f,1.f,1.52f,1.18f};
   cool[best]=springPeriod(periods[best]+(best==RivetSlot?.24f*ranks[PneumaticBolt]:0.f)-.095f*weaponRank(best),hasRelic(ClockSpring)?.82f:1.f,ranks[Spring]);
  }
 }
 if(previous<.23f&&g.phase>=.23f&&g.weapon<2&&strikeMelee(nearest)){
  const bool hammer=g.weapon==Hammer;
  if(hammer&&ranks[Aftershock]){
   echoAt=.38f;echoX=g.x+g.dirX*1.65f;echoZ=g.z+g.dirZ*1.65f;
   if(!dungeon.fits(echoX,echoZ,.04f)){echoX=g.x;echoZ=g.z;}
  }
  recoil=hammer?2.9f:.85f;g.swing++;g.freeze=castleTime>0||knightHop.air>0?0.f:hammer?.085f:.035f;
 }
 if(g.weapon==RivetSlot&&g.serial>0&&previous<rivetFireTime&&g.phase>=rivetFireTime)fireRivet();
 stepCards(dt);
}
static void attackNearest(float dt){
 float nearest=100,ax=0,az=-1;
 for(const auto& unit:units){
  if(unit.hp<=0)continue;
  float dx=unit.x-g.x,dz=unit.z-g.z,d=std::hypot(dx,dz)+.0001f;
  if(d<8&&d<nearest&&dungeon.clear(unit.x,unit.z,g.x,g.z,.09f)){
   nearest=d;ax=dx/d;az=dz/d;
  }
 }
 stepFighterWeapons(dt,nearest,ax,az);
}
static void tickCollection(float dt,float mx,float mz){
 auto& boss=units[kingSlot];
 if(boss.wait>0){boss.wait=std::max(0.f,boss.wait-dt);return;}
 if(boss.hp<=0){
  if(whiteCastlePending){
   stepCastle(dt,mx,mz);
   settleWhiteCastle();
   if(g.hp<=0)return;
  }
  const float before=boss.dead;
  boss.dead-=dt;
  if(before>kwietekWinTime-.44f&&boss.dead<=kwietekWinTime-.44f)
   emitBurst(BurstKind::Dust,boss.x,.08f,boss.z);
  if(boss.dead<=0)advanceFloor();
  return;
 }
 g.clock+=dt;g.inv=std::max(0.f,g.inv-dt);
 boss.vy=std::max(0.f,boss.vy-dt);
 prepareFighter(dt);
 if(g.freeze<=0){
  moveFighter(dt,mx,mz);
  if(g.hp<=0)return;
  attackNearest(dt);
 }else{
  g.freeze=std::max(0.f,g.freeze-dt);
  stepCards(dt);
 }
 stepBomb(dt);
 if(ranks[ArcLance])stepArc(dt);
 if(boss.hp<=0)return;
 const vec2 origin(boss.x,boss.z),player(g.x,g.z);
 const vec2 delta=player-origin;
 const float distance=glm::length(delta);
 boss.wind-=dt;
 if(boss.burst<=0){
  if(boss.wind>kwietekTell)return;
  if(boss.wind>0){
   if(boss.wind>kwietekAimLock&&distance>.001f){
    boss.ax=delta.x/distance;boss.az=delta.y/distance;
    boss.heading=atan2f(boss.ax,boss.az);
   }
   return;
  }
  boss.burst=boss.hp<boss.maxHp*.5f?5:4;
 }else if(boss.wind>0)return;
 const vec2 aim(boss.ax,boss.az);
 if(glm::dot(delta,aim)>0&&std::abs(delta.x*aim.y-delta.y*aim.x)<.31f&&
    dungeon.clear(origin.x,origin.y,player.x,player.y,.02f)){
  const float before=g.hp;
  hurtRook(boss.x,boss.z,2,4,false,balance::KwietekEnemy);
  if(g.hp<before)g.inv=.11f;
 }
 boss.vy=.056f;
 if(--boss.burst>0)boss.wind=kwietekCadence;
 else{
  boss.phase=float((int(boss.phase)+1)%kwietekBurstsPerReload);
  boss.wind=boss.phase==0?kwietekReload:kwietekBurstGap;
 }
}
static bool variantHits(const Unit& unit,vec2 player){
 const vec2 origin(unit.x,unit.z),marker(unit.ax,unit.az);
 const vec2 gap=player-(unit.kind==MortarKind?marker:origin);
 const float distance=glm::length(gap);
 if(unit.kind==SweeperKind&&(distance>sweeperReach||glm::dot(marker,gap)<distance*cosf(sweeperHalfArc)))return false;
 if(unit.kind==MortarKind&&distance>mortarRadius)return false;
 if(unit.kind==BellKind&&distance>bellRadius)return false;
 const vec2 source=unit.kind==MortarKind?marker:origin;
 return dungeon.clear(source.x,source.y,player.x,player.y,.06f);
}
static void stepVariant(Unit& unit,float dt,vec2 player,vec2 route,float distance,bool sight){
 const auto& attack=variantAttack(int(unit.kind));
 const vec2 origin(unit.x,unit.z);
 unit.wait-=dt;
 unit.phase+=dt;
 if(unit.wind<=0&&unit.burst<=0&&unit.wait<=0&&sight&&
    distance>=attack.minRange&&distance<=attack.maxRange){
  const vec2 aim=(player-origin)/std::max(.01f,distance);
  const vec2 mark=unit.kind==MortarKind?player:aim;
  unit.ax=mark.x;unit.az=mark.y;unit.heading=atan2f(aim.x,aim.y);
  unit.wind=attack.wind;unit.wait=attack.wind+attack.flash+attack.recovery;
 }
 if(unit.wind>0){
  unit.vx=unit.vz=0;
  unit.wind-=dt;
  if(unit.wind>0)return;
  unit.burst=attack.flash;
  if(unit.kind==MortarKind)emitBurst(BurstKind::MortarImpact,unit.ax,.07f,unit.az);
  else if(unit.kind==BellKind)emitBurst(BurstKind::BellRelease,unit.x,.40f,unit.z);
  else emitBurst(BurstKind::SweepRelease,unit.x+.54f*unit.ax,.52f,unit.z+.54f*unit.az,{unit.ax,unit.az});
  const int power=court.floor<=3&&runDifficulty<2?1:2;
  if(g.hp>0&&variantHits(unit,{g.x,g.z}))
   hurtRook(unit.x,unit.z,power,legacyEnemyKind(unit.kind),false,enemyStat(unit));
  if(coopActive&&guestRook.hp>0&&variantHits(unit,partnerPosition()))
   hurtPartner(unit.x,unit.z,power,legacyEnemyKind(unit.kind),enemyStat(unit));
  return;
 }
 if(unit.burst>0){unit.burst-=dt;return;}
 vec2 direction=route-origin;
 direction/=std::max(.01f,glm::length(direction));
 // Position before committing. Once a mark appears its geometry stays fixed.
 if(sight&&court.floor>=3&&distance<4.8f){
  const vec2 side(-direction.y,direction.x);
  const float flank=int(unit.maxHp+unit.phase*.25f)%2?1.f:-1.f;
  if(unit.kind==SweeperKind&&distance>attack.maxRange)direction=direction*.82f+side*(flank*.54f);
  if(unit.kind==BellKind&&unit.wait>.35f&&distance<1.6f)direction=side*flank;
  if(!dungeon.fits(unit.x+direction.x*.48f,unit.z+direction.y*.48f,.28f))
   direction=(route-origin)/std::max(.01f,glm::length(route-origin));
 }
 if(sight&&unit.kind==MortarKind){
  if(distance<attack.minRange+.5f)direction=-direction;
  else if(distance<attack.maxRange-.5f)direction=vec2(-direction.y,direction.x)*.55f;
 }
 for(const auto& other:units){
  if(&other==&unit||other.hp<=0)continue;
  const vec2 gap=origin-vec2(other.x,other.z);
  const float length=glm::length(gap);
  if(length>.005f&&length<.70f)direction+=gap*((.70f-length)*1.8f/length);
 }
 const vec2 velocity=glm::mix(vec2(unit.vx,unit.vz),direction*attack.speed,std::min(1.f,dt*6.f));
 unit.vx=velocity.x;unit.vz=velocity.y;
 if(glm::dot(velocity,velocity)>.02f)unit.heading=atan2f(unit.vx,unit.vz);
}
// A hopper crosses the intervening squares harmlessly. Keep its destination
// fixed even as the rook moves, and resolve the mark exactly once on landing.
static void stepLeap(Unit& u,float dt){
 const float duration=enemyBurst(3,false,false);
 const float step=std::min(dt,u.burst);
 const float distance=hopperReach*step/duration;
 move(u.x,u.z,u.ax*distance,u.az*distance,.28f);
 u.burst=std::max(0.f,u.burst-dt);
 const float progress=1.f-u.burst/duration;
 u.heading=atan2f(u.ax,u.az);
 u.y=3.12f*progress*(1.f-progress);u.vy=0;
 u.vx=u.vz=0;
 if(u.burst>0)return;
 u.dust=.52f;u.stun=.38f;strikeFloor({u.x,u.z},.83f);
 auto inside=[&](vec2 p){
  return glm::length(p-vec2(u.x,u.z))<=hopperRadius&&dungeon.clear(u.x,u.z,p.x,p.y,.06f);
 };
 if(g.hp>0&&inside({g.x,g.z}))hurtRook(u.x,u.z,2,3,false,enemyStat(u));
 if(coopActive&&guestRook.hp>0&&inside(partnerPosition()))hurtPartner(u.x,u.z,2,3,enemyStat(u));
}

#include "formation.hpp"
#include "tactics.hpp"
// Keep the replay within a room of its owner. A recording takes credit as
// a companion, so it cannot unlock a form for a weapon the player didn't fire.
static void stepRecordingAlly(float dt){
 auto& a=consequences;
 if(!a.ally)return;
 a.flash=std::max(0.f,a.flash-dt);
 a.cooldown=std::max(0.f,a.cooldown-dt);
 const vec2 player(g.x,g.z);
 const float reach=recordingRange();
 const bool clear=dungeon.clear(a.at.x,a.at.y,g.x,g.z,.24f);
 vec2 dest=clear?player:Dungeon::next(a.at.x,a.at.y,fighterDistance());
 if(clear){
  const vec2 heel=player+vec2(-cosf(g.heading),sinf(g.heading))*1.12f;
  if(dungeon.clear(a.at.x,a.at.y,heel.x,heel.y,.24f))dest=heel;
 }
 Unit* target=nullptr;
 float best=std::max(4.f,reach);
 if(clear&&glm::distance(a.at,player)<4.5f)for(auto& u:units){
  if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
  const float d=glm::distance(a.at,vec2(u.x,u.z));
  if(d<best&&dungeon.clear(a.at.x,a.at.y,u.x,u.z,.12f)){
   best=d;target=&u;
  }
 }
 if(target){
  const vec2 to(target->x,target->z);
  a.heading=atan2f(to.x-a.at.x,to.y-a.at.y);
  if(best>reach)dest=to;
  else if(a.cooldown==0){
   const vec2 aim=(to-a.at)/std::max(.01f,best);
   a.hit=to;a.flash=.21f;
   const int rank=night.tape.rank[weaponUpgradeIds[night.weapon]];
   a.cooldown=(recordingCircle()?1.37f:1.04f)-std::min(3,rank)*.07f;
   damage(*target,1+int(recordingCircle())+int(rank>=3),aim.x,aim.y,.95f,.3f);
   emitBurst(BurstKind::Check,to.x,.36f,to.y);
  }
 }
 vec2 step=dest-a.at;
 float length=glm::length(step);
 if(length>.06f){
  if(!target)a.heading=atan2f(step.x,step.y);
  step*=std::min(1.f,dt*(clear?5.8f:7.6f)/length);
  move(a.at.x,a.at.y,step.x,step.y,.24f);
 }
}
#include "convoy.hpp"
#include "cascades.hpp"
#include "hot_plates.hpp"
extern "C" void tick(float dt,float mx,float mz){
 chainBudget={8,8};
 if(g.mode==1&&treasure.age<chestDuration){
  treasure.age+=dt;
  if(treasure.age<chestStop)return;
 }
 if(g.mode!=1)return;
 settleWhiteCastle();
 if(g.mode!=1)return;
 court.hurt=std::max(0.f,court.hurt-dt);court.block=std::max(0.f,court.block-dt);
 court.arrival=std::max(0.f,court.arrival-dt);
 if(debt.active){tickCollection(dt,mx,mz);return;}
 if(!coopActive&&g.freeze>0){g.freeze-=dt;stepBomb(dt);if(ranks[ArcLance])stepArc(dt);stepTrial(dt);return;}
 if(night.event!=Disturbance::Quiet){
  night.age=std::min(34.f,night.age+dt);
  if(court.summoned)night.age=34.f;
 }
 const bool playerReady=g.hp>0&&g.freeze<=0;
 if(playerReady)prepareFighter(dt);
 const float previousClock=g.clock;
 g.clock+=dt;g.wave=1+(int)(g.clock/25);spawn-=dt;
 if(overtime())court.timer=std::min(60.f,court.timer+dt);
 if(spawn<=0&&overtime()){
  const int tier=overtimeTier();
  queueEnemyWave(3+tier);
  spawn=(1.34f-.16f*tier)/(1+.12f*greedTier);
 }else if(spawn<=0&&!court.defeated){
  bool pressure=g.clock>=12.f&&int(g.clock-12.f)%18<7;
  queueEnemyWave((pressure?3:2)+int(route==Route::Treasury)-int(route==Route::Archive));
  float pace=clamp(1.26f-g.clock*.009f-(court.floor-1)*.12f,.39f,1.26f);
  spawn=(challengeRules&Rush?.6f:1.f)*pace*(court.summoned?1.35f:1.f)*(pressure?1.75f:2.f)/((1.f+.045f*runDifficulty)*(1.f+.20f*greedTier)*waveRate());
 }
 if(playerReady)moveFighter(dt,mx,mz);
 else g.freeze=std::max(0.f,g.freeze-dt);
 if(g.mode!=1)return;
 bool guestReady=false;
 if(coopActive){
  GuestFighter fighter;
  g.clock=guestRook.clock;g.wave=guestRook.wave;
  court.hurt=std::max(0.f,court.hurt-dt);court.block=std::max(0.f,court.block-dt);
  if(partnerDash)launchCastle(partnerMove);
  guestReady=g.hp>0&&g.freeze<=0;
  if(guestReady){
   prepareFighter(dt);
   moveFighter(dt,partnerMove.x,partnerMove.y);
  }else g.freeze=std::max(0.f,g.freeze-dt);
  partnerDash=false;
 }
 if(coopActive)stepTeam(dt);
 vec2 lead=g.hp>0?vec2(g.x,g.z):partnerPosition();
 dungeon.updateFlow(lead.x,lead.y);
 if(coopActive)guestFlow.update();
 stepEnemyDoors(dt);
 stepConvoy(dt);
 planScreens();
 stepFalls(dt);
 stepHotPlates(previousClock);if(g.mode!=1)return;
 stepRails(previousClock);if(g.mode!=1)return;
 stepReserve(dt);
 gather(dt);if(g.mode!=1)return;
 if(g.hp>0){stepPomeranian(dt);stepRecordingAlly(dt);}
 if(g.mode!=1)return;
 if(coopActive&&guestRook.hp>0){
  int next;
  {GuestFighter fighter;stepPomeranian(dt);next=g.mode;g.mode=1;}
  if(next!=1){g.mode=next;return;}
 }
 stepMint(dt);if(g.mode!=1)return;
 g.inv=clamp(g.inv-dt,0,2);
 if(coopActive)guestRook.inv=clamp(guestRook.inv-dt,0,2);
 float nearest=100,ax=0,az=-1;
 for(int i=0;i<N;i++){auto &u=units[i];u.dust=clamp(u.dust-dt,0,1);if(u.hp<=0&&u.dead<=0)continue;
 if(u.kind!=4&&!(u.kind==3&&u.burst>0)&&(u.y>0||u.vy>0)){u.y+=u.vy*dt;u.vy-=11*dt;if(u.y<=0){u.y=u.vy=0;u.dust=.52f;}}
 float dx=g.x-u.x,dz=g.z-u.z,d=sqrtf_(dx*dx+dz*dz)+.0001f;
 if(u.hp<=0){u.dead-=dt;}else{
 bool sight=g.hp>0&&d<8&&dungeon.clear(u.x,u.z,g.x,g.z,.09f);
 if(sight&&d<nearest&&!(u.kind==4&&u.wait>0)){nearest=d;ax=-dx/d;az=-dz/d;}
 vec2 player(g.x,g.z);
 bool targetPartner=false;
 if(coopActive&&guestRook.hp>0){
  vec2 to=partnerPosition()-vec2(u.x,u.z);
  float distance=glm::length(to)+.0001f;
  if(distance<8.f&&(!sight||distance<d)&&dungeon.clear(u.x,u.z,guestRook.x,guestRook.z,.09f)){
   player=partnerPosition();dx=to.x;dz=to.y;d=distance;sight=targetPartner=true;
  }
 }
 if(u.kind==4){stepKing(u,dt,sight,d,player);if(g.mode==3||g.mode==6)return;continue;}
 u.stun=clamp(u.stun-dt,0,2);
 if(u.stun<=0){
 vec2 target=player;
 if(!sight||!dungeon.clear(u.x,u.z,player.x,player.y,.29f)){
  auto at=Dungeon::cell(u.x,u.z);
  int cell=Dungeon::index(at.x,at.z);
  const bool towardGuest=coopActive&&guestRook.hp>0&&(targetPartner||!sight&&
     guestFlow.distance[cell]>=0&&guestFlow.distance[cell]<dungeon.distance[cell]);
  target=towardGuest?Dungeon::next(u.x,u.z,guestFlow.distance):dungeon.next(u.x,u.z);
 }
 if(isEcho(i)){
  stepRecordingFight(u,dt,player,target,d,sight);
  if(g.mode==3)return;
  continue;
 }
 if(fightRival(i,dt,d))continue;
 if(variantKind(u.kind)){
  stepVariant(u,dt,player,target,d,sight);
  if(g.mode==3)return;
  move(u.x,u.z,u.vx*dt,u.vz*dt,.28f);
  continue;
 }
 Approach plan{target,{dx,dz}};
 bool escort=followCart(i,plan.target,sight,d);
 if(escort)plan.ready=false;
 else if(sight)plan=approach(i,player,targetPartner?guestBuild.walkVelocity:walkVelocity,target,d);
 target=plan.target;
 float sx=target.x-u.x,sz=target.y-u.z,dist=sqrtf_(sx*sx+sz*sz)+.001f;
 float speed=u.kind==0?1.32f:u.kind==1?.99f:u.kind==2?.82f:1.04f;
 speed*=(1.f+.045f*std::min(6,court.floor-1))*pursuitRate();
 if(escort)speed=std::min(3.9f,dist*7.f);
 float vx=sx/dist*speed,vz=sz/dist*speed;
 u.wait-=dt;
 bool pin=u.kind==1&&u.phase<0;
 if(!escort&&pin&&u.wait<=0&&u.wind<=0&&u.burst<=0&&sight&&d>1.3f&&d<pinRange(u)){
  // Stagger crossing rails before showing the mark. Once visible a shot
  // always releases on the advertised beat.
  const float tell=enemyWind(1,true,elite(u));
  for(const auto& other:units)if(other.hp>0&&other.kind==1&&other.phase<0&&other.wind>0&&absf(other.wind-tell)<.27f){
   u.wait=other.wind-tell+.30f;break;
  }
  // The bishop sights a fixed point, then holds that line for its release.
  if(u.wait<=0){u.ax=dx/d;u.az=dz/d;u.wind=tell;u.wait=elite(u)?2.7f:3.1f;}
 }else if(plan.ready&&!pin&&u.kind!=0&&u.wait<=0&&u.wind<=0&&u.burst<=0&&sight&&d>1.0f&&d<4.4f){
  // Commit the direction at wind-up. A hit can interrupt any charge.
  vec2 heading=enemyChargeDirection(int(u.kind),plan.aim);
  u.ax=heading.x;u.az=heading.y;
  float reach=chargeRange(u);
  if(dungeon.clear(u.x,u.z,u.x+u.ax*reach,u.z+u.az*reach,.3f)){
   u.wind=enemyWind(int(u.kind),false,elite(u));u.vx=u.vz=0;
  }
  u.wait=u.kind==1?2.8f:u.kind==2?3.8f:3.4f;
 }
 bool releasePin=false;
 if(u.wind>0){
  u.wind-=dt;u.vx=u.vz=0;
  if(u.wind<=0){u.burst=enemyBurst(int(u.kind),pin,elite(u));releasePin=pin;}
 }
 if(u.kind==3&&u.burst>0){
  stepLeap(u,dt);
  if(g.mode==3)return;
  continue;
 }
 if(pin&&u.burst>0){
  u.burst-=dt;u.vx=u.vz=0;
  if(releasePin){
   const auto crosses=[&](vec2 fighter){
    const vec2 gap=fighter-vec2(u.x,u.z);
    const float along=gap.x*u.ax+gap.y*u.az,across=std::abs(gap.x*u.az-gap.y*u.ax);
    return along>=0&&along<pinRange(u)&&across<pinWidth(u)&&
           dungeon.clear(u.x,u.z,fighter.x,fighter.y,.09f);
   };
   if(g.hp>0&&crosses({g.x,g.z}))hurtRook(u.x,u.z,2,int(u.kind),false,enemyStat(u));
   if(coopActive&&guestRook.hp>0&&crosses(partnerPosition()))hurtPartner(u.x,u.z,2,int(u.kind),enemyStat(u));
  }
  if(g.mode==3)return;
 }else if(u.burst>0){
  u.burst-=dt;float ramSpeed=enemyRushSpeed(int(u.kind),elite(u));
  u.vx=u.ax*ramSpeed;u.vz=u.az*ramSpeed;
  if(u.kind==2&&u.burst<=0){u.vx=u.vz=0;hitScenery({u.x,u.z},1.22f,false);u.stun=elite(u)?.75f:.54f;u.dust=.52f;}
 }
 else if(u.wind<=0){
 for(int j=0;j<N;j++)if(j!=i&&units[j].hp>0){float rx=u.x-units[j].x,rz=u.z-units[j].z,rr=rx*rx+rz*rz;if(rr>.0001f&&rr<.44f){float f=(.66f-sqrtf_(rr))*2.8f/sqrtf_(rr);vx+=rx*f;vz+=rz*f;}}
 u.vx+=(vx-u.vx)*dt*5;u.vz+=(vz-u.vz)*dt*5;}
 u.heading=atan2f(u.wind>0?u.ax:u.vx,u.wind>0?u.az:u.vz);
 if(d<.60f&&sight&&u.wind<=0&&u.y<.4f&&!(pin&&u.burst>0)){
  int amount=u.burst>0&&u.kind==2?2:1;
  if(targetPartner)hurtPartner(u.x,u.z,amount,int(u.kind),enemyStat(u));else hurtRook(u.x,u.z,amount,int(u.kind),false,enemyStat(u));
  if(g.mode==3)return;
 }
 }}
 if(fieldEnabled()&&u.stun>0&&u.vx*u.vx+u.vz*u.vz>3.5f&&
    !dungeon.fits(u.x+u.vx*.085f,u.z+u.vz*.085f,.31f))
  hitScenery({u.x,u.z},.94f,false);
 move(u.x,u.z,u.vx*dt,u.vz*dt,.28f);
 if(u.stun>0||u.hp<=0){float drag=1/(1+dt*4.4f);u.vx*=drag;u.vz*=drag;}
 }
 if(coopActive&&g.hp<=0&&guestRook.hp<=0){g.mode=3;return;}
 stepDrivenPiece(dt);
 if(playerReady&&g.hp>0)stepFighterWeapons(dt,nearest,ax,az);
 stepBomb(dt);
 if(ranks[ArcLance])stepArc(dt);
 if(coopActive){
  GuestFighter fighter;
  stepDrivenPiece(dt);
  if(guestReady&&g.hp>0)attackNearest(dt);
  stepBomb(dt);
  if(ranks[ArcLance])stepArc(dt);
 }
 stepTrial(dt);
 if(networkCoop){
  for(int seat=0;seat<2;++seat){
   auto& pending=onlineDrafts[seat];
   const Run& player=seat==0?g:guestRook;
   if(pending.pending||player.xp<player.goal)continue;
   GuestFighter fighter(seat==1);
   if(advanceEarnedLevels()){pending.pending=true;++pending.revision;}
  }
  return;
 }
 coopDraftSeat=0;
 if(advanceEarnedLevels()){g.mode=2;return;}
 if(coopActive&&guestRook.xp>=guestRook.goal){
  bool open=false;
  {GuestFighter fighter;open=advanceEarnedLevels();if(open)g.mode=2;}
  if(open){coopDraftSeat=1;g.mode=2;}
 }
}
