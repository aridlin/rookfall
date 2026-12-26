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
struct LifetimeStats {
 uint64_t milliseconds=0,captures=0;
 uint64_t creditedMs=0;
 uint32_t creditedCaptures=0,started=0,victories=0,defeats=0,deepest=0,bestCaptures=0;
};
static_assert(sizeof(LifetimeStats)==48);
// Appended after the RFP5 lifetime block. Keep offsets for public statistics
// stable, and reserve one slot per weapon for the sealed floor records.
struct IncidentResult {
 uint32_t attempts=0,clears=0,bestTicks=0;
};
struct Journal {
 std::array<Encounter,balance::EnemyStatCount> enemies{};
 std::array<IncidentResult,weaponKinds> floors{};
 uint32_t day=0;
 IncidentResult daily{};
};
static_assert(sizeof(Journal)==292);
struct Profile {
 int brass=0, stock=0, claimed=0;
 uint32_t awards=0;
 int highestDifficulty=0, kit=0;
 RunHistory history{};
 LifetimeStats lifetime{};
 Journal journal{};
 uint32_t feats=0;
 BlackHistory black{};
 // One bit per piece, one equipped reward (1-based), run-start availability
 // and the piece of a pre-roster save. These belong to this slot only.
 uint8_t crowns=0,heirloom=0,rosterAtStart=0,legacyRole=0;
};
static Profile profile;
// Slot ownership stays separate from weapon feats and checkpoint rewards.
static constexpr uint32_t crossingBit=1u<<22;
static_assert(!(crossingBit&extraAwardMask));
static bool crossingOwned(const Profile& p=profile){return (p.feats&crossingBit)!=0;}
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
static constexpr uint32_t legacyProfileMagic=0x31504652, profileWithLifetime=0x35504652, profileWithJournal=0x36504652, profileWithFeats=0x37504652, profileWithBlack=0x38504652, profileMagic=0x39504652;
static constexpr uint32_t profileWithAwards=0x32504652, profileWithDifficulty=0x33504652;
static constexpr uint32_t profileWithHistory=0x34504652;
static constexpr size_t historyHeaderSize=36+sizeof(RunHistory);
static constexpr size_t lifetimeHeaderSize=historyHeaderSize+sizeof(LifetimeStats);
static constexpr size_t journalHeaderSize=lifetimeHeaderSize+sizeof(Journal);
static constexpr size_t featsHeaderSize=journalHeaderSize+sizeof(uint32_t);
static constexpr size_t profileHeaderSize=featsHeaderSize+sizeof(BlackHistory);
static_assert(profileHeaderSize==720);
static constexpr int finalFloorBrass=40,redrawBrass=4;
static constexpr int shopPageSize=4,shopPageCount=(StockCount+shopPageSize-1)/shopPageSize,shopPageButton=4,shopAwardsButton=5,shopLogButton=6,shopBackButton=7;
static_assert(sizeof stockItems/sizeof stockItems[0]==StockCount);
static int workshopRows(int page){return std::min(shopPageSize,StockCount-page*shopPageSize);}
static constexpr int brassLimit=1000000000;
static bool isKit(int item){return item>=VanguardKit&&item<=GambitKit;}
static bool ownedStock(int item){return item>=0&&item<StockCount&&(profile.stock&(1<<item));}
// Keep the Workshop purchase record untouched. The starter and draft
// ratings are unlocks, not passive bonuses.
static int effectiveStock(int stock){
 if(runPreset==RunPreset::Classic)return stock;
 if(runPreset==RunPreset::Brutal)return stock&((1<<YoYoStock)|(1<<BrassRatingStock));
 for(int i=BaseStock;i<=BreakerStock;i++)stock&=~(1<<i);
 return stock;
}
static void applyStartingStock(int stock=profile.stock,int kit=profile.kit){
 if(runPreset==RunPreset::Brutal)return;
 stock=effectiveStock(stock);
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
// Keep base amounts in the checkpoint. Round the cumulative reward once so
// small caches share fractional Brass and reopening the save never multiplies it.
static constexpr int brassBonus(int tier){return 10*std::clamp(tier,0,maximumDifficulty);}
static int scaledBrass(int base){
 return int(std::min<int64_t>(brassLimit,(int64_t(base)*(100+brassBonus(runDifficulty)+presetBrass(runPreset))+50)/100));
}
static int runBrass(){return scaledBrass(mint.brass+discoveries.brass+(runWon?finalFloorBrass:0));}
static Profile bankBrass(Profile balance,int earned){
 balance.brass=std::min(brassLimit,balance.brass+std::max(0,earned-balance.claimed));
 balance.claimed=std::max(earned,balance.claimed);
 return balance;
}
static constexpr uint64_t lifetimeLimit=1000000000000000ULL;
static void creditRunProgress(LifetimeStats& stats,RunProgress run){
 stats.milliseconds=std::min(lifetimeLimit,stats.milliseconds+std::max(stats.creditedMs,run.milliseconds)-stats.creditedMs);
 stats.captures=std::min(lifetimeLimit,stats.captures+std::max(stats.creditedCaptures,run.captures)-stats.creditedCaptures);
 stats.creditedMs=std::max(stats.creditedMs,run.milliseconds);
 stats.creditedCaptures=std::max(stats.creditedCaptures,run.captures);
 stats.deepest=std::max(stats.deepest,run.floor);
 stats.bestCaptures=std::max(stats.bestCaptures,run.captures);
}
static void finishLifetimeRun(LifetimeStats& stats){
 stats.creditedMs=0;stats.creditedCaptures=0;
}
static void startLifetimeRun(LifetimeStats& stats){
 finishLifetimeRun(stats);
 if(stats.started<UINT32_MAX)++stats.started;
}
static void recoverLifetime(Profile& p,const RunProgress* active){
 auto& stats=p.lifetime;
 bool continuesVictory=false;
 for(auto entry=p.history.rbegin();entry!=p.history.rend();++entry){
  if(entry->result==RunResult::None)continue;
  const bool endless=entry->result==RunResult::Endless;
  if(!endless||!continuesVictory){
   startLifetimeRun(stats);
   if(endless)++stats.victories;
  }
  creditRunProgress(stats,{uint64_t(entry->seconds)*1000,entry->captures,entry->floor,false});
  if(entry->result==RunResult::Defeat)++stats.defeats;
  if(entry->result==RunResult::Victory)++stats.victories;
  continuesVictory=entry->result==RunResult::Victory;
 }
 if(active){
  if(!active->won||!continuesVictory){
   startLifetimeRun(stats);
   if(active->won)++stats.victories;
  }
  creditRunProgress(stats,*active);
 }else finishLifetimeRun(stats);
}
static void recordRunResult(RunResult result){
 if(result==RunResult::Victory&&profile.lifetime.victories<UINT32_MAX)++profile.lifetime.victories;
 if(result==RunResult::Defeat&&profile.lifetime.defeats<UINT32_MAX)++profile.lifetime.defeats;
 std::move_backward(profile.history.begin(),profile.history.end()-1,profile.history.end());
 profile.history.front()={result,uint32_t(runDifficulty),uint32_t(court.floor),uint32_t(g.kills),
  uint32_t(std::clamp(g.clock,0.f,86400000.f)),uint32_t(runBrass())};
}
// RFP9 saves reserve bit 5 of the run-start mask for the new-crown flag.
// Exchange that bit with slot 6 on both reads and writes to keep legacy
// pending rewards intact without changing the header or the core role IDs.
static uint8_t rosterStorage(uint8_t mask){
 static_assert(int(PieceRole::Fishguy)==5&&roleCount==6);
 return uint8_t((mask&31)|((mask&32)<<1)|((mask&64)>>1));
}
// 0.23.4 trims unknown feat and crown bits on write, but preserves all
// 32 story flags. Mirror only persistent entitlements there, never the role
// of a run. Decode into the ordinary fields before evaluating story clues.
static constexpr uint32_t visitorOwned=1u<<30,visitorWon=1u<<29,visitorEquipped=1u<<28;
static constexpr uint8_t fishSlot=1u<<int(PieceRole::Fishguy);
static Bytes encodeProfile(const Profile& p,const Bytes& run){
 uint32_t header[]={profileMagic,uint32_t(profileHeaderSize+run.size()),0,uint32_t(p.brass),uint32_t(p.stock),uint32_t(p.claimed),p.awards,uint32_t(p.highestDifficulty),uint32_t(p.kit)};
 Bytes data(profileHeaderSize+run.size());
 std::memcpy(data.data(),header,sizeof header);
 std::memcpy(data.data()+sizeof header,&p.history,sizeof p.history);
 std::memcpy(data.data()+historyHeaderSize,&p.lifetime,sizeof p.lifetime);
 std::memcpy(data.data()+lifetimeHeaderSize,&p.journal,sizeof p.journal);
 std::memcpy(data.data()+journalHeaderSize,&p.feats,sizeof p.feats);
 // RFP9 reserved four bytes. Only populate the on-disk copy, never the
 // live lost build, which is independently copied into Black's tape.
 BlackHistory history=p.black;
 storeVisitors(history.lost);
 if(crossingOwned(p)){
  history.clues|=visitorOwned;
  if(p.crowns&fishSlot)history.clues|=visitorWon;
  if(p.heirloom==int(PieceRole::Fishguy)+1)history.clues|=visitorEquipped;
 }
 history.lost.padding[0]=p.crowns;
 history.lost.padding[1]=p.heirloom;
 history.lost.padding[2]=run.empty()?0:rosterStorage(p.rosterAtStart);
 history.reserved=p.legacyRole;
 std::memcpy(data.data()+featsHeaderSize,&history,sizeof history);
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
 const bool hasBlack=h[0]==profileMagic||h[0]==profileWithBlack;
 const bool hasFeats=hasBlack||h[0]==profileWithFeats;
 const bool hasJournal=hasFeats||h[0]==profileWithJournal;
 const bool hasLifetime=hasJournal||h[0]==profileWithLifetime;
 const bool hasHistory=hasLifetime||h[0]==profileWithHistory;
 if(!legacy&&!previous&&!hasDifficulty&&!hasHistory){
  RunProgress active;
  if(unpack(data,false,&active)){run=data;recoverLifetime(p,&active);} // Bare legacy checkpoint.
  return;
 }
 if(h[1]!=data.size()||h[2]!=digest(data)||h[3]>brassLimit||h[4]>=(1u<<StockCount)||h[5]>brassLimit)return;
  const size_t headerSize=legacy?24:previous?28:hasDifficulty?36:hasBlack?profileHeaderSize:hasFeats?featsHeaderSize:hasJournal?journalHeaderSize:hasLifetime?lifetimeHeaderSize:historyHeaderSize;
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
 RunProgress active;
 run.assign(data.begin()+headerSize,data.end());
 if(!run.empty()&&!unpack(run,false,&active)){run.clear();p.claimed=0;}
 if(hasBlack){
  std::memcpy(&p.black,data.data()+featsHeaderSize,sizeof p.black);
  auto& roster=p.black.lost.padding;
  p.crowns=roster[0]&((1u<<roleCount)-1);
  if(roster[1]&&roster[1]<=roleCount&&(p.crowns&(1u<<(roster[1]-1))))p.heirloom=roster[1];
  if(!run.empty()&&(roster[2]&1))p.rosterAtStart=rosterStorage(roster[2]);
  if(p.black.reserved<int(PieceRole::Fishguy))p.legacyRole=p.black.reserved;
  p.black.reserved=0;
  std::fill_n(roster,3,0);
  loadVisitors(p.black.lost);
  if(!validLostBuild(p.black.lost))p.black.lost={};
  if(p.black.lastDeal>uint8_t(WhiteDeal::BorrowedTime)||p.black.result>2)p.black.lastDeal=p.black.result=0;
 }
 if(hasFeats){
  std::memcpy(&p.feats,data.data()+journalHeaderSize,sizeof p.feats);
  p.feats&=(extraAwardMask|crossingBit);
  if(p.black.clues&visitorOwned){
   p.feats|=crossingBit;
   if(p.black.clues&visitorWon)p.crowns|=fishSlot;
   if(!p.heirloom&&(p.crowns&fishSlot)&&(p.black.clues&visitorEquipped))
    p.heirloom=int(PieceRole::Fishguy)+1;
   if(p.rosterAtStart)p.rosterAtStart|=fishSlot;
  }
  p.black.clues&=~(visitorOwned|visitorWon|visitorEquipped);
 }
 if(hasJournal){
  std::memcpy(&p.journal,data.data()+lifetimeHeaderSize,sizeof p.journal);
  auto validate=[](IncidentResult& result){
   if(result.clears>result.attempts||bool(result.clears)!=bool(result.bestTicks))result={};
  };
  validate(p.journal.daily);
  for(auto& result:p.journal.floors)validate(result);
 }
 if(hasLifetime){
  std::memcpy(&p.lifetime,data.data()+historyHeaderSize,sizeof p.lifetime);
  auto& stats=p.lifetime;
  stats.milliseconds=std::min(stats.milliseconds,lifetimeLimit);
  stats.captures=std::min(stats.captures,lifetimeLimit);
  stats.creditedMs=std::min(stats.creditedMs,active.milliseconds);
  stats.creditedCaptures=std::min(stats.creditedCaptures,active.captures);
 }else recoverLifetime(p,run.empty()?nullptr:&active);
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
