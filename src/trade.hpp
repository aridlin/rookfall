#pragma once

// Marks are spendable only during a run. Brass remains workshop currency.
static constexpr int counterMode=8,counterCadence=4,markLimit=99999;
static int marks=0;
static void earnMarks(int amount){marks=std::min(markLimit,marks+amount);}
static bool counterFloor(int floor){return floor%counterCadence==0;}

enum CounterItem { RatchetItem, LocketItem, KnuckleItem, LongglassItem, SpineItem, DividendItem, ScooterItem, KikoItem,
                   PunchDieItem, BridgeCoilItem, TriageItem, EscapementItem, BearingItem, ChitItem };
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
 {"KIKO","KIKO","A POMERANIAN THAT FETCHES XP AND SEALS",46,RelicCount},
 {"PUNCH DIE","DIE","AIRBORNE MINIONS TAKE +2 DAMAGE",52,CounterPunchDie},
 {"BRIDGE COIL","COIL","CASTLE CHECKS SHOCK NEARBY PIECES",54,CounterBridgeCoil},
 {"TRIAGE CLAMP","CLAMP","REPAIRS HEAL +2 IF YOU HAVE 2 HP OR LESS",38,CounterTriage},
 {"RED ESCAPEMENT","TIMING","RECHARGE 28 PCT FASTER AT HALF HP",64,CounterEscapement},
 {"CORNER BEARING","BEARING","KUKIRIN TURNS 30 PERCENT FASTER",46,CounterBearing},
 {"COLLECTOR'S CHIT","CHIT","BANK A SEAL / EARN 6 EXTRA MARKS",40,CounterChit}
};
static int counterItemAt(int floor,unsigned seed,int slot,int shelf=0){
 if(slot>=3)return ScooterItem+slot-3;
 const int pack=(floor/counterCadence-1+int(seed&1))&1;
 return (shelf?PunchDieItem:RatchetItem)+pack*3+slot;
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
