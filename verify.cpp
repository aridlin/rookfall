#include "src/renderer.hpp"
#include "src/simulation.hpp"
#include "src/rooms.hpp"
#include "src/camera.hpp"
#include "src/save.hpp"
#include "src/profile.hpp"
#include <cassert>
#include <set>
#include <fstream>
#include <iterator>
int main(){
 std::set<uint64_t> layouts;std::set<int> cards;int checks=0;float maxJump=0,maxClip=0;
 for(unsigned seed=1;seed<=64;seed++){
  start(0,seed);assert(dungeon.authored&&dungeon.links==int(std::size(district::blueprints[0].routes))+1);
  assert(dungeon.reachable==std::count(dungeon.floor.begin(),dungeon.floor.end(),1));
  uint64_t hash=1;for(auto v:dungeon.floor)hash=(hash^v)*1099511628211ull;layouts.insert(hash);
  for(auto room:dungeon.rooms){
   g.x=g.z=0;CeilingRig camera;camera.reset();
   auto goal=room.center;dungeon.updateFlow(Dungeon::center(goal.x),Dungeon::center(goal.z));
   for(int step=0;step<1800;step++){
    auto here=Dungeon::cell(g.x,g.z);if(here.x==goal.x&&here.z==goal.z)break;
    vec2 guide=dungeon.next(g.x,g.z);vec2 dir=glm::normalize(guide-vec2(g.x,g.z))*.064f;
    move(g.x,g.z,dir.x,dir.y,.35f);
    vec2 prev=camera.body;camera.step(1.f/60);maxJump=std::max(maxJump,glm::length(prev-camera.body));
    assert(dungeon.clear(prev.x,prev.y,camera.body.x,camera.body.y,.28f));
    for(float aspect:{390.f/844,16.f/9}){
     mat4 vp=camera.matrix(aspect);
     for(float y:{0.f,1.52f})for(float xx:{-.48f,.48f}){auto q=vp*glm::vec4(g.x+xx,y,g.z,1);
      assert(q.w>0);maxClip=std::max({maxClip,std::abs(q.x/q.w),std::abs(q.y/q.w)});}
    }checks++;
   }
   auto arrived=Dungeon::cell(g.x,g.z);assert(arrived.x==goal.x&&arrived.z==goal.z);
  }
  start(seed%3,seed);g.level=4;g.hp=2;
  for(int n=0;n<12;n++){
   draft();std::set<int> hand;
   for(int id:offers)if(id>=0){assert(id<UpgradeCount&&hand.insert(id).second);cards.insert(id);}
   assert(!hand.empty());
  }
 }
 assert(layouts.size()==64&&cards.count(Hammer)&&cards.count(Chair)&&cards.count(Cards));
 printf("%zu distinct connected layouts, %d camera positions, largest projected extent %.3f, largest lens step %.3f, %zu draft options\n",layouts.size(),checks,maxClip,maxJump,cards.size());
 assert(maxClip<1.f&&maxJump<=CeilingRig::maxSpeed/60.f+.0001f);
 // Test the effects through their actual selection and attack paths.
 start(Hammer,707);
 auto take=[](Upgrade id){g.mode=2;g.xp=g.goal;offers[0]=id;pick(0);assert(g.mode==1);};
 take(Cards);take(SplitDeck);take(Piercing);attack(Cards,1,0);
 int count=0;for(auto &shot:shots)if(shot.life>0){assert(shot.pierce==1);++count;}assert(count==3);
 start(Hammer,707);take(Aftershock);for(auto &u:units)u={};
 units[0].x=1.1f;units[0].hp=10;attack(Hammer,1,0);g.phase=.225f;tick(1.f/60,0,0);
 assert(echoAt>0&&units[0].hp==8);
 units[0].x=echoX;units[0].z=echoZ;units[0].vx=units[0].vz=0;
 for(int i=0;i<34;i++)tick(1.f/60,0,0);assert(units[0].hp<8);
 for(int kind:{1,3}){
  start(0,707);for(auto &u:units)u={};std::fill(g.levels,g.levels+3,0);
  auto &e=units[0];e.hp=4;e.kind=kind;e.x=-1.9f;e.z=-1.1f;
  bool warned=false,launched=false;float elevation=0;
  for(int j=0;j<90;j++){tick(1.f/60,0,0);warned|=e.wind>0;launched|=e.burst>0;elevation=std::max(elevation,e.y);}
  assert(warned&&launched);if(kind==1)assert(elevation==0);else assert(elevation>.25f);
 }
 // The centre card of a volley hits a standing piece, reflects, and crosses it again.
 auto bankTest=[](int level,int pierce,bool empowered){
  start(Cards,707);for(auto& u:units)u={};
  g.levels[Cards]=level;ranks[Piercing]=pierce;
  assert(bankShotUnlocked()==empowered);
  auto walls=[](){
   int c=Dungeon::side/2;
   dungeon.floor[Dungeon::index(c+2,c)]=0;dungeon.floor[Dungeon::index(c-1,c)]=0;dungeon.rebuildClearance();
  };
  walls();units[0].x=.8f;units[0].hp=20;attack(Cards,1,0);
  Shot* center=nullptr;
  for(auto& card:shots)if(card.life>0){
   if(std::abs(card.vz)<.001f)center=&card;else card.life=0;
  }
  assert(center);
  for(int i=0;i<8;i++)stepCards(1.f/60);
  int base=1+level/3;
  assert(units[0].hp==20-base);
  for(int i=0;i<35;i++)stepCards(1.f/60);
  assert(bool(center->touched&banked)==empowered);
  int expected=20-base-(empowered?base+1:0);
  assert(units[0].hp==expected);
  auto saved=captureRun();assert(unpack(saved,true));walls();
  for(int i=0;i<32;i++)stepCards(1.f/60);
  assert(units[0].hp==expected); // A later bounce never resets the contact list.
 };
 bankTest(2,2,false);bankTest(3,0,false);bankTest(3,1,true);bankTest(3,2,true);
 puts("Bank Shot rank gates, rebound bonus, single reset and in-flight save verified.");
 // Outbound and returning sweeps can each tag a piece exactly once per cast.
 spoolUnlocked=true;start(SpoolSlot,707);assert(g.weapon==SpoolSlot&&rankOf(SteelSpool)==1);
 take(RatchetReturn);float reach=spoolReach();take(LongString);assert(spoolReach()>reach);
 for(auto &u:units)u={};
 units[0].x=1.1f;units[0].hp=10;attack(SpoolSlot,1,0);
 for(int i=0;i<20;i++)stepSpool(i/60.f,(i+1)/60.f);
 assert(units[0].hp==9&&spool.outbound==1&&!spool.returning);
 for(int i=20;i<40;i++)stepSpool(i/60.f,(i+1)/60.f);
 assert(units[0].hp==7&&spool.returning==1);
 // Cut across the return path by moving after the drum reaches its endpoint.
 attack(SpoolSlot,1,0);for(int i=0;i<20;i++)stepSpool(i/60.f,(i+1)/60.f);
 g.z=1.6f;units[1]={};units[1].hp=10;units[1].x=spool.endX*.50f;units[1].z=.80f;
 for(int i=20;i<40;i++)stepSpool(i/60.f,(i+1)/60.f);
 assert(units[1].hp==8&&glm::distance(vec2(spool.x,spool.z),vec2(g.x,g.z))<.001f);
 // A wall between the launch and the piece clips the throw before contact.
 g.z=0;dungeon.floor[Dungeon::index(Dungeon::side/2+1,Dungeon::side/2)]=0;dungeon.rebuildClearance();
 units[1].x=Dungeon::tile*2;units[1].z=0;units[1].hp=10;attack(SpoolSlot,1,0);
 assert(spool.endX<Dungeon::tile*.5f);
 for(int i=0;i<40;i++)stepSpool(i/60.f,(i+1)/60.f);
 assert(units[1].hp==10);
 spoolUnlocked=false;start(Hammer,707);
 for(int i=0;i<32;i++){draft();for(int id:offers)assert(id!=SteelSpool&&id!=LongString&&id!=RatchetReturn);}
 puts("Unlock gating, piercing yo-yo throw, ratchet return and string upgrade verified.");
 puts("Card spread and piercing, hammer echo, diagonal charge and knight leap verified.");
 start(Hammer,707);
 for(auto &u:units)u={};
 for(int i=0;i<court.quota()*court.capturesPerSeal();i++){auto &u=units[0];u={};u.hp=1;damage(u,1,1,0,1,0);}
 assert(g.kills==10&&g.xp==0&&!court.summoned);
 for(int i=0;i<20;i++)gather(.02f);
 assert(g.xp==10&&court.seals==2&&units[kingSlot].hp>0);
 auto &king=units[kingSlot];markBoard(king);assert(court.target.size()>=3);
 float hp=g.hp;hurtRook(0,1,2);assert(g.hp==hp-2&&court.hits==1&&court.hurt>0);
 hurtRook(0,1,2);assert(g.hp==hp-2);
 ranks[Plating]=1;g.inv=0;hurtRook(1,0,1);assert(court.hits==1&&court.blocked==1&&g.hp==hp-2);
 leaveDrop(Loot::Seal,1,1);
 Bytes snap=captureRun();unsigned randomState=rng;int shape=dungeon.reachable;
 start(Chair,11);assert(unpack(snap,true));assert(court.summoned&&court.target.size()>=3&&g.hp==hp-2&&dungeon.reachable==shape&&rng==randomState);
 Bytes broken=snap;broken.back()^=1;assert(!unpack(broken,true));
 // This direct damage check starts after the monarch's entrance animation.
 units[kingSlot].wait=0;
 damage(units[kingSlot],100,0,1,10,1);assert(court.defeated);
 g.x=units[kingSlot].x;g.z=units[kingSlot].z;
 for(int i=0;i<40;i++)gather(.02f);
 assert(g.mode==5);snap=captureRun();start(0,21);assert(unpack(snap,true)&&g.mode==5);
 int generation=dungeon.generation;int relic=relicOffer(court.seed,0);promote(0);assert(dungeon.generation!=unsigned(generation)&&court.floor==2&&court.temper==int(relic==IronSigil)&&ranks[Plating]==1&&drops.empty());
 puts("Physical drops, boss patterns, hurt/guard separation, saved attack and promotion, corruption detection and next floor verified.");
 // Damage carries into the next fight even when the player levels up nearby.
 start(Hammer,707);
 auto repairs=[](){return std::count_if(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;});};
 for(int i=1;i<=20;i++){
  units[0]={};units[0].hp=1;units[0].x=1.5f;
  damage(units[0],1,1,0,1,0);
  assert(repairs()==(i>=10?1:0));
 }
 g.hp=2;court.magnet=2;ranks[FieldCoil]=2;
 take(Boots);assert(g.hp==2);
 for(int i=0;i<60;i++)gather(1.f/60);
 assert(g.hp==2&&repairs()==1);
 g.x=1.5f;gather(.02f);
 assert(g.hp==3&&repairs()==0);
 ranks[PatchKit]=1;leaveDrop(Loot::Repair,g.x,g.z);gather(.24f);
 assert(g.hp==5&&repairs()==0);
 g.hp=1;take(Recovery);assert(g.hp==3);
 g.mode=5;promote(0);assert(g.hp==4);
 puts("Sparse repairs, contact pickup, Patch Kit and deliberate healing verified.");
 // Test the tap-direction fallback, recharge, resume, and wall constraint.
 start(Hammer,707);for(auto& u:units)u={};
 stepCastle(1.f/60,1,0);assert(launchCastle({0,0}));
 float initialHP=g.hp;hurtRook(0,0,2);assert(g.hp==initialHP);
 for(int i=0;i<12;i++)tick(1.f/60,0,0);
 assert(g.x>1.3f&&std::abs(g.z)<.01f&&!launchCastle({1,0}));
 float recharge=castleCooldown;Bytes onCooldown=captureRun();resetCastle();
 assert(unpack(onCooldown,true)&&castleCooldown==recharge&&!launchCastle({-1,0}));
 start(Hammer,707);dungeon.floor[Dungeon::index(Dungeon::side/2+1,Dungeon::side/2)]=0;dungeon.rebuildClearance();
 assert(launchCastle({1,0}));for(int i=0;i<12;i++)stepCastle(1.f/60,0,0);
 assert(dungeon.fits(g.x,g.z,.35f)&&g.x<Dungeon::tile*.5f);
 puts("Castle direction, invulnerability, wall collision and saved recharge verified.");
 // The mint can be abandoned and revisited; previously fired strokes stay spent.
 for(unsigned seed=1;seed<=64;++seed){
  start(Hammer,seed);auto cell=Dungeon::cell(mintCenter.x,mintCenter.y);
  assert(dungeon.distance[Dungeon::index(cell.x,cell.z)]>0);
  assert(dungeon.fits(mintCenter.x,mintCenter.y,mintHalf));
 }
 start(Hammer,707);g.x=mintCenter.x;g.z=mintCenter.y;
 for(int i=0;i<42;i++)stepMint(1.f/60);
 assert(mint.strokes==1&&mint.warning>0);
 Bytes atMint=captureRun();vec2 original=mintCenter;start(Chair,11);
 assert(unpack(atMint,true)&&mintCenter==original&&mint.warning>0);
 g.x+=4;for(int i=0;i<120;i++)stepMint(1.f/60);
 assert(mint.strokes==1&&mint.charge==0&&g.hp==court.maxHP());
 g.x=mintCenter.x;g.z=mintCenter.y;
 for(int i=0;i<220;i++)stepMint(1.f/60);
 assert(mint.strokes==2&&mint.warning>0);
 // Standing on the marked half takes a hit. It still pays once at completion.
 for(int i=0;i<200;i++)stepMint(1.f/60);
 assert(g.hp==court.maxHP()-2&&mint.cleared&&runBrass()==mintPayout);
 for(int i=0;i<360;i++)stepMint(1.f/60);
 Bytes spent=captureRun();assert(unpack(spent,true)&&mint.cleared&&runBrass()==mintPayout);
 g.mode=5;promote(0);assert(!mint.cleared&&mint.charge==0&&mint.brass==mintPayout);
 puts("Mint placement, stamp damage, retreat, checkpoint and single payout verified.");
 // A castle checks one committed piece in front. A passive piece or king is safe.
 start(Hammer,707);for(auto& u:units)u={};
 units[0].x=.65f;units[0].hp=4;units[0].wind=.4f;units[0].kind=2;
 units[1]=units[0];units[1].x=.70f;
 units[2]=units[0];units[2].x=.3f;units[2].kind=4;
 units[3]=units[0];units[3].x=.25f;units[3].wind=0;
 units[4]=units[0];units[4].x=-.12f;
 assert(launchCastle({1,0}));
 for(int frame=0;frame<11;frame++){
  vec2 before(g.x,g.z);stepCastle(1.f/60,0,0);checkCharge(before);
 }
 assert(castleChecks==1&&units[0].hp==3&&units[0].wind==0&&units[0].stun>0);
 for(int i=1;i<=4;i++)assert(units[i].hp==4);
 assert(castleCooldown<=castleRecharge*.5f);
 puts("Castle checks one telegraphed piece in front, with a shorter recharge.");
 // New ranks extend the old save layout. A v3 checkpoint has no suffix.
 start(Hammer,707);
 ranks[QuickCastle]=2;
 assert(launchCastle({1,0})&&std::abs(castleCooldown-2.38f)<.001f);
 ranks[CrownBreaker]=1;
 units[kingSlot].kind=4;units[kingSlot].hp=10;
 damage(units[kingSlot],1,1,0,0,0);
 assert(units[kingSlot].hp==9);
 Bytes extended=captureRun(),legacy=extended;
 start(Hammer,21);
 assert(unpack(extended,true)&&ranks[QuickCastle]==2&&ranks[CrownBreaker]==1);
 RunSave oldHeader;std::memcpy(&oldHeader,legacy.data(),sizeof oldHeader);
 legacy.resize(sizeof(RunSave)+oldHeader.lootCount*sizeof(Drop)+oldHeader.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras)+sizeof(MintState));
 oldHeader.version=3;oldHeader.bytes=legacy.size();oldHeader.checksum=digest(legacy);
 std::memcpy(legacy.data(),&oldHeader,sizeof oldHeader);
 assert(unpack(legacy,true)&&ranks[QuickCastle]==0&&ranks[CrownBreaker]==0);
 puts("Castle and boss upgrades take effect. v4 ranks and v3 migration verified.");
 // Banked rewards share the checkpoint transaction, including when a run ends.
 const int earned=stockItems[YoYoStock].cost+1;
 Profile wallet=bankBrass({},earned);
 wallet.brass-=stockItems[YoYoStock].cost;wallet.stock=1;
 wallet=bankBrass(wallet,earned);assert(wallet.brass==1&&wallet.claimed==earned);
 Bytes restored;Profile loaded;
 decodeProfile(encodeProfile(wallet,captureRun()),loaded,restored);
 assert(loaded.stock==1&&loaded.brass==1&&loaded.claimed==earned&&unpack(restored,false));
 decodeProfile(encodeProfile(wallet,{}),loaded,restored);
 assert(restored.empty()&&loaded.brass==1&&loaded.stock==1);
 decodeProfile(captureRun(),loaded,restored);assert(!loaded.brass&&unpack(restored,false));
 Profile stored=profile;profile.stock=(1<<StockCount)-1;start(Hammer,707);applyStartingStock();
 assert(court.maxHP()==8&&g.hp==8&&ranks[QuickCastle]==1&&ranks[FieldCoil]==1);
 decodeProfile(encodeProfile(profile,captureRun()),loaded,restored);
 assert(loaded.stock==profile.stock&&unpack(restored,true)&&ranks[FieldCoil]==1);
 profile=stored;
 puts("Wallet, partial spending, duplicate reward protection and checkpoint envelope verified.");
 // Produced by captureRun() at 0390f4a, before introducing the extended ranks.
 std::ifstream file("tools/fixtures/v17-major-pending.run",std::ios::binary);
 Bytes historical{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
 // Pre-v24 saves keep their XP but adopt the current level curve.
 assert(unpack(historical,true)&&g.mode==2&&g.level==8&&g.xp==21&&g.goal==levelGoal(8));
 assert(offers[0]==Boots&&rankOf(Aftershock)==2&&marks==27&&hasRelic(LongStep));
 assert(rankOf(GrandArsenal)==0&&banishedUpgrades[WideSweep]&&runDifficulty==2&&court.seed==717);
 pick(0);
 assert(g.mode==1&&rankOf(Boots)==2&&g.xp==21-levelGoal(8)&&g.level==9);
 assert(unpack(captureRun(),true)&&g.level==9&&rankOf(Boots)==2);
 puts("Actual v17 pending hand and XP overflow survive migration and a second save.");

}
