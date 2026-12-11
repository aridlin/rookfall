#pragma once

enum Relic { IronSigil, Heartwood, Lodestone, ClockSpring, LongStep, QuietBell,
             KingBrand, RedThread, AmberVial, CounterRatchet, CounterLocket, CounterKnuckle,
             CounterLongglass, CounterSpine, CounterDividend, CounterPunchDie, CounterBridgeCoil,
             CounterTriage, CounterEscapement, CounterBearing, CounterChit, CounterMirror, CounterMortar, CounterReclaimer,
             CounterExitStamp, CounterCatchSpring, CounterDeadbolt, CounterBreakawayPin, RelicCount };
struct RelicInfo { const char* name; const char* detail; int icon; };
static constexpr RelicInfo relics[]={
 {"IRON SIGIL","+1 DAMAGE TO EVERY WEAPON",Aftershock},
 {"HEARTWOOD CORE","+2 MAX HEALTH",Plating},
 {"CROWN LODESTONE","PULL SHARDS AND SEALS FARTHER",FieldCoil},
 {"BRASS CLOCKSPRING","-18% MELEE, CARDS, YO-YO AND RIVET RELOAD",Spring},
 {"LONG STEP KEY","CASTLE ONE THIRD FARTHER",QuickCastle},
 {"QUIET BELL","GUARD / BLOCK SILENCES NEARBY WIND-UPS",Grounding},
 {"KING'S BRAND","+2 DAMAGE AGAINST BOSSES",CrownBreaker},
 {"RED THREAD","+2 XP WHEN CASTLING CHECKS A FOE",Piercing},
 {"AMBER VIAL","HEAL 3 HP BETWEEN FLOORS",PatchKit}
};
static constexpr uint32_t relicMask=(1u<<RelicCount)-1;
static uint32_t carriedRelics=0;
static bool hasRelic(Relic id){return (carriedRelics&(1u<<id))!=0;}
static int relicOffer(unsigned seed,int slot){
 // Rotate the list each floor. The same saved crown always offers the same relics.
 constexpr int crownRelicCount=CounterRatchet;
 unsigned start=(seed>>8)%crownRelicCount;
 for(unsigned offset=0;offset<crownRelicCount;++offset){
  int id=int((start+offset)%crownRelicCount);
  if(id==Heartwood&&whiteDeal==WhiteDeal::ThreeHearts)continue;
  if(id>=ClockSpring&&hasRelic(Relic(id)))continue;
  if(ridingScooter()&&(id==LongStep||id==RedThread))continue;
  if(slot--==0)return id;
 }
 return IronSigil;
}
