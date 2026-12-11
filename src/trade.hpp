#pragma once

// Marks are spendable only during a run. Brass remains workshop currency.
static constexpr int counterMode=8,counterCadence=4,markLimit=99999;
static int marks=0;
static void earnMarks(int amount){marks=std::min(markLimit,marks+amount);}
static bool counterFloor(int floor){return floor%counterCadence==0;}

enum CounterItem { RatchetItem, LocketItem, KnuckleItem, LongglassItem, SpineItem, DividendItem, ScooterItem, KikoItem,
                   PunchDieItem, BridgeCoilItem, TriageItem, EscapementItem, BearingItem, ChitItem, MirrorItem, MortarItem, ReclaimerItem,
                   ExitStampItem, CatchSpringItem, DeadboltItem, BreakawayPinItem };
static constexpr int counterStockSize=5;
struct CounterOffer {const char* name;const char* detail;int price;Relic relic;};
static constexpr CounterOffer counterOffers[]={
 {"CHECKWOUND COG","EVERY 6TH CAPTURE WINDS ALL WEAPONS",58,CounterRatchet},
 {"PORCELAIN LOCKET","RECOVER 1 HP WHEN YOU BANK A SEAL",50,CounterLocket},
 {"IVORY KNUCKLE","HITS +2 UP CLOSE / -1 AT RANGE",62,CounterKnuckle},
 {"LONGGLASS","HITS +2 AT RANGE / -1 UP CLOSE",62,CounterLongglass},
 {"GUTTER SPINE","GETTING HIT PUSHES NEARBY ENEMIES BACK",54,CounterSpine},
 {"LOOSE CHANGE","EARN 1 EXTRA ZŁ PER CAPTURE",36,CounterDividend},
 {"KUKIRIN","REPLACES CASTLE / STEER TO TURN",64,RelicCount},
 {"KIKO™","A POMERANIAN THAT FETCHES XP, SEALS AND REPAIRS",46,RelicCount},
 {"PUNCH DIE","HIT AN AIRBORNE PIECE TO SLAM IT DOWN / +2 DAMAGE",52,CounterPunchDie},
 {"BRIDGE COIL","CASTLE CHECKS SHOCK NEARBY PIECES",54,CounterBridgeCoil},
 {"TRIAGE CLAMP","REPAIR AT 2 HP OR LESS / +2 HEAL AND CASTLE READY",38,CounterTriage},
 {"RED ESCAPEMENT","RECHARGE 28 PCT FASTER AT HALF HP",64,CounterEscapement},
 {"CORNER BEARING","KUKIRIN TURNS 30 PCT FASTER / ON FOOT, CASTLE RECHARGES 15 PCT FASTER",46,CounterBearing},
 {"COLLECTOR'S CHIT","BANK A SEAL / EARN 6 EXTRA ZŁ",40,CounterChit},
 {"MIRROR PLATE","GRANTS GUARD / BLOCKS SHOCK NEARBY PIECES",72,CounterMirror},
 {"POCKET MORTAR","BOMBS THROW FARTHER AND BLAST WIDER",66,CounterMortar},
 {"RECLAIMER CELL","A REPAIR WINDS WEAPONS AND GUARD BY 2 SEC",58,CounterReclaimer},
 {"EXIT STAMP","EQUIPPED CARDS BURST OUT OF YOUR BOMB IN FOUR DIRECTIONS",68,CounterExitStamp},
 {"CATCH SPRING","A RETURNING YO-YO HIT WINDS HAMMER AND CHAIR BY 0.75 SEC",48,CounterCatchSpring},
 {"DEADBOLT","FINISH A CASTLE WITH A SHOCKWAVE THAT LAUNCHES NEARBY PIECES",69,CounterDeadbolt},
 {"BREAKAWAY PIN","GRANTS GUARD / BLOCKING MAKES CASTLE READY",72,CounterBreakawayPin}
};
static constexpr auto counterPool=[]{
 std::array<int,std::size(counterOffers)> items{};
 for(size_t i=0;i<items.size();++i)items[i]=int(i);
 return items;
}();
static_assert(counterPool.size()>=2*counterStockSize);
static int counterItemAt(int floor,unsigned seed,int slot,int shelf=0){
 // One deterministic draw shared across both shelves and players.
 static int rolledFloor=-1;
 static unsigned rolledSeed=0;
 static auto deck=counterPool;
 if(floor!=rolledFloor||seed!=rolledSeed){
  rolledFloor=floor;rolledSeed=seed;deck=counterPool;
  uint32_t roll=seed^(uint32_t(floor)*0x9e3779b9u);
  if(!roll)roll=0x6d2b79f5u;
  for(size_t i=0;i<2*counterStockSize;++i){
   roll^=roll<<13;roll^=roll>>17;roll^=roll<<5;
   size_t pick=i+roll%(deck.size()-i);
   std::swap(deck[i],deck[pick]);
  }
 }
 return deck[shelf*counterStockSize+slot];
}
static bool ownsCounterItem(int item){
 if(item==ScooterItem)return ranks[Kukirin]>0;
 if(item==KikoItem)return ranks[Pomeranian]>0;
 return hasRelic(counterOffers[item].relic);
}
static bool counterItemCompatible(int item){
 return !(item==KnuckleItem&&hasRelic(CounterLongglass))&&
        !(item==LongglassItem&&hasRelic(CounterKnuckle));
}
