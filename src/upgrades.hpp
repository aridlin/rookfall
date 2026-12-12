#pragma once
#include <bitset>
enum Upgrade { Hammer, Chair, Cards, Boots, Spring, Plating, Aftershock, WideSweep, SplitDeck, Piercing, Recovery, SteelSpool, LongString, RatchetReturn, QuickCastle, MintDies, PatchKit, FieldCoil, Grounding, CrownBreaker, PileDriver, Counterweight, StraightFlush, ShortReel, RivetGun, BoredBarrel, PneumaticBolt, Counterplay, Overclock, Kukirin, Pomeranian, ArcLance, ArcBridge, ArcFocus, Bomb, BellowsBomb, PercussionFuse, GrandArsenal, SealShunt, BlastSpring, ChargeDie, UpgradeCount };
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
 {"RETURN SPRING","MELEE, CARDS, YO-YO AND RIVETS RELOAD FASTER",3,-1},{"CASTLING GUARD","BLOCK A HIT / THEN RECHARGE",1,-1,Rarity::Rare},
 {"AFTERSHOCK","HAMMER ECHOES A SECOND HIT",2,Hammer,Rarity::Rare},{"WIDE HINGE","CLEAR A FULL CIRCLE AROUND THE ROOK",2,Chair,Rarity::Rare},
 {"SPLIT DECK","FIRST BANK SPLITS THE CENTRE CARD",2,Cards,Rarity::Rare},{"MARKED CARDS","CARDS PIERCE ONE MORE PIECE",2,Cards},
 {"FIELD REPAIR","RESTORE TWO HEALTH",0,-1},
 {"STEEL YO-YO","CUT A LANE OUT AND BACK",4,-1},
 {"LONG STRING","LONG CAST / WIDE RETURN CATCH",2,SteelSpool,Rarity::Rare},
 {"RATCHET RETURN","RETURN HITS HARDER AND HAULS PIECES IN",2,SteelSpool,Rarity::Rare},
 {"QUICK CASTLE","CASTLE COOLDOWN DOWN 15 PCT",3,-1},
 {"HARDENED DIES","MINT CHARGES 30 PCT FASTER",2,-1,Rarity::Rare},
 {"PATCH KIT","REPAIR DROPS HEAL 1 MORE HP",2,-1},
 {"FIELD COIL","PULL SHARDS AND SEALS FARTHER",2,-1},
 {"GROUNDING STRAP","GUARD RECHARGES 2 SEC SOONER",2,Plating,Rarity::Rare},
 {"CROWN BREAKER","BREAK ROYAL ATTACKS AT HALF HEALTH",2,-1,Rarity::Royal},
 {"PILE DRIVER","DRIVE ONE PIECE THROUGH THE NEXT",1,Hammer,Rarity::Rare},
 {"COUNTERWEIGHT","FOLD A CROWD INTO ONE FIRING LANE",1,Chair,Rarity::Rare},
 {"STRAIGHT FLUSH","TIGHT VOLLEY / EXTRA PIERCE",1,Cards,Rarity::Rare},
 {"SHORT REEL","SHORT THROW / SNARE AT THE TURN",1,SteelSpool,Rarity::Rare},
 {"RIVET GUN","QUICK AUTO-AIMED STRAIGHT SHOT",4,-1},
 {"BORED BARREL","PIERCE UP TO THREE TARGETS",1,RivetGun,Rarity::Rare},
 {"PNEUMATIC BOLT","NAIL PIECES TO NEARBY WALLS",1,RivetGun,Rarity::Rare},
 {"COUNTERPLAY","CASTLE CHECK REARMS GUNS, BOMB AND GUARD",1,QuickCastle,Rarity::Royal},
 {"OVERCLOCK","DOUBLE STRIKES / SLOWER CASTLE",1,Spring,Rarity::Royal},
 {"KUKIRIN","STEER LEFT / RIGHT. REPLACES CASTLE.",1,-1,Rarity::Royal},
 {"KIKO™","POMERANIAN / FETCHES XP, SEALS AND REPAIRS",1,-1,Rarity::Rare},
 {"ARC LANCE","HOLDS A BEAM ON ONE PIECE",4,-1},
 {"BRIDGE COIL","ARC JUMPS TO ONE NEARBY PIECE",1,ArcLance,Rarity::Rare},
 {"HOT FOCUS","EVERY FIFTH PULSE BREAKS A CHARGE",1,ArcLance,Rarity::Rare},
 {"BOMB","SPACE TWICE / DOUBLE-TAP FOR A WIDE BLAST",3,-1},
 {"BELLOWS BOMB","PULL THE CROWD IN BEFORE THE BLAST",1,Bomb,Rarity::Rare},
 {"PERCUSSION FUSE","COUNTER A WIND-UP / QUICK BLAST AND RELOAD",1,Bomb,Rarity::Rare},
 {"GRAND ARSENAL","FIT AND EQUIP A FOURTH WEAPON",1,-1,Rarity::Royal},
 {"SEAL SHUNT","BANKING A SEAL CANCELS NEARBY ENEMY ATTACKS",1,-1,Rarity::Rare},
 {"BLAST SPRING","CANCEL TWO ATTACKS WITH ONE BOMB / CASTLE READY",1,Bomb,Rarity::Rare},
 {"CHARGE DIE","CASTLE CHECKS REARM YOUR HAMMER",1,Hammer,Rarity::Rare}
};
static_assert(std::size(catalog)==UpgradeCount);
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
static int equippedWeaponCount(){
 return std::count_if(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),[](int id){return rankOf(id)>0;});
}
static int weaponCapacity(){return weaponSlotLimit+int(rankOf(GrandArsenal)>0);}
static bool canEquipUpgrade(int id){
 return std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)==std::end(weaponUpgradeIds)||
        rankOf(id)>0||equippedWeaponCount()<weaponCapacity();
}
// The issue shown on the card must stay fixed while an online player defers
// the draft. Read only their committed loadout when choosing a complement.
static int arsenalCommission(){
 const int complement=ranks[Counterweight]?RivetGun:
     ranks[BoredBarrel]||ranks[ArcBridge]||ranks[StraightFlush]?Chair:
     ranks[ShortReel]||ranks[BellowsBomb]?ArcLance:Bomb;
 const int priority[]={complement,Bomb,ArcLance,RivetGun,Cards,SteelSpool,Chair,Hammer};
 for(int id:priority){
  if(!rankOf(id)&&!banishedUpgrades[id]&&(id!=SteelSpool||spoolUnlocked))return id;
 }
 return -1;
}
static int competingUpgrade(int id){
 constexpr int forks[][2]={{Aftershock,PileDriver},{WideSweep,Counterweight},{SplitDeck,StraightFlush},{LongString,ShortReel},{BoredBarrel,PneumaticBolt},{ArcBridge,ArcFocus},{BellowsBomb,PercussionFuse},{Counterplay,Overclock}};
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
 if(id==GrandArsenal)return equippedWeaponCount()==weaponSlotLimit&&arsenalCommission()>=0;
 if(ridingScooter()&&(id==QuickCastle||id==Counterplay||id==BlastSpring||id==ChargeDie))return false;
 if((id==SealShunt||id==ChargeDie)&&g.level<6)return false;
 int competing=competingUpgrade(id);
 return competing<0||rankOf(competing)==0;
}
static bool bankShotUnlocked(){return rankOf(Cards)>=3&&rankOf(Piercing)>=1;}
static const char* detailOf(int id){
 if(id==Recovery)return "HEAL TWO / AT FULL HEALTH GAIN 1 ZŁ";
 if(id==Boots&&ridingScooter())return "RIDE 6 PERCENT FASTER";
 if(id==Overclock&&ridingScooter())return "DOUBLE STRIKES";
 if(id==GrandArsenal){
  const int issued=arsenalCommission();
  if(issued>=0){
   static char text[64];
   std::snprintf(text,sizeof text,"FOURTH WEAPON / %s",catalog[issued].title);
   return text;
  }
 }
 if(id==CrownBreaker&&rankOf(id)>0)return "BREAK ROYAL ATTACKS EACH THIRD OF BOSS HP";
 if(id==Piercing&&!bankShotUnlocked())return "PIERCE +1 / BANK SHOT AT CARDS 3";
 if(id==Cards&&rankOf(Cards)>=2&&!bankShotUnlocked())return "BANK SHOT / CARDS 3 + MARKED CARDS";
 if(id<3&&rankOf(id)>0)return id==Cards?"FASTER VOLLEYS / MORE DAMAGE":"FASTER SWINGS / MORE REACH";
 if(id==SteelSpool&&rankOf(id)>0)return "FASTER THROWS / HARDER HITS";
 return catalog[id].detail;
}
static constexpr int majorInterval=5;
static int nextMajorLevel(int level){
 return level<2?2:(level/majorInterval+1)*majorInterval;
}
// The surcharge bends gently between the opening and Endless. It approaches
// one extra XP per level in the tail and never grows exponentially.
static constexpr int curveKnee=24,levelLimit=1000000;
static constexpr int levelGoal(int level){
 const int64_t n=std::clamp(level,1,levelLimit)-1;
 return int(3+2*n+n*n/(n+curveKnee));
}
static int lastMinorUpgrade=-1;
static unsigned minorGrantSerial=0;

static bool isWeaponUpgrade(int id){
 return std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)!=std::end(weaponUpgradeIds);
}
static bool guardEquipped();
static bool rankAvailable(int id){
 const auto& item=catalog[id];
 return !counterExclusive(id)&&!banishedUpgrades[id]&&rankOf(id)<item.cap&&
        (id!=SteelSpool||spoolUnlocked||rankOf(id)>0)&&
        (item.requires<0||rankOf(item.requires)>0||(id==Grounding&&guardEquipped()))&&
        canEquipUpgrade(id)&&compatibleUpgrade(id);
}
static bool chassisUpgrade(int id){
 return id==Boots||id==Spring||id==QuickCastle||id==FieldCoil||id==PatchKit||id==Grounding||id==MintDies||(id==Plating&&guardEquipped());
}
#include "evolutions.hpp"
static bool majorEligible(int id){
 if(id==Recovery)return g.hp>0&&g.hp<=3;
 return rankAvailable(id)&&((!chassisUpgrade(id)&&rankOf(id)==0)||finishesRecipes(id));
}
static bool keepsWeaponCount(int id){
 return id>=0&&id!=GrandArsenal&&(!isWeaponUpgrade(id)||rankOf(id)>0);
}
static bool keepSoloDraftRoute(int replacement=2){
 if(equippedWeaponCount()!=1||std::none_of(offers,offers+3,[](int id){return id>=0;})||
    std::any_of(offers,offers+3,keepsWeaponCount))return false;
 // Prefer improving the equipped weapon, then an available support rank.
 // Field Repair also remains pickable at full health when every rank is capped.
 int support=Recovery;
 for(int id=0;id<UpgradeCount;++id){
  if(!keepsWeaponCount(id)||!rankAvailable(id))continue;
  if(isWeaponUpgrade(id)){support=id;break;}
  if(support==Recovery)support=id;
 }
 auto blank=std::find(offers,offers+3,-1);
 if(blank!=offers+3)*blank=support;
 else offers[replacement]=support;
 return true;
}
static bool draft(int replace=-1,bool repairFallback=true){
 int pool[UpgradeCount],n=0;
 for(int id=0;id<UpgradeCount;id++){
  if(!majorEligible(id))continue;
  if(replace>=0&&std::find(offers,offers+3,id)!=offers+3)continue;
  pool[n++]=id;
 }
 for(int i=n-1;i>0;i--)std::swap(pool[i],pool[int(random01()*(i+1))]);
 auto fresh=[](int id){return std::find(previousOffers,previousOffers+3,id)==previousOffers+3;};
 std::stable_partition(pool,pool+n,fresh);
 for(int i=0;i<3;i++){
  if(replace>=0&&i!=replace)continue;
  offers[i]=-1;
  if(!n)continue;
  // A specialization, an open weapon slot, and a wild card. All seats
  // consume the same simulation RNG when the room replays a draft.
  bool royal=i==2&&int(g.level)+1>=majorInterval&&random01()<.22f;
  auto preferred=[&](int id){
   if(i==0)return catalog[id].requires>=0&&catalog[id].rarity!=Rarity::Royal;
   if(i==1)return isWeaponUpgrade(id)&&!rankOf(id);
   return (catalog[id].rarity==Rarity::Royal)==royal;
  };
  // Keep the specialization and open-slot picks. Use the ordinary wild
  // card for a finishing ingredient, rotating past recently declined ones.
  auto* chosen=pool+n;
  if(i==2&&!royal)chosen=std::find_if(pool,pool+n,[&](int id){return fresh(id)&&finishesRecipes(id);});
  if(chosen==pool+n)chosen=std::find_if(pool,pool+n,preferred);
  if(chosen==pool+n)chosen=std::find_if(pool,pool+n,[](int id){return catalog[id].rarity!=Rarity::Royal;});
  if(chosen==pool+n)chosen=pool;
  offers[i]=*chosen;
  std::move(chosen+1,pool+n,chosen);--n;
 }
 // A banish can consume the final candidate. The outstanding level must
 // remain redeemable, even if health recovered during an online draft.
 if(repairFallback&&std::all_of(offers,offers+3,[](int id){return id<0;}))offers[0]=Recovery;
 keepSoloDraftRoute(replace<0?2:replace);
 std::copy(offers,offers+3,previousOffers);
 return std::any_of(offers,offers+3,[](int id){return id>=0;});
}
