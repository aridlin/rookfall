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
static int counterShelf=0;
struct CounterOffer {const char* name;const char* tab;const char* detail;int price;Relic relic;};
static constexpr CounterOffer counterOffers[]={
 {"CHECKWOUND COG","COG","EVERY 6TH CAPTURE WINDS ALL WEAPONS",58,CounterRatchet},
 {"PORCELAIN LOCKET","LOCKET","RECOVER 1 HP WHEN YOU BANK A SEAL",50,CounterLocket},
 {"IVORY KNUCKLE","KNUCKLE","HITS +2 UP CLOSE / -1 AT RANGE",62,CounterKnuckle},
 {"LONGGLASS","GLASS","HITS +2 AT RANGE / -1 UP CLOSE",62,CounterLongglass},
 {"GUTTER SPINE","SPINE","GETTING HIT PUSHES NEARBY ENEMIES BACK",54,CounterSpine},
 {"LOOSE CHANGE","CHANGE","EARN 1 EXTRA MARK PER CAPTURE",36,CounterDividend},
 {"KUKIRIN","KUKIRIN","REPLACES CASTLE / STEER TO TURN",64,RelicCount},
 {"KIKO™","KIKO™","A POMERANIAN THAT FETCHES XP, SEALS AND REPAIRS",46,RelicCount},
 {"PUNCH DIE","DIE","AIRBORNE MINIONS TAKE +2 DAMAGE",52,CounterPunchDie},
 {"BRIDGE COIL","COIL","CASTLE CHECKS SHOCK NEARBY PIECES",54,CounterBridgeCoil},
 {"TRIAGE CLAMP","CLAMP","REPAIRS HEAL +2 IF YOU HAVE 2 HP OR LESS",38,CounterTriage},
 {"RED ESCAPEMENT","TIMING","RECHARGE 28 PCT FASTER AT HALF HP",64,CounterEscapement},
 {"CORNER BEARING","BEARING","KUKIRIN TURNS 30 PERCENT FASTER",46,CounterBearing},
 {"COLLECTOR'S CHIT","CHIT","BANK A SEAL / EARN 6 EXTRA MARKS",40,CounterChit},
 {"MIRROR PLATE","MIRROR","GRANTS GUARD / BLOCKS SHOCK NEARBY PIECES",72,CounterMirror},
 {"POCKET MORTAR","MORTAR","BOMBS THROW FARTHER AND BLAST WIDER",66,CounterMortar},
 {"RECLAIMER CELL","CELL","A REPAIR WINDS WEAPONS AND GUARD BY 2 SEC",58,CounterReclaimer},
 {"EXIT STAMP","STAMP","EQUIPPED CARDS BURST OUT OF YOUR BOMB IN FOUR DIRECTIONS",68,CounterExitStamp},
 {"CATCH SPRING","SPRING","A RETURNING YO-YO HIT WINDS HAMMER AND CHAIR BY 0.75 SEC",48,CounterCatchSpring},
 {"DEADBOLT","BOLT","FINISH A CASTLE WITH A SHOCKWAVE THAT LAUNCHES NEARBY PIECES",69,CounterDeadbolt},
 {"BREAKAWAY PIN","PIN","GRANTS GUARD / BLOCKING MAKES CASTLE READY",72,CounterBreakawayPin}
};
static constexpr int counterRelicsPerShelf=counterStockSize-2;
static constexpr int counterRelicSlots=2*counterRelicsPerShelf;
static constexpr auto counterRelicPool=[]{
 std::array<int,std::size(counterOffers)-2> relics{};
 size_t slot=0;
 for(size_t item=0;item<std::size(counterOffers);++item)
  if(counterOffers[item].relic!=RelicCount)relics[slot++]=int(item);
 return relics;
}();
static_assert(counterRelicPool.size()>=counterRelicSlots);
static int counterItemAt(int floor,unsigned seed,int slot,int shelf=0){
 if(slot>=counterRelicsPerShelf)return ScooterItem+slot-counterRelicsPerShelf;
 // Stock is derived once per floor seed, independent of combat and draft RNG.
 // The same partial shuffle deals both shelves, so relics cannot repeat.
 static int rolledFloor=-1;
 static unsigned rolledSeed=0;
 static auto deck=counterRelicPool;
 if(floor!=rolledFloor||seed!=rolledSeed){
  rolledFloor=floor;rolledSeed=seed;deck=counterRelicPool;
  uint32_t roll=seed^(uint32_t(floor)*0x9e3779b9u);
  if(!roll)roll=0x6d2b79f5u;
  for(size_t i=0;i<counterRelicSlots;++i){
   roll^=roll<<13;roll^=roll>>17;roll^=roll<<5;
   size_t pick=i+roll%(deck.size()-i);
   std::swap(deck[i],deck[pick]);
  }
 }
 return deck[shelf*counterRelicsPerShelf+slot];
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
