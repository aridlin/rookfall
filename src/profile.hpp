#pragma once

// Brass and the associated checkpoint move together in a single storage write.
// The claimed total belongs to the saved run, so replaying a checkpoint or
// opening the workshop multiple times cannot award the same captures twice.
struct Profile { int brass=0, stock=0, claimed=0; };
static Profile profile;
enum Stock { YoYoStock, BaseStock, CastleStock, CoilStock, StockCount };
struct StockItem { const char* name; const char* detail; int cost,icon; };
static constexpr StockItem stockItems[]={
 {"STEEL YO-YO","UNLOCKS THE RETURNING WEAPON",8,SteelSpool},
 {"REINFORCED BASE","+2 STARTING HEALTH",12,Plating},
 {"CASTLE BEARINGS","START WITH QUICK CASTLE I",10,QuickCastle},
 {"SCAVENGER COIL","START WITH FIELD COIL I",9,FieldCoil}
};
static constexpr uint32_t profileMagic=0x31504652; // RFP1
static constexpr int brassLimit=1000000000;
static bool ownedStock(int item){return item>=0&&item<StockCount&&(profile.stock&(1<<item));}
static void applyStartingStock(){
 if(ownedStock(BaseStock)){++court.vitality;g.hp=court.maxHP();}
 if(ownedStock(CastleStock))ranks[QuickCastle]=1;
 if(ownedStock(CoilStock))ranks[FieldCoil]=1;
}
static int runBrass(){
 const int captures=int(std::clamp(g.kills,0.f,float(brassLimit)))/4;
 const int bosses=std::clamp(court.floor-1,0,10000000)+int(court.defeated);
 return captures+6*bosses+mint.brass;
}
static Profile bankBrass(Profile balance,int earned){
 balance.brass=std::min(brassLimit,balance.brass+std::max(0,earned-balance.claimed));
 balance.claimed=std::max(earned,balance.claimed);
 return balance;
}
static Bytes encodeProfile(const Profile& p,const Bytes& run){
 uint32_t header[]={profileMagic,uint32_t(24+run.size()),0,uint32_t(p.brass),uint32_t(p.stock),uint32_t(p.claimed)};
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
 if(h[0]!=profileMagic){
  if(unpack(data,false))run=data; // Existing installations stored a bare checkpoint.
  return;
 }
 if(h[1]!=data.size()||h[2]!=digest(data)||h[3]>brassLimit||h[4]>=(1u<<StockCount)||h[5]>brassLimit)return;
 p={int(h[3]),int(h[4]),int(h[5])};
 run.assign(data.begin()+sizeof h,data.end());
 if(!run.empty()&&!unpack(run,false)){run.clear();p.claimed=0;}
}
