// Fixed-step game simulation shared through WebAssembly linear memory.
#pragma once
#include "dungeon.hpp"
static float sqrtf_(float a){return __builtin_sqrtf(a);}
static float absf(float x){return x<0?-x:x;}
static float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
static const int N=38, P=48;
struct Unit {float x,z,kind,hp,vx,vz,y,vy,stun,dust,maxHp,heading,dead,phase,wait,wind,burst,ax,az;};
struct Shot {float x,z,vx,vz,life,bounces,pierce; unsigned long long touched;};
// Spare bits travel with the saved projectile. Cards already airborne on upgrade
// or migrated from older builds finish the throw with their original behavior.
static constexpr unsigned long long bankReady=1ull<<62,banked=1ull<<63;
static_assert(N<=62);
struct Run {float x,z,heading,hp,inv,clock,kills,xp,goal,level,mode,weapon,phase,dirX,dirZ,serial,swing,freeze,score,levels[3],wave;};
static int fractureStage(float hp,float maxHp){
 if(hp>=maxHp||maxHp<=0)return 0;
 if(hp*3<=maxHp)return 3;
 return hp*3<=2*maxHp?2:1;
}
static bool elite(const Unit& unit){return (unit.kind==1||unit.kind==2)&&unit.phase==-2.f;}
static float pinRange(const Unit& unit){return elite(unit)?7.7f:7.f;}
static float pinWidth(const Unit& unit){return elite(unit)?.42f:.32f;}
static float chargeRange(const Unit& unit){
 return unit.kind==1?2.45f:unit.kind==2?(elite(unit)?4.f:3.15f):2.68f;
}
static vec2 enemyChargeDirection(int kind,vec2 aim){
 const float x=aim.x>0?1.f:-1.f,z=aim.y>0?1.f:-1.f;
 const bool horizontal=absf(aim.x)>absf(aim.y);
 if(kind==1)return {x*.7071f,z*.7071f};
 if(kind==2)return horizontal?vec2(x,0):vec2(0,z);
 return {x*(horizontal?.8944f:.4472f),z*(horizontal?.4472f:.8944f)};
}
static constexpr float enemyWind(int kind,bool pin,bool reinforced){
 return pin?(reinforced?.96f:.86f):kind==1?.48f:kind==2?(reinforced?.86f:.72f):.54f;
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
struct BombState {vec2 origin{},target{};float age=-1,cooldown=0;};
static BombState bomb;
static constexpr float bombFuse=.48f,bombBlastDuration=2.45f;
static float random01(){rng=rng*1664525u+1013904223u;return (rng>>8)/16777216.f;}
#include "upgrades.hpp"
static float cool[weaponKinds]{};
#include "relics.hpp"
#include "trade.hpp"
struct SpoolState { float x,z,endX,endZ; unsigned long long outbound,returning; };
static SpoolState spool;
static unsigned spoolStrikes,cardStrikes;
static float guardTimer,echoAt,echoX,echoZ;
static unsigned spawnCount;
static void move(float &x,float &z,float dx,float dz,float radius){
 if(dx!=0&&dungeon.fits(x+dx,z,radius))x+=dx;
 if(dz!=0&&dungeon.fits(x,z+dz,radius))z+=dz;
}
#include "coop.hpp"
#include "bursts.hpp"
#include "court.hpp"
#include "castle.hpp"
#include "scooter.hpp"
#include "pomeranian.hpp"
#include "coop_build.hpp"
static bool buyCounterItem(int slot,int shelf=0){
 if(g.mode!=counterMode||slot<0||slot>=counterStockSize)return false;
 const int item=counterItemAt(court.floor,court.seed,slot,shelf);
 const auto& offer=counterOffers[item];
 if(ownsCounterItem(item)||!counterItemCompatible(item)||marks<offer.price)return false;
 marks-=offer.price;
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
   castleCooldown=castlePeriod();castleTime=0;castleCanCheck=false;scooterContact=false;
  }
  return true;
 }
 if(gear==Pomeranian&&ranks[Pomeranian]){
  disabledLoadout^=kikoDisabled;callPomeranian();return true;
 }
 return false;
}
static int pieceHealth(const Unit& unit,int floor,float clock,int difficulty){
 int base=elite(unit)?6:unit.kind==2?4:unit.kind?2:1;
 return base+floor/2+int(clock/120)+difficulty/2;
}
static bool releaseEnemy(vec2 at,vec2 inward){
 int i=0;while(i<kingSlot&&(units[i].hp>0||units[i].dead>0))++i;if(i==kingSlot)return false;
 auto &u=units[i];u={};u.x=at.x;u.z=at.y;
 u.vx=inward.x*2.7f;u.vz=inward.y*2.7f;u.stun=.16f;
 u.heading=atan2f(inward.x,inward.y);
 static constexpr int opening[]={0,1,3};
 u.kind=spawnCount<3?opening[spawnCount]:random01()<.55f?0:random01()<.55f?1:3;
 // Regular file rams begin after the opening arrivals.
 if(spawnCount>=7&&spawnCount%(court.floor==1?5:3)==2)u.kind=2;
 ++spawnCount;u.phase=random01()*6.28f;
 if(u.kind==1&&((court.floor>=2&&u.phase>2.f)||(spawnCount>=8&&spawnCount%2==0)))u.phase=-1;
 int eliteCadence=court.floor>=7?9:13;
 if(court.floor>=eliteStartFloor(runDifficulty)&&spawnCount%eliteCadence==0&&
    std::count_if(units,units+kingSlot,[](const Unit& unit){return unit.hp>0&&elite(unit);})<2){
  u.kind=(spawnCount/eliteCadence)%2?2:1;
  u.phase=-2.f;
 }
 u.hp=u.maxHp=pieceHealth(u,court.floor,g.clock,runDifficulty);
 u.wait=.4f+random01();return true;
}
#include "reinforcements.hpp"
static float guestMintRate(){return 1.f+.30f*guestBuild.ranks[MintDies];}
#include "mint.hpp"
#include "trial.hpp"
#include "discoveries.hpp"
#include "landmarks.hpp"
extern "C" {
void start(int weapon,unsigned seed,int difficulty=0){runWon=false;marks=0;disabledLoadout=0;runDifficulty=difficulty;runFinalFloor=campaignLength(difficulty);carriedRelics=0;banishedUpgrades.reset();resetCastle();resetBursts();scooter={};scooterContact=false;dog={};g={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};rng=seed|1;for(auto &u:units)u={};for(auto &s:shots)s={};for(float &v:cool)v=0;
 court=Court{};court.seed=seed;drops.clear();dungeon.generateDistrict(seed,court.floor);mint={};trial={};discoveries={};placeMint();placeTrial();placeDiscoveries();placeLandmarks();spawnCount=0;guardTimer=0;echoAt=-1;
 std::fill(ranks,ranks+UpgradeCount,0);std::fill(previousOffers,previousOffers+3,-1);std::fill(offers,offers+3,-1);
 recoil=0;g.hp=6;g.z=0;g.goal=3;g.level=1;g.mode=1;g.phase=5;
 spool={};g.weapon=weapon>=0&&weapon<weaponKinds&&(weapon!=SpoolSlot||spoolUnlocked)?weapon:Hammer;
 if(g.weapon>=SpoolSlot)ranks[weaponUpgradeIds[int(g.weapon)]]=1;else g.levels[int(g.weapon)]=1;
 spawn=.75f;
 if(coopActive){resetPartner();guestFlow.update();}
 queueEnemyWave(5);
}
void pick(int slot){
 if(g.mode!=2||slot<0||slot>=3||offers[slot]<0)return;
 int id=offers[slot];
 if(counterExclusive(id)||!canEquipUpgrade(id)||!compatibleUpgrade(id))return;
 if(id<3)g.levels[id]++;else if(id!=Recovery)ranks[id]++;
 g.level++;g.xp-=g.goal;g.goal+=2;
 if(id==Recovery)g.hp=std::min(g.hp+2,float(court.maxHP()));
 g.mode=1;
}
static void advanceFloor(){
 resetCastle();resetBursts();scooterContact=false;++court.floor;court.captures=court.seals=court.issued=court.beat=0;
 court.summoned=court.defeated=false;court.warning=court.strike=court.hurt=court.block=0;
 court.arrival=1.5f;court.target.clear();drops.clear();
 court.seed=court.seed*1664525u+1013904223u;dungeon.generateDistrict(court.seed,court.floor);
 int mintBrass=mint.brass;mint={};mint.brass=mintBrass;trial={};discoveries.opened=0;placeMint();placeTrial();placeDiscoveries();placeLandmarks();
 for(auto &u:units)u={};for(auto &s:shots)s={};
 spool={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};g.x=g.z=0;if(coopActive){
  resetPartnerPosition();
  GuestFighter fighter;
  const float hp=g.hp>0?g.hp+1:court.maxHP()*.5f;
  g.hp=std::min(hp,float(court.maxHP()));g.mode=1;g.inv=1.3f;g.freeze=0;g.phase=5;
  resetCastle();for(float& v:cool)v=0;
  for(auto& shot:shots)shot={};
  spool={};rivetShot={};arcTarget=-1;arcAge=0;bomb={};recoil=guardTimer=0;echoAt=-1;callPomeranian();
 }
 callPomeranian();g.inv=1.3f;g.freeze=0;g.phase=5;g.mode=1;
 g.hp=std::min(float(court.maxHP()),g.hp>0?g.hp+(hasRelic(AmberVial)?3:1):court.maxHP()*.5f);guardTimer=recoil=0;echoAt=-1;spawn=.9f;
 for(float &v:cool)v=0;
 if(coopActive)guestFlow.update();
 queueEnemyWave(4);
}
static void applyRoyalRelic(int id){
 if(id==IronSigil)++court.temper;
 else if(id==Heartwood)++court.vitality;
 else if(id==Lodestone)++court.magnet;
 else carriedRelics|=1u<<id;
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
static void damage(Unit &u,int amount,float dx,float dz,float push,float lift,bool checked=false,bool continuous=false){
 if(u.hp<=0)return;
 amount+=court.temper;
 if(u.kind!=4&&u.y>.40f&&hasRelic(CounterPunchDie))amount+=2;
 if(hasRelic(CounterKnuckle)||hasRelic(CounterLongglass)){
  float dx=u.x-g.x,dz=u.z-g.z;
  bool close=dx*dx+dz*dz<2.1f*2.1f;
  bool preferred=close==hasRelic(CounterKnuckle);
  amount=std::max(1,amount+(preferred?2:-1));
 }
 if(u.kind==4){
  amount+=ranks[CrownBreaker]+(hasRelic(KingBrand)?2:0);
  if(court.gatekeeper()&&court.warning>0)amount=std::max(1,(amount+2)/3);
  if(court.hollowKnight()&&u.y>.45f)return;
  // Later monarchs shrug off part of a clustered impact. The first
  // strike of each burst still gets full value, including promotion damage.
  if(court.floor>=3&&u.stun>0)amount=std::max(1,(amount+1)/2);
  else if(!continuous)u.stun=.20f;
  u.hp-=amount;u.dust=.18f;
  if(!continuous||u.hp<=0)emitBurst(u.hp<=0?BurstKind::Royal:BurstKind::Heavy,u.x,.90f+u.y,u.z,{dx,dz});
  if(u.hp<=0){court.defeated=true;court.warning=court.strike=0;court.target.clear();
   u.dead=1.2f;g.kills++;g.score+=1500*court.floor;leaveDrop(Loot::Crown,u.x,u.z);}
  return;
 }
 if(u.maxHp<=0)u.maxHp=u.hp;
 u.hp-=amount;u.dust=.37f;
 auto spark=checked?BurstKind::Check:u.hp<=0?BurstKind::Shatter:push>=4.f?BurstKind::Heavy:BurstKind::Steel;
 if(!continuous||u.hp<=0)emitBurst(spark,u.x,.68f+u.y,u.z,{dx,dz});
 const bool braced=elite(u)&&u.kind==2&&(u.wind>0||u.burst>0)&&!checked&&u.hp>0;
 if(!continuous&&!braced){u.wind=u.burst=0;u.vx=dx*push;u.vz=dz*push;u.stun=.38f+.035f*push;u.vy=lift;u.y=lift>0?.015f:0;}
 if(u.hp<=0){u.dead=1.2f;g.kills++;g.score+=u.kind?150:100;++court.captures;
  if(elite(u))++eliteCaptures;
  earnMarks((elite(u)?3:1)+int(hasRelic(CounterDividend)));
  if(hasRelic(CounterRatchet)&&court.captures%6==0){
   for(float& wait:cool)wait-=.70f;
   emitBurst(BurstKind::Check,g.x,.47f,g.z);
  }
  leaveDrop(Loot::Shard,u.x,u.z,elite(u)?6:u.kind?2:1);
  if(court.issued<court.quota()&&court.captures>=(court.issued+1)*court.capturesPerSeal()){leaveDrop(Loot::Seal,u.x,u.z);++court.issued;}
  if(court.captures%10==0)leaveDrop(Loot::Repair,u.x,u.z);}
}
static float bombPeriod(){return 9.f-.55f*std::max(0,ranks[Bomb]-1);}
static float bombReach(){return 4.0f+.18f*ranks[Bomb];}
static constexpr float bombThrowRange=3.25f;
static vec2 aimBomb(vec2 start,vec2 fallback){
 const float radius=bombReach(),radiusSquared=radius*radius;
 const float searchRadius=bombThrowRange+radius;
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
  consider(start+gap*(bombThrowRange/std::max(bombThrowRange,distance)));
 }
 // Sample between individual pieces so the throw can center on a whole pack.
 constexpr float diagonal=.70710678f;
 constexpr vec2 directions[]={{1,0},{diagonal,diagonal},{0,1},{-diagonal,diagonal},
                              {-1,0},{-diagonal,-diagonal},{0,-1},{diagonal,-diagonal}};
 for(const vec2 direction:directions){
  consider(start+direction*(bombThrowRange*.5f));
  consider(start+direction*bombThrowRange);
 }
 return best;
}
static bool throwBomb(vec2 motion){
 if(!ranks[Bomb]||g.mode!=1||g.hp<=0||bomb.cooldown>0)return false;
 const vec2 start(g.x,g.z);
 const vec2 aim=glm::dot(motion,motion)>.012f?glm::normalize(motion):travelDirection;
 vec2 end=start;
 for(int i=1;i<=20;++i){
  auto next=start+aim*(bombThrowRange*i/20);
  if(!dungeon.clear(start.x,start.y,next.x,next.y,.10f))break;
  end=next;
 }
 bomb={start,aimBomb(start,end),0,bombPeriod()};
 return true;
}
static void stepBomb(float dt){
 bomb.cooldown=std::max(0.f,bomb.cooldown-dt);
 if(bomb.age<0)return;
 const float previous=bomb.age;
 bomb.age+=dt;
 if(bomb.age>=bombFuse+bombBlastDuration){bomb.age=-1;return;}
 if(previous>=bombFuse||bomb.age<bombFuse)return;
 const float radius=bombReach();
 for(auto& unit:units){
  if(unit.hp<=0)continue;
  vec2 gap=vec2(unit.x,unit.z)-bomb.target;
  const float distance=glm::length(gap);
  if(distance>=radius||!dungeon.clear(bomb.target.x,bomb.target.y,unit.x,unit.z,.045f))continue;
  const float strength=1.f-distance/radius;
  const vec2 push=gap/(distance+.001f);
  damage(unit,4+int(strength*4)+ranks[Bomb]-1,push.x,push.y,3.8f+4*strength,1.2f+1.5f*strength);
 }
 for(int i=0;i<9;++i){
  const float angle=i*2*Pi/9;
  const vec2 direction(cosf(angle),sinf(angle));
  const vec2 point=bomb.target+direction*(.28f+.14f*(i%3));
  emitBurst(BurstKind::Dust,point.x,.12f,point.y,direction);
 }
}
// A castle aimed into a telegraphed attack checks the first piece in its path.
static void checkCharge(vec2 before){
 vec2 after(g.x,g.z),path=after-before;float distance=glm::length(path);
 if(!castleCanCheck||distance<.0001f)return;
 vec2 dir=path/distance;
 Unit* first=nullptr;float closest=distance+.62f;
 for(auto& u:units){
  if(u.hp<=0||u.kind==4||u.wind<=0)continue;
  vec2 offset=vec2(u.x,u.z)-before;
  float along=glm::dot(offset,dir);
  if(along<0||along>=closest)continue;
  vec2 nearest=before+std::min(along,distance)*dir;
  if(glm::length(vec2(u.x,u.z)-nearest)>.62f||!dungeon.clear(nearest.x,nearest.y,u.x,u.z,.08f))continue;
  first=&u;closest=along;
 }
 if(first){
  castleCanCheck=false;++castleChecks;
  if(hasRelic(RedThread))g.xp+=2;
  damage(*first,1,dir.x,dir.y,5.4f,1.35f,true);
  castleCooldown=std::min(castleCooldown,castlePeriod()*.5f);
  if(ranks[Counterplay])for(float& wait:cool)wait=std::min(wait,0.f);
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
}
#include "arsenal.hpp"
static void attack(int w,float ax,float az){
 int lv=weaponRank(w);g.weapon=w;g.dirX=ax;g.dirZ=az;g.phase=w==RivetSlot?rivetFireTime-rivetWindup:0.f;g.serial++;g.heading=atan2f(ax,az);
 if(w==SpoolSlot)castSpool();
 if(w==2){int count=(lv>=3?5:3)+2*ranks[SplitDeck];for(int j=0;j<count;j++){for(auto &s:shots)if(s.life<=0){float a=g.heading+(j-count/2)*(ranks[StraightFlush]?.085f:.20f);s={g.x,g.z,6.6f*sinf(a),6.6f*cosf(a),1.8f,1.f+(lv/2),float(ranks[Piercing]+ranks[StraightFlush]),bankShotUnlocked()?bankReady:0};break;}}}
}
static float rivetReach(){return 5.85f+1.5f*ranks[PneumaticBolt];}
static bool rivetAvailable(const Unit& target){
 return target.hp>0&&(target.kind!=4||!court.hollowKnight()||target.y<=.45f);
}
static void fireRivet(){
 int limit=ranks[BoredBarrel]?3:1;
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
 for(int j=0;j<limit&&targets[j]>=0;++j){
  auto& unit=units[targets[j]];
  rivetShot.hits[rivetShot.count++]={unit.x,unit.z};
  damage(unit,2+ranks[RivetGun]+3*ranks[PneumaticBolt]-j,g.dirX,g.dirZ,
         ranks[PneumaticBolt]?5.4f:3.3f,.35f);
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
  if(card.bounces<0){card.life=0;continue;}
  if(card.bounces<before&&(card.touched&bankReady))card.touched=banked;
  for(uint64_t candidates=alive&~card.touched;candidates;candidates&=candidates-1){
   int j=__builtin_ctzll(candidates);
   auto& unit=units[j];
   uint64_t bit=uint64_t{1}<<j;
   float dx=unit.x-x,dz=unit.z-z;
   if(dx*dx+dz*dz>=.24f)continue;
   int power=1+int(g.levels[Cards])/3+int((card.touched&banked)!=0);
   damage(unit,power,card.vx/6.6f,card.vz/6.6f,2.2f,0);
   if(unit.hp<=0)alive&=~bit;
   ++cardStrikes;
   card.touched|=bit;if(card.pierce--<=0)card.life=0;break;
  }
 }
}
static void prepareFighter(float dt){
 if(recoil>.02f){move(g.x,g.z,-g.dirX*recoil*dt,-g.dirZ*recoil*dt,.35f);recoil*=1.f/(1+dt*13.f);}
 guardTimer=std::max(0.f,guardTimer-dt);
 if(echoAt>=0&&(echoAt-=dt)<0){
  for(auto &e:units)if(e.hp>0){
   float dx=e.x-echoX,dz=e.z-echoZ,d=sqrtf_(dx*dx+dz*dz)+.0001f;
   if(d<2.1f+.5f*ranks[Aftershock]&&dungeon.clear(echoX,echoZ,e.x,e.z,.03f))damage(e,ranks[Aftershock],dx/d,dz/d,3.8f,0);
  }
 }
}
static void moveFighter(float dt,float mx,float mz){
 if(ridingScooter())stepScooter(dt,mx,mz);
 else{
  vec2 beforeCastle(g.x,g.z);bool castling=castleTime>0;
  stepCastle(dt,mx,mz);
  if(castling)checkCharge(beforeCastle);
  float mag=sqrtf_(mx*mx+mz*mz);if(mag>0){float scale=3.1f*(1+.12f*ranks[Boots])*dt/(coopActive?std::max(1.f,mag):mag);move(g.x,g.z,mx*scale,mz*scale,.35f);if(g.phase>.6f)g.heading=atan2f(mx,mz);}
 }
}
static float arcReach(){return 4.55f+.35f*ranks[ArcLance];}
static constexpr float arcPulseInterval=.20f;
static bool arcCanReach(int slot){
 const auto& target=units[slot];
 if(target.hp<=0||(target.kind==4&&court.hollowKnight()&&target.y>.45f))return false;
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
 if(!ranks[ArcBridge]||arcTarget<0||arcTarget>=N)return -1;
 const auto& source=units[arcTarget];
 float range=1.65f;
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
 damage(target,1+int(ranks[ArcFocus]&&pulse>=3),heading.x,heading.y,0,0,false,true);
 if(neighbor>=0)damage(units[neighbor],1,heading.x,heading.y,0,0,false,true);
 if(arcAge>10.f)arcAge-=8.f;
}
static void stepFighterWeapons(float dt,float nearest,float ax,float az){
 float previous=g.phase;g.phase+=dt;
 float recharge=hasRelic(CounterEscapement)&&2*g.hp<=court.maxHP()?1.28f:1.f;
 for(float &v:cool)v-=dt*recharge;
 if(g.weapon==SpoolSlot&&g.serial>0&&previous<spoolCatch)stepSpool(previous,g.phase);

 if(g.phase>(ranks[Overclock]&&g.weapon!=SpoolSlot?.55f:.67f)){
  int best=-1;
  for(int w=0;w<ArcSlot;w++){
   int lv=weaponRank(w);
   float range=w==SpoolSlot?spoolReach():w==Cards?6.8f:w==RivetSlot?rivetReach():(w==Chair?2.45f:2.5f)+.09f*lv;
   if(lv>0&&cool[w]<=0&&nearest<range&&(best<0||cool[w]<cool[best]))best=w;
  }
  if(best>=0){
   attack(best,ax,az);
   constexpr float periods[]={1.62f,1.20f,1.f,1.52f,1.18f};
   cool[best]=clamp((periods[best]+(best==RivetSlot?.24f*ranks[PneumaticBolt]:0.f)-.095f*weaponRank(best)-.14f*ranks[Spring])*(hasRelic(ClockSpring)?.82f:1.f)*(ranks[Overclock]?.83f:1.f),.45f,2.f);
  }
 }
 if(previous<.23f&&g.phase>=.23f&&g.weapon<2){
 bool hit=false;int w=(int)g.weapon,lv=(int)g.levels[w];for(auto &u:units)if(u.hp>0){
 float x=u.x-g.x,z=u.z-g.z,d=sqrtf_(x*x+z*z)+.001f;
 if(d<(w?2.60f:2.85f)+.09f*lv && dungeon.clear(g.x,g.z,u.x,u.z,.03f) && (x*g.dirX+z*g.dirZ)/d>(w?(ranks[Counterweight]?.45f:-.42f-.27f*ranks[WideSweep]):(ranks[PileDriver]?.70f:.27f))){
 damage(u,w==0?2+lv/2+3*ranks[PileDriver]:1+lv/2+2*ranks[Counterweight],x/d,z/d,(w?4.7f:7.8f)*(1.15f-.12f*d),w==0&&d<nearest+.52f?clamp(4.3f-.53f*d,2.1f,3.35f):0);hit=true;}}
 if(hit){if(!w&&ranks[Aftershock]){echoAt=.38f;echoX=g.x+g.dirX*1.65f;echoZ=g.z+g.dirZ*1.65f;if(!dungeon.fits(echoX,echoZ,.04f)){echoX=g.x;echoZ=g.z;}}recoil=w?.85f:2.9f;g.swing++;g.freeze=w?.035f:.085f;}}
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
extern "C" void tick(float dt,float mx,float mz){
 if(g.mode!=1)return;
 court.hurt=std::max(0.f,court.hurt-dt);court.block=std::max(0.f,court.block-dt);
 court.arrival=std::max(0.f,court.arrival-dt);
 if(!coopActive&&g.freeze>0){g.freeze-=dt;stepBomb(dt);if(ranks[ArcLance])stepArc(dt);stepTrial(dt);return;}
 const bool playerReady=g.hp>0&&g.freeze<=0;
 if(playerReady)prepareFighter(dt);
 g.clock+=dt;g.wave=1+(int)(g.clock/25);spawn-=dt;
 if(spawn<=0&&!court.defeated){
  bool pressure=g.clock>=12.f&&int(g.clock-12.f)%18<7;
  queueEnemyWave(pressure?3:2);
  float pace=clamp(1.26f-g.clock*.009f-(court.floor-1)*.12f,.39f,1.26f);
  spawn=pace*(court.summoned?1.35f:1.f)*(pressure?1.75f:2.f)/(1.f+.045f*runDifficulty);
 }
 if(playerReady)moveFighter(dt,mx,mz);
 else g.freeze=std::max(0.f,g.freeze-dt);
 const bool guestReady=coopActive&&guestRook.hp>0&&guestRook.freeze<=0;
 if(coopActive){
  GuestFighter fighter;
  g.clock=guestRook.clock;g.wave=guestRook.wave;
  court.hurt=std::max(0.f,court.hurt-dt);court.block=std::max(0.f,court.block-dt);
  if(guestReady){
   prepareFighter(dt);
   if(partnerDash)launchCastle(partnerMove);
   moveFighter(dt,partnerMove.x,partnerMove.y);
  }else g.freeze=std::max(0.f,g.freeze-dt);
  partnerDash=false;
 }
 vec2 lead=g.hp>0?vec2(g.x,g.z):partnerPosition();
 dungeon.updateFlow(lead.x,lead.y);
 if(coopActive)guestFlow.update();
 stepEnemyDoors(dt);
 gather(dt);if(g.mode!=1)return;
 if(g.hp>0)stepPomeranian(dt);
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
 if(u.kind!=4&&(u.y>0||u.vy>0)){u.y+=u.vy*dt;u.vy-=11*dt;if(u.y<=0){u.y=u.vy=0;u.dust=.52f;}}
 float dx=g.x-u.x,dz=g.z-u.z,d=sqrtf_(dx*dx+dz*dz)+.0001f;
 if(u.hp<=0){u.dead-=dt;}else{
 bool sight=g.hp>0&&d<8&&dungeon.clear(u.x,u.z,g.x,g.z,.09f);
 if(sight&&d<nearest){nearest=d;ax=-dx/d;az=-dz/d;}
 vec2 player(g.x,g.z);
 bool targetPartner=false;
 if(coopActive&&guestRook.hp>0){
  vec2 to=partnerPosition()-vec2(u.x,u.z);
  float distance=glm::length(to)+.0001f;
  if(distance<8.f&&(!sight||distance<d)&&dungeon.clear(u.x,u.z,guestRook.x,guestRook.z,.09f)){
   player=partnerPosition();dx=to.x;dz=to.y;d=distance;sight=targetPartner=true;
  }
 }
 if(u.kind==4){stepKing(u,dt,sight,d,player);if(g.mode==3)return;continue;}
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
 float sx=target.x-u.x,sz=target.y-u.z,dist=sqrtf_(sx*sx+sz*sz)+.001f;
 float speed=u.kind==0?1.32f:u.kind==1?.99f:u.kind==2?.82f:1.04f;
 speed*=1.f+.045f*std::min(6,court.floor-1);
 float vx=sx/dist*speed,vz=sz/dist*speed;
 u.wait-=dt;
 bool pin=u.kind==1&&u.phase<0;
 if(pin&&u.wait<=0&&u.wind<=0&&u.burst<=0&&sight&&d>1.3f&&d<pinRange(u)){
  // The bishop sights a fixed point, then holds that line for its release.
  u.ax=dx/d;u.az=dz/d;u.wind=enemyWind(1,true,elite(u));u.wait=elite(u)?2.7f:3.1f;
 }else if(!pin&&u.kind!=0&&u.wait<=0&&u.wind<=0&&u.burst<=0&&sight&&d>1.0f&&d<4.4f){
  // Commit the direction at wind-up. A hit can interrupt any charge.
  vec2 heading=enemyChargeDirection(int(u.kind),{dx,dz});
  u.ax=heading.x;u.az=heading.y;
  float reach=chargeRange(u);
  if(dungeon.clear(u.x,u.z,u.x+u.ax*reach,u.z+u.az*reach,.3f)){
   u.wind=enemyWind(int(u.kind),false,elite(u));u.vx=u.vz=0;
  }
  u.wait=u.kind==1?2.8f:u.kind==2?3.8f:3.4f;
 }
 if(u.wind>0){
  u.wind-=dt;u.vx=u.vz=0;
  if(u.wind<=0){u.burst=enemyBurst(int(u.kind),pin,elite(u));if(u.kind==3)u.vy=2.65f;}
 }
 if(pin&&u.burst>0){
  u.burst-=dt;u.vx=u.vz=0;
  float along=dx*u.ax+dz*u.az,across=std::abs(dx*u.az-dz*u.ax);
  if(along>=0&&along<pinRange(u)&&across<pinWidth(u)&&sight){
   if(targetPartner)hurtPartner(u.x,u.z,2);else hurtRook(u.x,u.z,2);
  }
  if(g.mode==3)return;
 }else if(u.burst>0){
  u.burst-=dt;float ramSpeed=enemyRushSpeed(int(u.kind),elite(u));
  u.vx=u.ax*ramSpeed;u.vz=u.az*ramSpeed;
  if(u.kind==2&&u.burst<=0){u.vx=u.vz=0;u.stun=elite(u)?.75f:.54f;u.dust=.52f;}
 }
 else if(u.wind<=0){
 for(int j=0;j<N;j++)if(j!=i&&units[j].hp>0){float rx=u.x-units[j].x,rz=u.z-units[j].z,rr=rx*rx+rz*rz;if(rr>.0001f&&rr<.44f){float f=(.66f-sqrtf_(rr))*2.8f/sqrtf_(rr);vx+=rx*f;vz+=rz*f;}}
 u.vx+=(vx-u.vx)*dt*5;u.vz+=(vz-u.vz)*dt*5;}
 u.heading=atan2f(u.wind>0?u.ax:u.vx,u.wind>0?u.az:u.vz);
 if(d<.60f&&sight&&u.wind<=0&&(u.y<.4f||(u.kind==3&&u.burst>0))){
  int amount=u.burst>0&&(u.kind==2||u.kind==3)?2:1;
  if(targetPartner)hurtPartner(u.x,u.z,amount);else hurtRook(u.x,u.z,amount);
  if(g.mode==3)return;
 }
 }}
 move(u.x,u.z,u.vx*dt,u.vz*dt,.28f);
 if(u.stun>0||u.hp<=0){float drag=1/(1+dt*4.4f);u.vx*=drag;u.vz*=drag;}
 }
 if(coopActive&&g.hp<=0&&guestRook.hp<=0){g.mode=3;return;}
 if(playerReady&&g.hp>0)stepFighterWeapons(dt,nearest,ax,az);
 stepBomb(dt);
 if(ranks[ArcLance])stepArc(dt);
 if(coopActive){
  GuestFighter fighter;
  if(guestReady&&g.hp>0)attackNearest(dt);
  stepBomb(dt);
  if(ranks[ArcLance])stepArc(dt);
 }
 stepTrial(dt);
 if(networkCoop){
  if(g.hp>0&&g.xp>=g.goal&&g.freeze<=0&&!onlineDrafts[0].pending){
   draft();onlineDrafts[0].pending=true;++onlineDrafts[0].revision;
  }
  if(guestRook.hp>0&&guestRook.xp>=guestRook.goal&&guestRook.freeze<=0&&!onlineDrafts[1].pending){
   GuestFighter fighter;
   draft();onlineDrafts[1].pending=true;++onlineDrafts[1].revision;
  }
  return;
 }
 coopDraftSeat=0;
 if(g.hp>0&&g.xp>=g.goal&&g.freeze<=0){draft();g.mode=2;}
 else if(coopActive&&guestRook.hp>0&&guestRook.xp>=guestRook.goal&&guestRook.freeze<=0){
  {GuestFighter fighter;draft();g.mode=2;}
  coopDraftSeat=1;g.mode=2;
 }
}
