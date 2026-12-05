#pragma once
enum Upgrade { Hammer, Chair, Cards, Boots, Spring, Plating, Aftershock, WideSweep, SplitDeck, Piercing, Recovery, SteelSpool, LongString, RatchetReturn, QuickCastle, MintDies, PatchKit, FieldCoil, Grounding, CrownBreaker, UpgradeCount };
enum class Rarity { Standard, Rare, Royal };
struct UpgradeInfo {
 const char* title;
 const char* detail;
 int cap,requires;
 Rarity rarity=Rarity::Standard;
};
static constexpr UpgradeInfo catalog[]={
 {"PNEUMATIC HAMMER","HEAVY STRIKE AND LAUNCH",5,-1},{"STEEL CHAIR","SWEEP AND SHOVE A CROWD",5,-1},
 {"THROWING CARDS","FAN OF RICOCHETING CARDS",5,-1},{"FELT SOLES","MOVE 12 PERCENT FASTER",3,-1},
 {"RETURN SPRING","ALL WEAPONS RECHARGE FASTER",3,-1},{"CASTLING GUARD","BLOCK A HIT / THEN RECHARGE",1,-1,Rarity::Rare},
 {"AFTERSHOCK","HAMMER ECHOES A SECOND HIT",2,Hammer,Rarity::Rare},{"WIDE HINGE","CHAIR SWINGS A WIDER ARC",2,Chair},
 {"SPLIT DECK","TWO EXTRA CARDS PER VOLLEY",2,Cards},{"MARKED CARDS","CARDS PIERCE ONE MORE PIECE",2,Cards},
 {"FIELD REPAIR","RESTORE THREE HEALTH",0,-1},
 {"STEEL YO-YO","CUT A LANE OUT AND BACK",4,-1},
 {"LONG STRING","THROW THE YO-YO FARTHER",2,SteelSpool},
 {"RATCHET RETURN","HARDER HIT ON THE WAY BACK",2,SteelSpool,Rarity::Rare},
 {"QUICK CASTLE","CASTLE COOLDOWN DOWN 15 PCT",3,-1},
 {"HARDENED DIES","MINT CHARGES 30 PCT FASTER",2,-1,Rarity::Rare},
 {"PATCH KIT","REPAIR DROPS HEAL 1 MORE HP",2,-1},
 {"FIELD COIL","PULL DROPS FROM FARTHER AWAY",2,-1},
 {"GROUNDING STRAP","GUARD RECHARGES 2 SEC SOONER",2,Plating,Rarity::Rare},
 {"CROWN BREAKER","+1 DAMAGE TO BOSSES",2,-1,Rarity::Royal}
};
// Starter slots stay compact; upgrade IDs are stable across save versions.
static constexpr int SpoolSlot=3;
static bool spoolUnlocked=false;
static int offers[3], previousOffers[3],ranks[UpgradeCount];
static int rankOf(int id){return id<3?int(g.levels[id]):ranks[id];}
static bool bankShotUnlocked(){return rankOf(Cards)>=3&&rankOf(Piercing)>=1;}
static const char* detailOf(int id){
 if(id==Piercing&&!bankShotUnlocked())return "PIERCE +1 / BANK SHOT AT CARDS 3";
 if(id==Cards&&rankOf(Cards)>=2&&!bankShotUnlocked())return "BANK SHOT / CARDS 3 + MARKED CARDS";
 if(id<3&&rankOf(id)>0)return id==Cards?"FASTER VOLLEYS / MORE DAMAGE":"FASTER SWINGS / MORE REACH";
 if(id==SteelSpool&&rankOf(id)>0)return "FASTER THROWS / HARDER HITS";
 return catalog[id].detail;
}
static void draft(){
 int pool[UpgradeCount],n=0;
 for(int id=0;id<UpgradeCount;id++){
  const auto& opt=catalog[id];
  if(id==SteelSpool&&!spoolUnlocked&&!ranks[SteelSpool])continue;
  if(id==Recovery){if(g.hp<=3)pool[n++]=id;continue;}
  if(rankOf(id)<opt.cap&&(opt.requires<0||rankOf(opt.requires)>0))pool[n++]=id;
 }
 // Shuffle each rarity and prefer fresh cards within it. One weighted
 // rarity roll per slot keeps standard gear frequent even in short runs.
 for(int i=n-1;i>0;i--)std::swap(pool[i],pool[int(random01()*(i+1))]);
 auto fresh=[](int id){return std::find(previousOffers,previousOffers+3,id)==previousOffers+3;};
 std::stable_partition(pool,pool+n,fresh);
 for(int i=0;i<3;i++){
  offers[i]=-1;
  if(!n)continue;
  const float roll=random01();
  const float royalChance=g.level>=3?.09f:.028f;
  Rarity wanted=roll<royalChance?Rarity::Royal:roll<.34f?Rarity::Rare:Rarity::Standard;
  int* first=std::find_if(pool,pool+n,[wanted](int id){return catalog[id].rarity==wanted;});
  if(first==pool+n)first=pool;
  offers[i]=*first;
  std::move(first+1,pool+n,first);
  --n;
 }
 if(offers[0]<0)offers[0]=Recovery;
 std::copy(offers,offers+3,previousOffers);
}
