#pragma once

// Brass and the associated checkpoint move together in a single storage write.
// The claimed total belongs to the saved run, so replaying a checkpoint or
// opening the workshop multiple times cannot award the same captures twice.
enum class RunResult:uint32_t { None, Defeat, Victory, Endless };
struct RunRecord {
 RunResult result=RunResult::None;
 uint32_t difficulty=0,floor=0,captures=0,seconds=0,brass=0;
};
using RunHistory=std::array<RunRecord,5>;
static_assert(sizeof(RunRecord)==6*sizeof(uint32_t));
struct Profile {
 int brass=0, stock=0, claimed=0;
 uint32_t awards=0;
 int highestDifficulty=0, kit=0;
 RunHistory history{};
};
static Profile profile;
static constexpr uint32_t sandboxEarned=1u<<29;
enum Stock { YoYoStock, BaseStock, CastleStock, CoilStock, SolesStock, SpringStock, KitStock, BreakerStock, VanguardKit, PressKit, QuartermasterKit, PinKit, RamKit, GambitKit, KikoStock, BrassRatingStock, StockCount };
struct StockItem { const char* name; const char* detail; int cost,icon; };
static constexpr StockItem stockItems[]={
 {"STEEL YO-YO","UNLOCKS THE RETURNING WEAPON",18,SteelSpool},
 {"REINFORCED BASE","+2 STARTING HEALTH",28,Plating},
 {"CASTLE BEARINGS","START WITH QUICK CASTLE I",22,QuickCastle},
 {"SCAVENGER COIL","START WITH FIELD COIL I",16,FieldCoil},
 {"FELT RUNNERS","START WITH FELT SOLES I",20,Boots},
 {"CLOCKWORK SPRING","START WITH RETURN SPRING I",30,Spring},
 {"FIELD MEDKIT","START WITH PATCH KIT I",26,PatchKit},
 {"CROWN VISE","START WITH CROWN BREAKER I",40,CrownBreaker},
 {"VANGUARD KIT","START WITH CASTLING GUARD",32,Plating},
 {"PRESS KIT","START WITH HARDENED DIES",24,MintDies},
 {"QUARTERMASTER KIT","START WITH LONG STEP KEY",48,QuickCastle},
 {"PIN KIT","MARKED CARDS OR RETURN SPRING",28,Piercing},
 {"RAM KIT","START WITH COUNTERPLAY",54,Counterplay},
 {"GAMBIT KIT","EARLY DRAFT / -2 STARTING HP",42,Overclock},
 {"KIKO™","BRING KIKO™ ON EVERY NEW RUN",70,Pomeranian},
 {"BRASS RATING","SHOWS UPGRADE FIT IN DRAFTS",36,MintDies}
};
static constexpr uint32_t legacyProfileMagic=0x31504652, profileMagic=0x34504652;
static constexpr uint32_t profileWithAwards=0x32504652, profileWithDifficulty=0x33504652;
static constexpr size_t profileHeaderSize=36+sizeof(RunHistory);
static constexpr int finalFloorBrass=40,redrawBrass=4;
static constexpr int shopPageSize=4,shopPageCount=(StockCount+shopPageSize-1)/shopPageSize,shopPageButton=4,shopAwardsButton=5,shopLogButton=6,shopBackButton=7;
static_assert(sizeof stockItems/sizeof stockItems[0]==StockCount);
static int workshopRows(int page){return std::min(shopPageSize,StockCount-page*shopPageSize);}
static constexpr int brassLimit=1000000000;
static bool isKit(int item){return item>=VanguardKit&&item<=GambitKit;}
static bool ownedStock(int item){return item>=0&&item<StockCount&&(profile.stock&(1<<item));}
static void applyStartingStock(int stock=profile.stock,int kit=profile.kit){
 auto owned=[stock](int id){return (stock&(1u<<id))!=0;};
 if(owned(BaseStock)){++court.vitality;g.hp=court.maxHP();}
 if(owned(CastleStock))ranks[QuickCastle]=1;
 if(owned(CoilStock))ranks[FieldCoil]=1;
 if(owned(SolesStock))ranks[Boots]=1;
 if(owned(SpringStock))ranks[Spring]=1;
 if(owned(KitStock))ranks[PatchKit]=1;
 if(owned(BreakerStock))ranks[CrownBreaker]=1;
 if(owned(KikoStock)){ranks[Pomeranian]=1;callPomeranian();}
 switch(kit){
 case VanguardKit:ranks[Plating]=1;break;
 case PressKit:ranks[MintDies]=1;break;
 case QuartermasterKit:carriedRelics|=1u<<LongStep;break;
 case PinKit:if(g.weapon==Cards)ranks[Piercing]=1;else ranks[Spring]=std::max(ranks[Spring],1);break;
 case RamKit:ranks[Counterplay]=1;break;
 case GambitKit:g.xp=g.goal-1;g.hp-=2;break;
 }

}
static int runBrass(){return mint.brass+discoveries.brass+(runWon?finalFloorBrass:0);}
static Profile bankBrass(Profile balance,int earned){
 balance.brass=std::min(brassLimit,balance.brass+std::max(0,earned-balance.claimed));
 balance.claimed=std::max(earned,balance.claimed);
 return balance;
}
static void recordRunResult(RunResult result){
 std::move_backward(profile.history.begin(),profile.history.end()-1,profile.history.end());
 profile.history.front()={result,uint32_t(runDifficulty),uint32_t(court.floor),uint32_t(g.kills),
  uint32_t(std::clamp(g.clock,0.f,86400000.f)),uint32_t(runBrass())};
}
static Bytes encodeProfile(const Profile& p,const Bytes& run){
 uint32_t header[]={profileMagic,uint32_t(profileHeaderSize+run.size()),0,uint32_t(p.brass),uint32_t(p.stock),uint32_t(p.claimed),p.awards,uint32_t(p.highestDifficulty),uint32_t(p.kit)};
 Bytes data(profileHeaderSize+run.size());
 std::memcpy(data.data(),header,sizeof header);
 std::memcpy(data.data()+sizeof header,&p.history,sizeof p.history);
 std::copy(run.begin(),run.end(),data.begin()+profileHeaderSize);
 header[2]=digest(data);std::memcpy(data.data()+8,&header[2],4);
 return data;
}
static void decodeProfile(const Bytes& data,Profile& p,Bytes& run){
 p={};run.clear();
 if(data.size()<24||data.size()>saveLimit)return;
 uint32_t h[6];std::memcpy(h,data.data(),sizeof h);
 const bool legacy=h[0]==legacyProfileMagic;
 const bool previous=h[0]==profileWithAwards;
 const bool hasDifficulty=h[0]==profileWithDifficulty;
 const bool hasHistory=h[0]==profileMagic;
 if(!legacy&&!previous&&!hasDifficulty&&!hasHistory){
  if(unpack(data,false))run=data; // Existing installations stored a bare checkpoint.
  return;
 }
 if(h[1]!=data.size()||h[2]!=digest(data)||h[3]>brassLimit||h[4]>=(1u<<StockCount)||h[5]>brassLimit)return;
  const size_t headerSize=legacy?24:previous?28:hasDifficulty?36:profileHeaderSize;
 if(data.size()<headerSize)return;
 p={int(h[3]),int(h[4]),int(h[5])};
 if(!legacy)std::memcpy(&p.awards,data.data()+24,sizeof p.awards);
 if(hasDifficulty||hasHistory){
  uint32_t unlocked=0;std::memcpy(&unlocked,data.data()+28,sizeof unlocked);
  p.highestDifficulty=int(std::min(unlocked,uint32_t(maximumDifficulty)));
  uint32_t kit=0;std::memcpy(&kit,data.data()+32,sizeof kit);
  if(isKit(int(kit))&&(p.stock&(1u<<kit)))p.kit=int(kit);
 }
 if(hasHistory){
  std::memcpy(&p.history,data.data()+36,sizeof p.history);
  for(auto& record:p.history)
   if(record.result>RunResult::Endless||record.difficulty>maximumDifficulty||
      record.floor>10000000u||record.captures>1000000000u||record.seconds>86400000u||
      record.brass>uint32_t(brassLimit))record={};
 }
 run.assign(data.begin()+headerSize,data.end());
 if(!run.empty()&&!unpack(run,false)){run.clear();p.claimed=0;}
 if(legacy||previous){
  // Old profiles have already banked the saved mint earnings under the old rules.
  p.claimed=0;
  if(!run.empty()){
   RunSave save;std::memcpy(&save,run.data(),sizeof save);
   MintState minted{};
   if(save.version>=3){
    size_t at=sizeof save+save.lootCount*sizeof(Drop)+save.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras);
    std::memcpy(&minted,run.data()+at,sizeof minted);
   }
   p.claimed=minted.brass;
  }
 }
}
