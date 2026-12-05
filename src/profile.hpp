#pragma once

// Brass and the associated checkpoint move together in a single storage write.
// The claimed total belongs to the saved run, so replaying a checkpoint or
// opening the workshop multiple times cannot award the same captures twice.
struct Profile { int brass=0, stock=0, claimed=0;uint32_t awards=0; };
static Profile profile;
enum Stock { YoYoStock, BaseStock, CastleStock, CoilStock, SolesStock, SpringStock, KitStock, BreakerStock, StockCount };
struct StockItem { const char* name; const char* detail; int cost,icon; };
static constexpr StockItem stockItems[]={
 {"STEEL YO-YO","UNLOCKS THE RETURNING WEAPON",18,SteelSpool},
 {"REINFORCED BASE","+2 STARTING HEALTH",28,Plating},
 {"CASTLE BEARINGS","START WITH QUICK CASTLE I",22,QuickCastle},
 {"SCAVENGER COIL","START WITH FIELD COIL I",16,FieldCoil},
 {"FELT RUNNERS","START WITH FELT SOLES I",20,Boots},
 {"CLOCKWORK SPRING","START WITH RETURN SPRING I",30,Spring},
 {"FIELD MEDKIT","START WITH PATCH KIT I",26,PatchKit},
 {"CROWN VISE","START WITH CROWN BREAKER I",40,CrownBreaker}
};
static constexpr uint32_t legacyProfileMagic=0x31504652,profileMagic=0x32504652;
static constexpr int brassPerCaptures=16,bossBrass=12,redrawBrass=4;
static constexpr int shopPageSize=4,shopPageButton=4,shopAwardsButton=5,shopBackButton=6;
static constexpr int brassLimit=1000000000;
static bool ownedStock(int item){return item>=0&&item<StockCount&&(profile.stock&(1<<item));}
static void applyStartingStock(){
 if(ownedStock(BaseStock)){++court.vitality;g.hp=court.maxHP();}
 if(ownedStock(CastleStock))ranks[QuickCastle]=1;
 if(ownedStock(CoilStock))ranks[FieldCoil]=1;
 if(ownedStock(SolesStock))ranks[Boots]=1;
 if(ownedStock(SpringStock))ranks[Spring]=1;
 if(ownedStock(KitStock))ranks[PatchKit]=1;
 if(ownedStock(BreakerStock))ranks[CrownBreaker]=1;
}
static int earnedBrass(const Run& run,const CourtState& state,const MintState& minted){
 const int captures=int(std::clamp(run.kills,0.f,float(brassLimit)))/brassPerCaptures;
 const int bosses=std::clamp(state.floor-1,0,10000000)+int(state.defeated);
 return captures+bossBrass*bosses+minted.brass;
}
static int runBrass(){return earnedBrass(g,court,mint);}
static Profile bankBrass(Profile balance,int earned){
 balance.brass=std::min(brassLimit,balance.brass+std::max(0,earned-balance.claimed));
 balance.claimed=std::max(earned,balance.claimed);
 return balance;
}
static Bytes encodeProfile(const Profile& p,const Bytes& run){
 uint32_t header[]={profileMagic,uint32_t(28+run.size()),0,uint32_t(p.brass),uint32_t(p.stock),uint32_t(p.claimed),p.awards};
 Bytes data(sizeof header+run.size());
 std::memcpy(data.data(),header,sizeof header);
 std::copy(run.begin(),run.end(),data.begin()+sizeof header);
 header[2]=digest(data);std::memcpy(data.data()+8,&header[2],4);
 return data;
}
static void decodeProfile(const Bytes& data,Profile& p,Bytes& run){
 p={};run.clear();
 if(data.size()<24||data.size()>saveLimit)return;
 uint32_t h[6];std::memcpy(h,data.data(),sizeof h);
 const bool legacy=h[0]==legacyProfileMagic;
 if(!legacy&&h[0]!=profileMagic){
  if(unpack(data,false))run=data; // Existing installations stored a bare checkpoint.
  return;
 }
 if(h[1]!=data.size()||h[2]!=digest(data)||h[3]>brassLimit||h[4]>=(1u<<StockCount)||h[5]>brassLimit)return;
  const size_t headerSize=legacy?24:28;
 if(data.size()<headerSize)return;
 p={int(h[3]),int(h[4]),int(h[5])};
 if(!legacy)std::memcpy(&p.awards,data.data()+24,sizeof p.awards);
 run.assign(data.begin()+headerSize,data.end());
 if(!run.empty()&&!unpack(run,false)){run.clear();p.claimed=0;}
 if(legacy){
  p.claimed=0;
  if(!run.empty()){
   RunSave save;std::memcpy(&save,run.data(),sizeof save);
   MintState minted{};
   if(save.version>=3){
    size_t at=sizeof save+save.lootCount*sizeof(Drop)+save.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras);
    std::memcpy(&minted,run.data()+at,sizeof minted);
   }
   p.claimed=earnedBrass(save.run,save.courtState,minted);
  }
 }
}
