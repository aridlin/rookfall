#pragma once

// Recent damage and recovery are weighted over roughly half a minute. The
// existing hit count supplies a longer-term signal when resuming an old save.
struct UpgradeFitHistory {
 float damage=0,healed=0,foes=0,captures=0;
 void observe(float dt,int lost,int recovered,int nearby,int taken){
  const float persist=1.f-dt/36.f;
  damage=damage*persist+lost;
  healed=healed*persist+recovered;
  foes=foes*persist+nearby*dt;
  captures=captures*persist+taken;
 }
 float combatGap()const{return std::clamp((foes-8.f-8.f*captures)/25.f,0.f,1.f);}
 float pressure()const{
  float runRate=court.hits*23.f/std::max(30.f,g.clock);
  return std::clamp(std::max(damage-healed*.67f,runRate)/4.f,0.f,1.f);
 }
};
static UpgradeFitHistory upgradeFit;

static int brassRating(int id){
 const float missing=std::clamp(1.f-g.hp/std::max(1,court.maxHP()),0.f,1.f);
 if(id==Recovery){
  if(g.hp<=1.f||missing>=.72f)return 4;
  return missing>=.44f?3:2;
 }
 const float pressure=upgradeFit.pressure(),combat=upgradeFit.combatGap();
 const float danger=std::clamp(.65f*pressure+.70f*missing,0.f,1.f);
 const int slots=std::count_if(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),
   [](int weapon){return rankOf(weapon)>0;});
 const int highest=std::max({rankOf(Hammer),rankOf(Chair),rankOf(Cards),rankOf(SteelSpool),rankOf(RivetGun),rankOf(ArcLance),rankOf(Bomb)});
 float score=2.f;
 switch(id){
 case PatchKit:score=1.35f+2.9f*danger;break;
 case Plating:case Grounding:score=1.6f+2.7f*danger;break;
 case Boots:case QuickCastle:score=2.05f+1.65f*danger;break;
 case CrownBreaker:score=(court.summoned?3.5f:1.9f)+.70f*combat;break;
 case FieldCoil:score=kikoActive()?1.f:2.4f-.8f*danger+(g.level<=3?.35f:0.f);break;
 case MintDies:score=1.f;break;
 case Spring:score=1.8f+.43f*slots+1.15f*combat;break;
 case Overclock:score=2.5f+.31f*slots-.92f*danger+1.23f*combat;break;
 default:{
  bool weapon=std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)!=std::end(weaponUpgradeIds);
  if(weapon)score=(rankOf(id)?2.25f+(rankOf(id)==highest?.52f:0.f):(slots==1?3.1f:2.55f))+1.4f*combat;
  else if(int parent=catalog[id].requires;parent>=0)score=(rankOf(parent)==highest?2.85f:2.20f)+1.2f*combat;
  if((id==Cards&&rankOf(Cards)==2&&rankOf(Piercing)>0)||(id==Piercing&&rankOf(Cards)>=3&&!rankOf(Piercing)))score=4.f;
  break;
 }
 }
 return std::clamp(int(std::round(score)),1,4);
}
