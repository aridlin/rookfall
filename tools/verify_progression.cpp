#include "renderer.hpp"
#include "simulation.hpp"
#include "save.hpp"
#include <cassert>
#include <set>

static constexpr float step=1.f/60;
static void checkHand(){
 std::set<int> unique;
 for(int id:offers)if(id>=0){assert(majorEligible(id));assert(unique.insert(id).second);}
 assert(!unique.empty());
}
static int costToLevel(int target){
 int cost=0;
 for(int level=1;level<target;++level)cost+=levelGoal(level);
 return cost;
}
int main(){
 static_assert(levelGoal(1)==3&&levelGoal(1000000)>levelGoal(999999));
 for(int starter=0;starter<weaponKinds;++starter)for(unsigned seed=1;seed<=24;++seed){
  spoolUnlocked=true;start(starter,seed);
  g.xp=costToLevel(12)+2;
  tick(step,0,0);
  assert(g.mode==2&&g.level==1&&g.xp==costToLevel(12)+2);
  checkHand();
  assert(catalog[offers[0]].requires==weaponUpgradeIds[starter]&&isWeaponUpgrade(offers[1]));
  int chosen=offers[1];pick(1);
  assert(rankOf(chosen)==1&&g.level==2);
  tick(step,0,0);
  assert(g.mode==2&&g.level==4&&minorGrantSerial==2);
  checkHand();
  auto before=captureRun();int hand[3];std::copy_n(offers,3,hand);
  pick(0);tick(step,0,0);assert(g.mode==2&&g.level==9);checkHand();
  auto after=captureRun();
  assert(unpack(before,true)&&std::equal(offers,offers+3,hand));
  pick(0);tick(step,0,0);assert(captureRun()==after);
  pick(0);tick(step,0,0);assert(g.level==12&&g.mode==1&&g.xp==2);
 }
 start(Hammer,91);
 g.xp=levelGoal(1);tick(step,0,0);checkHand();
 int banned=offers[0];banishedUpgrades.set(banned);draft(0);checkHand();
 assert(std::find(offers,offers+3,banned)==offers+3);
 pick(1);
 int primary=weaponUpgradeIds[int(g.weapon)];
 for(int level=3;level<=180;++level){
  drops.clear(); // Keep earned shards separate from the exact injected XP budget.
  g.xp=g.goal;tick(step,0,0);
  if(g.mode==2){checkHand();pick(0);}
  assert(g.mode==1&&g.level==level&&g.xp==0&&rankOf(primary)>0);
  assert(!rankOf(banned));
  for(int id=0;id<UpgradeCount;++id){
   assert(rankOf(id)<=rankLimit(id));
   if(rankOf(id)&&competingUpgrade(id)>=0)assert(!rankOf(competingUpgrade(id)));
  }
 }
 assert(stackingRank(lastMinorUpgrade)&&rankOf(lastMinorUpgrade)>catalog[lastMinorUpgrade].cap);
 int stacks[UpgradeCount];std::copy_n(ranks,UpgradeCount,stacks);
 auto late=captureRun();
 start(Hammer,1);
 assert(unpack(late,true)&&std::equal(std::begin(stacks),std::end(stacks),ranks));
 // A fully banished support pool still uses the cash fallback.
 for(int id=0;id<UpgradeCount;++id)if(stackingRank(id))banishedUpgrades.set(id);
 assert(minorReward(int(g.level)+1)==-1);
 // A burst of stored XP must not spend unbounded time draining a finished build.
 float level=g.level;g.xp=1000000;tick(step,0,0);assert(g.level==level+majorInterval&&g.mode==1);
 assert(lastMinorUpgrade==-2&&marks>0);
 for(int rank:{4,10,100,1000,levelLimit}){
  assert(coilReach(rank)>coilReach(rank-1)&&echoRadius(rank)>=echoRadius(rank-1)&&echoRadius(rank)<=6.1f);
  assert(castleRankFactor(rank)>.19f&&castleRankFactor(rank)<=castleRankFactor(rank-1));
  assert(springPeriod(.5f,.82f,rank)>=.30f&&springPeriod(.5f,.82f,rank)<=springPeriod(.5f,.82f,rank-1));
 }
 start(Hammer,71);
 for(int id:{Spring,QuickCastle,Aftershock,FieldCoil})ranks[id]=500;
 auto high=captureRun();
 start(Hammer,1);
 assert(unpack(high,true));
 for(int id:{Spring,QuickCastle,Aftershock,FieldCoil}){
  assert(rankOf(id)==500&&rankAvailable(id));
  ranks[id]=rankLimit(id)+1;
  auto corrupt=captureRun();ranks[id]=500;
  assert(!unpack(corrupt,true));
 }
 puts("Over-cap grants, empty pool fallback, high stacks, save bounds and cooldown floors passed.");
 coopActive=networkCoop=true;onlineDrafts={};start(ArcSlot,71);
 assert(guestBuild.ranks[ArcLance]==1);
 guestRook.xp=costToLevel(5);g.xp=3;
 tick(step,0,0);
 assert(g.mode==1&&onlineDrafts[0].pending&&onlineDrafts[1].pending);
 int hostHand[3];std::copy_n(offers,3,hostHand);
 {GuestFighter fighter;g.mode=2;pick(1);assert(g.mode==1);}
 onlineDrafts[1].pending=false;
 tick(step,0,0);
 assert(g.level==1&&minorGrantSerial==0&&std::equal(offers,offers+3,hostHand));
 assert(guestRook.level==4&&guestBuild.minorGrantSerial==2&&onlineDrafts[1].revision==2);
 assert(onlineDrafts[0].revision==1&&onlineDrafts[0].pending);
 networkCoop=false;onlineDrafts={};start(Hammer,71);
 guestRook.xp=3;tick(step,0,0);
 assert(g.mode==2&&guestRook.mode==2&&coopDraftSeat==1&&g.level==1);
 {GuestFighter fighter;pick(1);}
 g.mode=1;
 assert(g.level==1&&guestRook.level==2);
 puts("All seven starters, earned XP, overflow, forks, save/replay, banishment, exhaustion, and separate co-op hands verified.");
}
