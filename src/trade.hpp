#pragma once

// Marks are spendable only during a run. Brass remains workshop currency.
static constexpr int counterMode=8,counterCadence=4,markLimit=99999;
static int marks=0;
static void earnMarks(int amount){marks=std::min(markLimit,marks+amount);}
static bool counterFloor(int floor){return floor%counterCadence==0;}

enum CounterItem { RatchetItem, LocketItem, KnuckleItem, LongglassItem, SpineItem, DividendItem, ScooterItem, KikoItem };
static constexpr int counterStockSize=5;
struct CounterOffer {const char* name;const char* detail;int price;};
static constexpr CounterOffer counterOffers[]={
 {"CHECKWOUND COG","EVERY 6TH CAPTURE WINDS ALL WEAPONS",58},
 {"PORCELAIN LOCKET","RECOVER 1 HP WHEN YOU BANK A SEAL",50},
 {"IVORY KNUCKLE","HITS +2 UP CLOSE / -1 AT RANGE",62},
 {"LONGGLASS","HITS +2 AT RANGE / -1 UP CLOSE",62},
 {"GUTTER SPINE","GETTING HIT PUSHES NEARBY ENEMIES BACK",54},
 {"LOOSE CHANGE","EARN 1 EXTRA MARK PER CAPTURE",36},
 {"KUKIRIN","TRADE CASTLE FOR AN ALWAYS-ON SCOOTER",64},
 {"KIKO","A POMERANIAN THAT FETCHES XP AND SEALS",46}
};
static int counterItemAt(int floor,unsigned seed,int slot){
 if(slot>=3)return ScooterItem+slot-3;
 return ((floor/counterCadence-1+int(seed&1))&1)*3+slot;
}
static bool ownsCounterItem(int item){
 if(item==ScooterItem)return ridingScooter();
 if(item==KikoItem)return ranks[Pomeranian]>0;
 return hasRelic(Relic(CounterRatchet+item));
}
static bool counterItemCompatible(int item){
 return !(item==KnuckleItem&&hasRelic(CounterLongglass))&&
        !(item==LongglassItem&&hasRelic(CounterKnuckle));
}
