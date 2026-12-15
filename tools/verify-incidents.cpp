// Build with -Iinclude and the same SDL/GLES dependencies as verify-enemy-audio.
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
static void verifyPaintedRoutes(int seeds){
 sound=false;sandboxRun=true;
 int walls=0,steps=0,replans=0,maxTri=0;
 for(unsigned seed=1;seed<=unsigned(seeds);++seed){
  start(Hammer,seed);show(Screen::Play);
  waypointGeneration=dungeon.generation;waypointCell=dungeon.queue[dungeon.reachable-1];
  updateLootGuide();auto turns=lootGuide.turns;
  assert(turns.size()>1);bakeGuidePaint();
  assert(lootGuide.paint.size()==turns.size()-1);
  int triangles=0;
  for(auto& batch:lootGuide.paint)triangles+=batch.mesh.size()/3;
  maxTri=std::max(maxTri,triangles);
  for(unsigned i=1;i<turns.size();i++){
   const auto a=turns[i-1],b=turns[i];GuideWall face;
   if(guideWall(a,b,face)){
    ++walls;float len=glm::length(face.exit-face.entry);assert(len<2.66f);
    for(float t=0;t<=1;t+=.05f){
     auto p=glm::mix(face.entry,face.exit,t);
     auto c=Dungeon::cell(p.x,p.y);
     assert(dungeon.open(c.x,c.z)&&!dungeon.open(c.x+int(std::round(face.outward.x)),c.z+int(std::round(face.outward.y))));
    }
   }
   assert(dungeon.clear(a.x,a.y,b.x,b.y,rookFootprint));
   const int n=int(std::round(glm::distance(a,b)/Dungeon::tile));
   for(int j=0;j<n;++j){
    vec2 p=glm::mix(a,b,float(j)/n);
    g.x=p.x;g.z=p.y;dungeon.updateFlow(g.x,g.z);updateLootGuide();++steps;
    if(lootGuide.turns!=turns)++replans;
   }
  }
  g.x=turns.back().x;g.z=turns.back().y;dungeon.updateFlow(g.x,g.z);updateLootGuide();assert(!hasWaypoint());
 }
 printf("%d steps %d replans %d wall candidates max %d triangles\n",steps,replans,walls,maxTri);assert(!replans);
}

int main(int argc,char** argv){
 sound=false;
 roomStateChanged(RoomWaiting,123456);
 showSocial(Screen::Rooms);
 roomStateChanged(RoomLobby,123456);
 assert(screen==Screen::Rooms&&focused==6&&!lobbyConfirmed);
 invoke(6);assert(lobbyConfirmed);
 roomStateChanged(RoomLobby,123456);
 assert(lobbyConfirmed&&screen==Screen::Rooms);
 roomStateChanged(RoomEnded,0);assert(!lobbyConfirmed);
 show(Screen::Title);
 spoolUnlocked=true;
 for(int slot=0;slot<weaponKinds;slot++){
  start(slot,321);
  const int id=weaponUpgradeIds[slot],support=evolutions[slot].support;
  setSandboxRank(id,3);assert(!evolved(slot));
  setSandboxRank(support,1);assert(!evolvedMask());
  for(int n=0;n<evolutions[slot].quota;n++)creditWeaponKill(slot);
  court.arrival=0;show(Screen::Play);assert(offerEvolution());
  assert(screen==Screen::Evolution&&evolutionSlot==slot);
  invoke(0);assert(!evolved(slot));
  screenAge=.5f;invoke(0);assert(evolvedMask()==(1u<<slot));
  Unit& enemy=units[0];enemy.hp=enemy.maxHp=15;enemy.z=.6f;enemy.wind=.5f;
  switch(slot){
   case Hammer:castleCanCheck=true;checkCharge({0,-.4f});assert(echoAt>0);break;
   case Chair:g.dirZ=-1;assert(strikeMelee(1)&&enemy.hp<15);break;
   case Cards:attack(Cards,0,1);assert(std::count_if(shots,shots+P,[](const Shot& s){return s.life>0;})==7);break;
   case RivetSlot:enemy.kind=2;enemy.phase=-2;fireRivet();assert(enemy.wind==0&&enemy.stun>.8f);break;
   case SpoolSlot:spool.z=.9f;stepSpool(spoolReturn,spoolCatch);assert(enemy.stun>=.55f);break;
   case ArcSlot:arcTarget=0;units[1]=enemy;units[1].x=.3f;arcAge=.6f;assert(arcNeighbor()==-1);arcAge=1.01f;assert(arcNeighbor()==1);break;
   case BombSlot:castleCooldown=2;bomb.age=bombFuse-.01f;stepBomb(.02f);assert(castleCooldown==1);break;
  }
 }
 start(Hammer,44);
 g.levels[Hammer]=3;ranks[Bomb]=3;
 assert(!evolvedMask());
 assert(!majorEligible(QuickCastle)&&rankAvailable(QuickCastle));
 banishedUpgrades.set(QuickCastle);assert(!majorEligible(QuickCastle));
 banishedUpgrades.reset();
 applyLevelReward(QuickCastle);
 assert(!evolvedMask());
 start(Chair,51);g.levels[Chair]=2;ranks[Boots]=1;
 assert(!majorEligible(Chair)&&rankAvailable(Chair)&&!evolved(Chair));
 savedRun=captureRun();const auto original=savedRun;
 profile.brass=127;profile.lifetime.started=11;
 // Simulate a real v5 header followed by the same campaign payload.
 Bytes old=encodeProfile(profile,original);
 old.erase(old.begin()+lifetimeHeaderSize,old.begin()+profileHeaderSize);
 uint32_t header[]={profileWithLifetime,uint32_t(old.size()),0};
 std::memcpy(old.data(),header,sizeof header);header[2]=digest(old);std::memcpy(old.data(),header,sizeof header);
 Profile restored;Bytes run;
 decodeProfile(old,restored,run);assert(run==original&&restored.brass==127&&restored.lifetime.started==11);
 encounters[0]={8,1,3};bankEncounters(profile);clearEncounters();
 assert(careerEntry(0).captures==3);
 encounters[0]={4,2,1};bankEncounters(profile);clearEncounters();
 assert(careerEntry(0).captures==4&&careerEntry(0).lost==3);
 unsigned seenSlots=0;
 for(int page=0;page<=int(std::size(incidents));page++){
  show(Screen::Title);invoke(titleIncidents);indexPage=page;invoke(5);
  assert(inIncident()&&screen==Screen::Play&&evolved(currentIncident().slot));
  assert(court.floor==runFinalFloor&&featuredKind==currentIncident().enemy);
  assert(court.bossPhase()==-currentIncident().boss&&!whitePlaced);
  if(page){assert(!(seenSlots&(1u<<currentIncident().slot)));seenSlots|=1u<<currentIncident().slot;}
  const auto layout=dungeon.floor;const auto state=rng;
  checkpoint(true);assert(original==savedRun);
  for(int tick=0;tick<800;tick++){g.x=tick*.001f;tape.record();}
  assert(tape.count==120&&tape.at(119).rook.x>.78f);
  show(Screen::Over);invoke(2);assert(indexTab==6&&screen==Screen::Index);
  invoke(4);invoke(0);assert(dungeon.floor==layout&&rng==state&&!tape.count);
  auto result=[](){return incidentPage?profile.journal.floors[currentIncident().slot]:profile.journal.daily;};
  incidentTicks=901;finishIncident(true);assert(incidentRecord);
  incidentTicks=942;finishIncident(true);assert(!incidentRecord);
  finishIncident(false);
  assert(result().attempts==3&&result().clears==2&&result().bestTicks==901);
  assert(savedRun==original&&profile.brass==127&&profile.lifetime.started==11);
  decodeProfile(loadedRecord,restored,run);
  assert(restored.journal.enemies[0].captures==4&&run==original);
  if(!page){
   ++incidentDay;finishIncident(false);
   assert(result().attempts==1&&!result().clears&&!result().bestTicks);
  }
  leaveSandbox();assert(!inIncident()&&!featuredKind&&original==savedRun);
 }
 assert(seenSlots==(1u<<weaponKinds)-1);
 const auto journal=profile.journal;
 for(int page=1;page<=int(std::size(incidents));++page){
  for(unsigned mask=1;mask<16;++mask){
   const int wallet=profile.brass,claimed=profile.claimed;
   show(Screen::Title);invoke(titleIncidents);indexPage=page;invoke(6);
   assert(editingChallenge);
   for(int i=0;i<4;i++)if((selectedRules^mask)&(1u<<i))invoke(i==3?6:i+1);
   invoke(5);
   assert(challengeRules==mask&&screen==Screen::Play&&incidentPage==page);
   assert(g.hp==court.maxHP()&&court.maxHP()==(mask&ThinShell?2:6));
   float cooldown=castlePeriod();
   auto seed=rng;int count=spawnCount;
   auto unit=makeReinforcement({1,0});
   challengeRules=0;rng=seed;spawnCount=count;
   auto base=makeReinforcement({1,0});
   assert(unit.hp==(mask&IronRanks?std::ceil(1.5f*base.hp):base.hp));
   assert(cooldown==castlePeriod()*(mask&HeavyCastle?2:1));
   challengeRules=mask;
   finishIncident(false);assert(profile.brass==wallet);
   show(Screen::Over);invoke(0);assert(challengeRules==mask);
   finishIncident(true);finishIncident(true);
   assert(profile.brass==wallet+challengePrize(mask)&&profile.claimed==claimed);
   decodeProfile(loadedRecord,restored,run);
   assert(restored.brass==profile.brass&&run==original&&savedRun==original);
   assert(!std::memcmp(&restored.journal,&journal,sizeof journal));
   leaveSandbox();assert(!challengeRules&&!inIncident());
  }
 }
 puts("105 custom challenges, retries, payouts, journal and campaign isolation passed.");
 for(int page=0;page<int(std::size(enemyEntries));++page){
  show(Screen::Title);invoke(titleIndex);indexPage=page;invoke(5);
  assert(inPractice()&&screen==Screen::Play&&practicePage==page);
  assert(units[enemyEntries[page].tile<0?kingSlot:0].hp>0);
  pauseRun();invoke(2);
  assert(!inPractice()&&screen==Screen::Index&&indexPage==page&&savedRun==original);
 }
 start(Hammer,11);show(Screen::Play);
 g.x=0;g.z=3*Dungeon::tile;setCollectionLayout();
 waypointGeneration=dungeon.generation;
 constexpr int mid=Dungeon::side/2;
 waypointCell=Dungeon::index(mid,mid-3);
 updateLootGuide();
 const auto fixed=lootGuide.turns;
 assert(fixed.size()==2);
 for(int z:{2,1,2,0,-1}){
  g.x=Dungeon::tile;g.z=z*Dungeon::tile;dungeon.updateFlow(g.x,g.z);
  updateLootGuide();assert(fixed==lootGuide.turns);
 }
 g.x=3*Dungeon::tile;dungeon.updateFlow(g.x,g.z);updateLootGuide();
 assert(!lootGuide.turns.empty()&&fixed!=lootGuide.turns);
 assert(lootGuide.turns.front()==guideCellCenter(dungeon.source));
 g.x=0;g.z=-3*Dungeon::tile;dungeon.updateFlow(g.x,g.z);updateLootGuide();
 assert(!hasWaypoint()&&lootGuide.paint.empty()&&lootGuide.turns.empty());
 // Nearer seals don't steal the paint. Collecting one does advance it.
 g.z=0;dungeon.updateFlow(g.x,g.z);
 drops={{Loot::Seal,0,-3*Dungeon::tile,61,1},{Loot::Seal,0,4*Dungeon::tile,61,1}};
 updateLootGuide();
 assert(lootGuide.age>=guideLineDelay&&lootGuide.target.y==drops.front().z);
 g.z=2*Dungeon::tile;dungeon.updateFlow(g.x,g.z);
 updateLootGuide();assert(lootGuide.target.y==drops.front().z);
 drops.erase(drops.begin());updateLootGuide();
 assert(lootGuide.target.y==drops.front().z);
 drops.clear();updateLootGuide();assert(!lootGuide.age);
 verifyPaintedRoutes(argc>1?std::clamp(std::atoi(argv[1]),1,4096):64);
 puts("Practice isolation and fixed, rerouted and completed waypoints passed.");
 puts("Journal migration, personal bests, midnight rollover and campaign bytes verified.");
 puts("Seven evolution effects, tape wrap, retry determinism and campaign isolation passed.");
}
