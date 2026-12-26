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
static UpgradeFitHistory upgradeFit,guestUpgradeFit;

static int brassRating(int id){
 const float missing=std::clamp(1.f-g.hp/std::max(1,court.maxHP()),0.f,1.f);
 if(id==Recovery){
  if(g.hp<=1.f||missing>=.72f)return 4;
  return missing>=.44f?3:missing>0?2:1;
 }
 const auto& history=guestFighterActive?guestUpgradeFit:upgradeFit;
 const float pressure=history.pressure(),combat=history.combatGap();
 const float danger=std::clamp(.65f*pressure+.70f*missing,0.f,1.f);
 const int slots=equippedWeaponCount();
 const int highest=std::max({rankOf(Hammer),rankOf(Chair),rankOf(Cards),rankOf(SteelSpool),rankOf(RivetGun),rankOf(ArcLance),rankOf(Bomb)});
 float score=2.f;
 switch(id){
 case PatchKit:score=1.35f+2.9f*danger;break;
 case Plating:case Grounding:score=1.6f+2.7f*danger;break;
 case Boots:case QuickCastle:score=2.05f+1.65f*danger;break;
 case CrownBreaker:score=court.summoned&&!court.defeated?3.7f:2.6f+.7f*danger;break;
 case Counterplay:score=2.2f+.4f*std::min(3u,castleChecks)+.65f*guardEquipped()+.5f*(ranks[Bomb]>0);break;
 case GrandArsenal:score=3.f+.9f*combat;break;
 case Counterweight:case PileDriver:
  score=2.5f+.9f*(ranks[BoredBarrel]||ranks[ArcBridge]||ranks[StraightFlush])+.65f*combat;break;
 case BoredBarrel:case ArcBridge:case StraightFlush:
  score=2.6f+.9f*(ranks[Counterweight]||ranks[BellowsBomb]||ranks[ShortReel])+.7f*combat;break;
 case WideSweep:case BellowsBomb:score=2.45f+.8f*danger+.75f*combat;break;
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
 // Credit the immediate second effect only on the pick that enables it.
 if(pairPreview(id))score+=.8f;
 return std::clamp(int(std::round(score)),1,4);
}
