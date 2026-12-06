#pragma once
#include <bitset>
enum Upgrade { Hammer, Chair, Cards, Boots, Spring, Plating, Aftershock, WideSweep, SplitDeck, Piercing, Recovery, SteelSpool, LongString, RatchetReturn, QuickCastle, MintDies, PatchKit, FieldCoil, Grounding, CrownBreaker, PileDriver, Counterweight, StraightFlush, ShortReel, RivetGun, BoredBarrel, PneumaticBolt, Counterplay, Overclock, Kukirin, Pomeranian, ArcLance, ArcBridge, ArcFocus, Bomb, UpgradeCount };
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
 {"FIELD REPAIR","RESTORE TWO HEALTH",0,-1},
 {"STEEL YO-YO","CUT A LANE OUT AND BACK",4,-1},
 {"LONG STRING","THROW THE YO-YO FARTHER",2,SteelSpool},
 {"RATCHET RETURN","HARDER HIT ON THE WAY BACK",2,SteelSpool,Rarity::Rare},
 {"QUICK CASTLE","CASTLE COOLDOWN DOWN 15 PCT",3,-1},
 {"HARDENED DIES","MINT CHARGES 30 PCT FASTER",2,-1,Rarity::Rare},
 {"PATCH KIT","REPAIR DROPS HEAL 1 MORE HP",2,-1},
 {"FIELD COIL","PULL SHARDS AND SEALS FARTHER",2,-1},
 {"GROUNDING STRAP","GUARD RECHARGES 2 SEC SOONER",2,Plating,Rarity::Rare},
 {"CROWN BREAKER","+1 DAMAGE TO BOSSES",2,-1,Rarity::Royal},
 {"PILE DRIVER","NARROW HAMMER / +3 DIRECT HIT",1,Hammer,Rarity::Rare},
 {"COUNTERWEIGHT","NARROW CHAIR / +2 DAMAGE",1,Chair,Rarity::Rare},
 {"STRAIGHT FLUSH","TIGHT VOLLEY / EXTRA PIERCE",1,Cards,Rarity::Rare},
 {"SHORT REEL","SHORT THROW / HARD RETURN",1,SteelSpool,Rarity::Rare},
 {"RIVET GUN","QUICK AUTO-AIMED STRAIGHT SHOT",4,-1},
 {"BORED BARREL","PIERCE UP TO THREE TARGETS",1,RivetGun,Rarity::Rare},
 {"PNEUMATIC BOLT","HARDER, LONGER SHOT / SLOWER RELOAD",1,RivetGun,Rarity::Rare},
 {"COUNTERPLAY","CASTLE CHECKS READY WEAPONS",1,QuickCastle,Rarity::Royal},
 {"OVERCLOCK","ATTACK FASTER / SLOWER CASTLE",1,Spring,Rarity::Royal},
 {"KUKIRIN","ALWAYS ROLLING / REPLACES CASTLE",1,-1,Rarity::Royal},
 {"KIKO™","POMERANIAN / FETCHES XP, SEALS AND REPAIRS",1,-1,Rarity::Rare},
 {"ARC LANCE","HOLDS A BEAM ON ONE PIECE",4,-1},
 {"BRIDGE COIL","ARC JUMPS TO ONE NEARBY PIECE",1,ArcLance,Rarity::Rare},
 {"HOT FOCUS","LATE PULSES DEAL AN EXTRA HIT",1,ArcLance,Rarity::Rare},
 {"BOMB","SPACE TWICE / DOUBLE-TAP FOR A WIDE BLAST",3,-1}
};
// Starter slots stay compact; upgrade IDs are stable across save versions.
static constexpr int SpoolSlot=3,RivetSlot=4,ArcSlot=5,BombSlot=6,weaponKinds=7;
static bool spoolUnlocked=false;
static int offers[3], previousOffers[3],ranks[UpgradeCount];
static constexpr int banishesPerRun=3;
static_assert(UpgradeCount<64);
static std::bitset<64> banishedUpgrades;
static int banishesLeft(){return banishesPerRun-int(banishedUpgrades.count());}
static int rankOf(int id){return id<3?int(g.levels[id]):ranks[id];}
static constexpr int weaponSlotLimit=3;
static constexpr int weaponUpgradeIds[]={Hammer,Chair,Cards,SteelSpool,RivetGun,ArcLance,Bomb};
static bool canEquipUpgrade(int id){
 if(std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)==std::end(weaponUpgradeIds)||rankOf(id)>0)return true;
 return std::count_if(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),[](int weapon){return rankOf(weapon)>0;})<weaponSlotLimit;
}
static int competingUpgrade(int id){
 constexpr int forks[][2]={{Aftershock,PileDriver},{WideSweep,Counterweight},{SplitDeck,StraightFlush},{LongString,ShortReel},{BoredBarrel,PneumaticBolt},{ArcBridge,ArcFocus},{Counterplay,Overclock}};
 for(const auto& fork:forks){
  if(id==fork[0])return fork[1];
  if(id==fork[1])return fork[0];
 }
 return -1;
}
static bool counterExclusive(int id){return id==Kukirin||id==Pomeranian;}
static constexpr uint8_t scooterDisabled=1,kikoDisabled=2,loadoutMask=scooterDisabled|kikoDisabled;
static uint8_t disabledLoadout=0;
static bool ridingScooter(){return ranks[Kukirin]>0&&!(disabledLoadout&scooterDisabled);}
static bool kikoActive(){return ranks[Pomeranian]>0&&!(disabledLoadout&kikoDisabled);}
static bool compatibleUpgrade(int id){
 if(ridingScooter()&&(id==QuickCastle||id==Counterplay))return false;
 int competing=competingUpgrade(id);
 return competing<0||rankOf(competing)==0;
}
static bool bankShotUnlocked(){return rankOf(Cards)>=3&&rankOf(Piercing)>=1;}
static const char* detailOf(int id){
 if(id==Boots&&ridingScooter())return "RIDE 6 PERCENT FASTER";
 if(id==Overclock&&ridingScooter())return "ATTACK FASTER";
 if(id==Piercing&&!bankShotUnlocked())return "PIERCE +1 / BANK SHOT AT CARDS 3";
 if(id==Cards&&rankOf(Cards)>=2&&!bankShotUnlocked())return "BANK SHOT / CARDS 3 + MARKED CARDS";
 if(id<3&&rankOf(id)>0)return id==Cards?"FASTER VOLLEYS / MORE DAMAGE":"FASTER SWINGS / MORE REACH";
 if(id==SteelSpool&&rankOf(id)>0)return "FASTER THROWS / HARDER HITS";
 return catalog[id].detail;
}
static void draft(int replace=-1){
 int pool[UpgradeCount],n=0;
 for(int id=0;id<UpgradeCount;id++){
  if(counterExclusive(id)||banishedUpgrades[id])continue;
  if(replace>=0&&std::find(offers,offers+3,id)!=offers+3)continue;
  const auto& opt=catalog[id];
  if(id==SteelSpool&&!spoolUnlocked&&!ranks[SteelSpool])continue;
  if(id==Recovery){if(g.hp<=3)pool[n++]=id;continue;}
  if(compatibleUpgrade(id)&&canEquipUpgrade(id)&&rankOf(id)<opt.cap&&(opt.requires<0||rankOf(opt.requires)>0))pool[n++]=id;
 }
 // Shuffle each rarity and prefer fresh cards within it. One weighted
 // rarity roll per slot keeps standard gear frequent even in short runs.
 for(int i=n-1;i>0;i--)std::swap(pool[i],pool[int(random01()*(i+1))]);
 auto fresh=[](int id){return std::find(previousOffers,previousOffers+3,id)==previousOffers+3;};
 std::stable_partition(pool,pool+n,fresh);
 for(int i=0;i<3;i++){
  if(replace>=0&&i!=replace)continue;
  offers[i]=-1;
  if(!n)continue;
  const float roll=random01();
  const float royalChance=g.level>=3?.09f:.028f;
  Rarity wanted=roll<royalChance?Rarity::Royal:roll<.34f?Rarity::Rare:Rarity::Standard;
  auto supportsBuild=[](int id){
   return catalog[id].requires>=0||
          (rankOf(id)>0&&std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)!=std::end(weaponUpgradeIds));
  };
  int* first=std::find_if(pool,pool+n,[&](int id){return catalog[id].rarity==wanted&&(i!=0||supportsBuild(id));});
  if(first==pool+n&&i==0)first=std::find_if(pool,pool+n,supportsBuild);
  if(first==pool+n)first=std::find_if(pool,pool+n,[wanted](int id){return catalog[id].rarity==wanted;});
  if(first==pool+n)first=pool;
  offers[i]=*first;
  std::move(first+1,pool+n,first);
  --n;
 }
 if(std::all_of(offers,offers+3,[](int id){return id<0;}))offers[0]=Recovery;
 std::copy(offers,offers+3,previousOffers);
}
