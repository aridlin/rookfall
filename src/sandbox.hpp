#pragma once

static bool sandboxShortcut=false,sandboxInvincible=false;
static int sandboxCategory=0,sandboxSelection=0;
static const char* sandboxFeedback=nullptr;
static constexpr const char* sandboxTabs[]={"TOOLS","UPGRADES","RELICS"};
static constexpr const char* sandboxTools[]={
 "RESTORE HEALTH","+100 ZŁ","+1 LEVEL","ADD ONE SEAL","SPAWN A PIECE",
 "NEXT FLOOR","INVULNERABILITY"
};
static bool sandboxAvailable(){
 return sandboxShortcut||(profile.awards&sandboxEarned)||
  std::any_of(profile.history.begin(),profile.history.end(),[](const RunRecord& run){
   return run.result==RunResult::Victory&&run.difficulty==maximumDifficulty;
  });
}
static int sandboxOptions(){
 return sandboxCategory==0?int(std::size(sandboxTools)):sandboxCategory==1?int(UpgradeCount):int(RelicCount);
}
static const CounterOffer& sandboxCounterRelic(int id){
 return *std::find_if(std::begin(counterOffers),std::end(counterOffers),[id](const CounterOffer& offer){
  return offer.relic==id;
 });
}
static const char* sandboxOptionName(){
 if(sandboxCategory==0)return sandboxTools[sandboxSelection];
 if(sandboxCategory==1)return catalog[sandboxSelection].title;
 return sandboxSelection<CounterRatchet?relics[sandboxSelection].name:sandboxCounterRelic(sandboxSelection).name;
}
static void setSandboxRank(int id,int rank){
 if(id<3)g.levels[id]=float(rank);
 else ranks[id]=rank;
}
static bool sandboxGrantUpgrade(int id){
 const auto& entry=catalog[id];
 if(id==Recovery){g.hp=float(court.maxHP());return true;}
 if(rankOf(id)>=rankLimit(id))return false;
 if(id==GrandArsenal){
  if(!compatibleUpgrade(id))return false;
  applyLevelReward(id);return true;
 }
 if(entry.requires>=0&&!rankOf(entry.requires)&&!sandboxGrantUpgrade(entry.requires))return false;
 if(!canEquipUpgrade(id)){
  // Keep the weapon currently animating, and replace the last other equipped slot.
  for(int slot=weaponKinds-1;slot>=0;--slot){
   int weapon=weaponUpgradeIds[slot];
   if(slot==int(g.weapon)||rankOf(weapon)==0)continue;
   setSandboxRank(weapon,0);cool[slot]=0;
   for(int perk=0;perk<UpgradeCount;++perk)if(catalog[perk].requires==weapon)setSandboxRank(perk,0);
   break;
  }
 }
 if(int conflict=competingUpgrade(id);conflict>=0)setSandboxRank(conflict,0);
 setSandboxRank(id,rankOf(id)+1);
 if(id==Kukirin){disabledLoadout&=~scooterDisabled;mountScooter();}
 if(id==Pomeranian){disabledLoadout&=~kikoDisabled;callPomeranian();}
 return true;
}
static void sandboxGrant(){
 sandboxFeedback="APPLIED";
 if(sandboxCategory==1){
  if(!sandboxGrantUpgrade(sandboxSelection))sandboxFeedback=sandboxSelection==GrandArsenal&&!rankOf(GrandArsenal)?
   "EQUIP THREE WEAPONS TO COMMISSION A FOURTH":"AT MAX RANK";
 }else if(sandboxCategory==2){
  int id=sandboxSelection;
  if(id==IronSigil)court.temper++;
  else if(id==Heartwood){court.vitality++;g.hp=float(court.maxHP());}
  else if(id==Lodestone)court.magnet++;
  else{
   if(id==CounterKnuckle)carriedRelics&=~(1u<<CounterLongglass);
   if(id==CounterLongglass)carriedRelics&=~(1u<<CounterKnuckle);
   carriedRelics|=1u<<id;
  }
 }else switch(sandboxSelection){
 case 0:g.hp=float(court.maxHP());break;
 case 1:earnMarks(100);break;
 case 2:g.xp=std::max(g.xp,g.goal);break;
 case 3:if(!court.summoned)creditSeal();else sandboxFeedback="BOSS ALREADY SUMMONED";break;
 case 4:addUnit();break;
 case 5:advanceFloor();pauseGame();rig.reset();break;
 case 6:sandboxInvincible=!sandboxInvincible;sandboxFeedback=sandboxInvincible?"INVULNERABLE":"VULNERABLE";break;
 }
 renderRequested=worldUploadNeeded=true;
}
