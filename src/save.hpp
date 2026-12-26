#pragma once
#include <cstring>
#include <cstdint>
#include <type_traits>

// The supported targets use little-endian IEEE floats. Bump the format when
// the simulation layout or seeded dungeon algorithm changes.
constexpr int legacyUpgradeCount=11;
struct RunSave {
 uint32_t version=38,bytes=0,checksum=0;
 Run run{};CourtState courtState{};
 Unit enemies[N]{};Shot cards[P]{};
 int rank[legacyUpgradeCount]{},hand[3]{},previous[3]{};
 unsigned random=0,spawned=0;
 float spawnTime=0,cooldown[3]{},recoilValue=0,guard=0,echo=-1,ex=0,ez=0;
 uint32_t lootCount=0,tileCount=0;
};
// The v1 prefix retains its original layout. Version 2 appends the new
// weapon state after the two variable-length arrays.
static_assert(sizeof(RunSave)==5120,"v1 checkpoint layout changed");
struct RunExtras {
 int ranks[3]{};
 float cooldown=0,castleRecovery=0;
 SpoolState spool{};
};
static constexpr int rankExtensionCount=UpgradeCount-QuickCastle;
using RankExtension=std::array<int,rankExtensionCount>;
static constexpr size_t v32RankBytes=(CompoundInterest-QuickCastle+1)*sizeof(int);
static constexpr size_t v29RankBytes=(LastDeal-QuickCastle+1)*sizeof(int);
static constexpr size_t v27RankBytes=(ChargeDie-QuickCastle+1)*sizeof(int);
static constexpr size_t v18RankBytes=(GrandArsenal-QuickCastle+1)*sizeof(int);
static constexpr size_t v17RankBytes=(Bomb-QuickCastle+1)*sizeof(int);
static constexpr size_t v16RankBytes=(ArcFocus-QuickCastle+1)*sizeof(int);
static constexpr size_t v14RankBytes=(Pomeranian-QuickCastle+1)*sizeof(int);
struct ArcSave {float cooldown=0;int target=-1;};
static constexpr size_t oldFullRankBytes=(Overclock-QuickCastle+1)*sizeof(int);
static constexpr size_t v6RankBytes=(PneumaticBolt-QuickCastle+1)*sizeof(int);
static constexpr size_t oldRankBytes=(CrownBreaker-QuickCastle+1)*sizeof(int);
// Unlocks earned since starting a run or acknowledging the campaign results.
struct RunUnlocks {
 uint32_t awards=0,ascension=0,feats=0;
};
static_assert(sizeof(RunUnlocks)==12);
static RunUnlocks runUnlocks;
static constexpr uint8_t oldWhitePendingMask=1u<<2,whitePendingMask=1u<<7;
static constexpr uint32_t runAwardMask=(1u<<29)-1u;
using Bytes=std::vector<unsigned char>;
static constexpr size_t saveLimit=64000;
static uint32_t digest(const Bytes& data){
 uint32_t v=2166136261u;
 for(size_t i=12;i<data.size();i++)v=(v^data[i])*16777619u;
 return v;
}
static Bytes captureRun(){
 RunSave s{};s.run=g;if(s.run.mode==4)s.run.mode=1;
 s.courtState=court;
 std::copy(units,units+N,s.enemies);std::copy(shots,shots+P,s.cards);
 if(debt.active&&s.enemies[kingSlot].wait>0)s.enemies[kingSlot].wait=kwietekIntroTime;
 std::copy(ranks,ranks+legacyUpgradeCount,s.rank);std::copy(offers,offers+3,s.hand);
 std::copy(previousOffers,previousOffers+3,s.previous);
 s.random=rng;s.spawned=spawnCount;s.spawnTime=spawn;std::copy(cool,cool+3,s.cooldown);
 s.recoilValue=recoil;s.guard=guardTimer;s.echo=echoAt;s.ex=echoX;s.ez=echoZ;
 s.lootCount=drops.size();s.tileCount=court.target.size();
 RunExtras extras{};
 std::copy(ranks+legacyUpgradeCount,ranks+QuickCastle,extras.ranks);extras.cooldown=cool[3];extras.castleRecovery=castleCooldown;extras.spool=spool;
 s.bytes=sizeof(s)+sizeof(Drop)*s.lootCount+sizeof(Dungeon::Cell)*s.tileCount+sizeof(extras)+sizeof(MintState)+sizeof(RankExtension)+sizeof(PassState)+sizeof(MiracleState)+sizeof(carriedRelics)+3*sizeof(uint32_t)+sizeof(float)+sizeof(uint64_t)+sizeof(TrialState)+sizeof(DiscoveryState)+sizeof(usedLandmarks)+sizeof(scooter)+sizeof(uint32_t)+sizeof(disabledLoadout)+sizeof(uint8_t)+sizeof(ArcSave)+sizeof(arcAge)+sizeof(BombState)+sizeof(DrivenPiece)+sizeof(CounterDebt)+sizeof(RunUnlocks)+sizeof(uint8_t)+sizeof(Route)+sizeof(PieceRole)+sizeof(BattleDamage)+sizeof(NightShift)+sizeof(Mastery)+sizeof(Consequences)+sizeof(FieldState);
 Bytes data(s.bytes);std::memcpy(data.data(),&s,sizeof s);
 auto* end=data.data()+sizeof s;
 if(s.lootCount)std::memcpy(end,drops.data(),s.lootCount*sizeof(Drop));
 if(s.tileCount)std::memcpy(end+s.lootCount*sizeof(Drop),court.target.data(),s.tileCount*sizeof(Dungeon::Cell));
 auto* extension=end+s.lootCount*sizeof(Drop)+s.tileCount*sizeof(Dungeon::Cell);
 std::memcpy(extension,&extras,sizeof extras);extension+=sizeof extras;
 std::memcpy(extension,&mint,sizeof mint);extension+=sizeof mint;
 std::memcpy(extension,ranks+QuickCastle,sizeof(RankExtension));extension+=sizeof(RankExtension);
 std::memcpy(extension,&passes,sizeof passes);extension+=sizeof passes;
 std::memcpy(extension,&miracles,sizeof miracles);extension+=sizeof miracles;
 std::memcpy(extension,&carriedRelics,sizeof carriedRelics);extension+=sizeof carriedRelics;
 const uint32_t campaign[]={uint32_t(runDifficulty),uint32_t(runWon),uint32_t(runFinalFloor)};
 std::memcpy(extension,campaign,sizeof campaign);extension+=sizeof campaign;
 std::memcpy(extension,&cool[RivetSlot],sizeof(float));extension+=sizeof(float);
 const uint64_t banned=banishedUpgrades.to_ullong();
 std::memcpy(extension,&banned,sizeof banned);extension+=sizeof banned;
 std::memcpy(extension,&trial,sizeof trial);extension+=sizeof trial;
 std::memcpy(extension,&discoveries,sizeof discoveries);extension+=sizeof discoveries;
 *extension++=uint8_t(usedLandmarks|((route==Route::Regular?unsigned(greedTier):reserveStep)<<4)|(endingEvidence<<6));
 std::memcpy(extension,&scooter,sizeof scooter);extension+=sizeof scooter;
 uint32_t savedMarks=uint32_t(marks);std::memcpy(extension,&savedMarks,sizeof savedMarks);extension+=sizeof savedMarks;
 *extension++=disabledLoadout;
 *extension++=uint8_t(dungeon.authored);
 const ArcSave arc{cool[ArcSlot],arcTarget};std::memcpy(extension,&arc,sizeof arc);extension+=sizeof arc;
 std::memcpy(extension,&arcAge,sizeof arcAge);extension+=sizeof arcAge;
 std::memcpy(extension,&bomb,sizeof bomb);extension+=sizeof bomb;
 std::memcpy(extension,&driven,sizeof driven);extension+=sizeof driven;
 std::memcpy(extension,&debt,sizeof debt);extension+=sizeof debt;
 std::memcpy(extension,&runUnlocks,sizeof runUnlocks);extension+=sizeof runUnlocks;
 *extension=uint8_t(whiteDeal)|(whiteCastlePending?whitePendingMask:0);
 extension[1]=uint8_t(route);extension[2]=uint8_t(roles[0]==PieceRole::Fishguy?PieceRole::Rook:roles[0]);
 std::memcpy(extension+3,&battleDamage,sizeof battleDamage);
 // v36 readers preserve the three reserved tape bytes. Keep the profile
 // recording independent and round the remaining cooldown up to 50 ms.
 NightShift savedNight=night;
 storeVisitors(savedNight.tape,roles[0]);
 // Reserved v38 run byte. Never include these rules in a profile ghost.
 savedNight.tape.activePreset=uint8_t(runPreset);
 auto& slot=savedNight.tape.padding;
 slot[0]=uint8_t(night.talks.heard);slot[1]=uint8_t(night.talks.heard>>8);
 // Nine dialogue bits leave room for the floor receipt and cosmetic choice.
 slot[1]|=(night.tradedHere?2:0)|(night.mateSolved?4:0)|(night.bare?8:0);
 slot[2]=uint8_t(std::ceil(night.talks.wait*20));
 extension+=3+sizeof battleDamage;
 std::memcpy(extension,&savedNight,sizeof savedNight);extension+=sizeof savedNight;
 std::memcpy(extension,&mastery,sizeof mastery);extension+=sizeof mastery;
 std::memcpy(extension,&consequences,sizeof consequences);extension+=sizeof consequences;
 std::memcpy(extension,&field,sizeof field);
 s.checksum=digest(data);std::memcpy(data.data(),&s,sizeof s);return data;
}
struct RunProgress {
 uint64_t milliseconds=0;
 uint32_t captures=0,floor=0;
 bool won=false;
};
static RunProgress runProgress(const Run& state,int floor,bool won){
 return {uint64_t(double(std::clamp(state.clock,0.f,86400000.f))*1000+.5),
         uint32_t(std::clamp(state.kills,0.f,1e9f)),uint32_t(std::clamp(floor,0,10000000)),won};
}
static bool unpack(const Bytes& data,bool apply,RunProgress* progress=nullptr){
 static_assert(std::is_trivially_copyable<RunSave>::value);
 if(data.size()<sizeof(RunSave)||data.size()>saveLimit)return false;
 RunSave s;std::memcpy(&s,data.data(),sizeof s);
 if((s.version<1||s.version>38)||s.bytes!=data.size()||s.checksum!=digest(data)||s.lootCount>128||s.tileCount>16)return false;
 size_t prefix=sizeof(s)+s.lootCount*sizeof(Drop)+s.tileCount*sizeof(Dungeon::Cell);
 const size_t rankBytes=s.version>=34?sizeof(RankExtension):s.version>=33?(IllegalMove-QuickCastle+1)*sizeof(int):s.version>=30?v32RankBytes:s.version>=28?v29RankBytes:s.version>=23?v27RankBytes:s.version>=18?v18RankBytes:s.version==17?v17RankBytes:s.version>=15?v16RankBytes:s.version>=11?v14RankBytes:s.version>=7?oldFullRankBytes:s.version==6?v6RankBytes:s.version>=4?oldRankBytes:0;
 const size_t buildBytes=rankBytes+(s.version>=34?sizeof(MiracleState):0)+(s.version>=33?sizeof(PassState):0);
 const size_t unlockBytes=s.version>=35?sizeof(RunUnlocks):s.version>=20?8:0;
 if(prefix+(s.version>=2?sizeof(RunExtras):0)+(s.version>=3?sizeof(MintState):0)+buildBytes+(s.version>=5?sizeof(carriedRelics):0)+(s.version>=7?3*sizeof(uint32_t)+sizeof(float)+sizeof(uint64_t)+sizeof(TrialState):s.version==6?2*sizeof(uint32_t)+sizeof(float):0)+(s.version>=9?sizeof(DiscoveryState):0)+(s.version>=10?sizeof(usedLandmarks):0)+(s.version>=11?sizeof(scooter):0)+(s.version>=12?sizeof(uint32_t):0)+(s.version>=13?sizeof(disabledLoadout):0)+(s.version>=14?sizeof(uint8_t):0)+(s.version>=15?sizeof(ArcSave):0)+(s.version>=16?sizeof(arcAge):0)+(s.version>=17?sizeof(BombState):0)+(s.version>=18?sizeof(DrivenPiece):0)+(s.version>=19?sizeof(CounterDebt):0)+unlockBytes+(s.version>=21?sizeof(uint8_t):0)+(s.version>=24?sizeof(Route):0)+(s.version>=25?sizeof(PieceRole):0)+(s.version>=26?sizeof(BattleDamage):0)+(s.version>=36?sizeof(NightShift):0)+(s.version>=37?sizeof(Mastery)+sizeof(Consequences):0)+(s.version>=38?sizeof(FieldState):0)!=s.bytes)return false;
 RunExtras extras{};
 if(s.version>=2)std::memcpy(&extras,data.data()+prefix,sizeof extras);
 MintState savedMint{};
 if(s.version>=3){
  std::memcpy(&savedMint,data.data()+prefix+sizeof extras,sizeof savedMint);
  if(!(savedMint.charge>=0&&savedMint.charge<=mintHold&&savedMint.warning>=0&&savedMint.warning<=mintTell)
    ||savedMint.strokes<0||savedMint.strokes>2||savedMint.cleared<0||savedMint.cleared>1
    ||savedMint.brass<0||int64_t(savedMint.brass)>int64_t(s.courtState.floor)*mintPayout)return false;
 }
 RankExtension extraRanks{};
 if(s.version>=4){
  std::memcpy(extraRanks.data(),data.data()+prefix+sizeof extras+sizeof savedMint,rankBytes);
  for(int i=0;i<rankExtensionCount;i++)if(extraRanks[i]<0||extraRanks[i]>rankLimit(QuickCastle+i))return false;
 }
 PassState savedPasses{};
 if(s.version>=33){
  std::memcpy(&savedPasses,data.data()+prefix+sizeof extras+sizeof savedMint+rankBytes,sizeof savedPasses);
  for(auto& cut:savedPasses.cuts){
   if(cut.slot< -1||cut.slot>=kingSlot||!(cut.remaining>=0&&cut.remaining<=.22f)||
      !(std::abs(cut.at.x)<32&&std::abs(cut.at.y)<32))return false;
  }
 }
 MiracleState savedMiracles{};
 if(s.version>=34){
  auto& m=savedMiracles;
  std::memcpy(&m,data.data()+prefix+sizeof extras+sizeof savedMint+rankBytes+sizeof savedPasses,sizeof m);
  if(m.pawns<0||m.pawns>=20||!(m.life>=0&&m.life<=14&&m.fall>=0&&m.fall<=.72f&&m.wait>=0&&m.wait<=.85f&&m.landed>=0&&m.landed<=.11f))return false;
  for(vec2 p:{m.queen,m.drop,m.beam})if(!(std::abs(p.x)<32&&std::abs(p.y)<32))return false;
 }
 uint32_t savedRelics=0;
 if(s.version>=5){
  const auto* relicData=data.data()+prefix+sizeof extras+sizeof savedMint+buildBytes;
  std::memcpy(&savedRelics,relicData,sizeof savedRelics);
  if(savedRelics&~relicMask)return false;
 }
 uint32_t campaign[3]{0,0,legacyFinalFloor};
 float rivetCooldown=0;
 uint64_t banned=0;
 TrialState savedTrial{};
 DiscoveryState savedDiscoveries{};
 uint8_t savedLandmarks=0;
 ScooterState savedScooter{};
 uint32_t savedMarks=0;
 ArcSave arc;
 float savedArcAge=s.version==15&&s.run.weapon==ArcSlot?std::clamp(s.run.phase,0.f,1.5f):0.f;
 BombState savedBomb;
 const auto* payloadEnd=data.data()+data.size();
 FieldState savedField{};
 if(s.version>=38){
  payloadEnd-=sizeof savedField;std::memcpy(&savedField,payloadEnd,sizeof savedField);
 }
 Mastery progressWeapons{};
 Consequences result{};
 if(s.version>=37){
  payloadEnd-=sizeof result;std::memcpy(&result,payloadEnd,sizeof result);
  payloadEnd-=sizeof progressWeapons;std::memcpy(&progressWeapons,payloadEnd,sizeof progressWeapons);
  if(!progressWeapons.valid()||result.power>PowerMode::Overdrive||result.ally>1||
     !(result.cooldown>=0&&result.cooldown<=4)||!(result.flash>=0&&result.flash<=1)||
     !std::isfinite(result.heading)||!(result.changedAt>=0&&result.changedAt<=s.run.clock))return false;
 }
 NightState next{};bool fishRun=false;RunPreset preset=RunPreset::Classic;
 if(s.version>=36){
  payloadEnd-=sizeof(NightShift);
  std::memcpy(static_cast<NightShift*>(&next),payloadEnd,sizeof(NightShift));
  if(s.version>=38){
   fishRun=loadVisitors(next.tape);
   if(next.tape.activePreset>uint8_t(RunPreset::Brutal))return false;
   preset=RunPreset(next.tape.activePreset);
  }
  next.tape.activePreset=0;
  auto& slot=next.tape.padding;
  if((slot[1]&0xf0)||((slot[1]&8)&&!(slot[1]&4)))return false;
  next.tradedHere=slot[1]&2;next.mateSolved=slot[1]&4;next.bare=slot[1]&8;
  next.talks={unsigned(slot[0])|(unsigned(slot[1]&1)<<8),slot[2]*.05f};
  if(!next.talks.valid())return false;
  std::fill_n(slot,3,uint8_t{});
  if(next.event>Disturbance::Fallen||!(next.age>=0&&next.age<=34)||next.echoSlot>kingSlot||
     next.weapon>=weaponKinds||!validLostBuild(next.tape)||next.campaign>1||next.spent>1||
     next.played>1||next.won>next.played||next.refused>1||next.met>1||next.transmitted>1||next.cellFlags>3||
     (next.echoSlot&&(!next.played||next.won))||
     (next.echoSlot&&(!next.tape.floor||s.enemies[next.echoSlot-1].hp<=0||s.enemies[next.echoSlot-1].maxHp<=0||s.enemies[next.echoSlot-1].kind!=2)))return false;
 }else next.campaign=1;
 BattleDamage savedDamage{};
 if(s.version>=26){
  payloadEnd-=sizeof savedDamage;
  std::memcpy(&savedDamage,payloadEnd,sizeof savedDamage);
  if(!savedDamage.valid())return false;
 }
 if(!savedField.valid(savedDamage.broken))return false;
 if(savedField.delivery!=Delivery::None){
  if(!next.campaign||s.courtState.floor!=convoyFloor||
     (savedField.delivery==Delivery::Moving&&s.courtState.summoned)||
     (savedField.plate&&(!s.courtState.summoned||s.courtState.kingHealth<=savedField.plate)))return false;
  for(int i=0;i<5;i++)if((savedField.escorts&(1u<<i))&&s.enemies[i].kind!=crewKinds[i])return false;
 }
 auto savedRole=s.version>=25?PieceRole(*--payloadEnd):PieceRole::Rook;
 if(fishRun&&savedRole==PieceRole::Rook)savedRole=PieceRole::Fishguy;
 if(savedRole>=PieceRole::Count)return false;
 const Route savedRoute=s.version>=24?Route(*--payloadEnd):Route::Regular;
 if(savedRoute>Route::Subbasement)return false;
 WhiteDeal savedWhiteDeal=WhiteDeal::None;
 bool savedWhitePending=false;
 if(s.version>=21){
  const uint8_t state=*--payloadEnd;
  const uint8_t pendingMask=s.version==21?oldWhitePendingMask:s.version>=23?whitePendingMask:0;
  savedWhiteDeal=WhiteDeal(state&~pendingMask);
  savedWhitePending=(state&pendingMask)!=0;
  if((savedWhiteDeal!=WhiteDeal::None&&(s.courtState.floor<whiteFloor||!validWhiteDeal(savedWhiteDeal)))||
     (savedWhiteDeal==WhiteDeal::None&&s.version<23)||
     (s.version==21&&savedWhiteDeal>WhiteDeal::BloodCastle)||
     (s.version==22&&savedWhiteDeal<=WhiteDeal::BloodCastle)||
     (savedWhitePending&&savedWhiteDeal!=WhiteDeal::BloodCastle))return false;
 }
 if((s.version<36&&savedWhiteDeal==WhiteDeal::BorrowedTime)||
    (next.spent&&savedWhiteDeal!=WhiteDeal::BorrowedTime))return false;
 RunUnlocks savedUnlocks{};
 if(s.version>=20){
  payloadEnd-=unlockBytes;
  std::memcpy(&savedUnlocks,payloadEnd,unlockBytes);
  if(savedUnlocks.feats&~extraAwardMask)return false;
  if((savedUnlocks.awards&~runAwardMask)||savedUnlocks.ascension>maximumDifficulty)return false;
 }
 CounterDebt savedDebt{};
 if(s.version>=19){
  payloadEnd-=sizeof savedDebt;std::memcpy(&savedDebt,payloadEnd,sizeof savedDebt);
  if(s.version>=20&&savedDebt.marks==0){
   if(savedDebt.due||savedDebt.active)return false;
  }else if(savedDebt.marks<=0||savedDebt.marks>counterCreditLimit||
     savedDebt.due<1||savedDebt.due>10000000||savedDebt.due<=s.courtState.floor||
     int64_t(savedDebt.due)-s.courtState.floor>4||savedDebt.active<0||savedDebt.active>1)return false;
  if(savedDebt.active){
   const auto& boss=s.enemies[kingSlot];
   if(savedDebt.due!=s.courtState.floor+1||s.run.mode!=1||boss.kind!=4||
      !(boss.wait>=0&&boss.wait<=kwietekIntroTime)||!std::isfinite(boss.wind)||
      !(boss.burst>=0&&boss.burst<=5)||!std::isfinite(boss.dead)||
      !(boss.phase>=0&&boss.phase<kwietekBurstsPerReload&&boss.phase==std::floor(boss.phase))||
      !std::isfinite(boss.ax)||!std::isfinite(boss.az))return false;
  }
 }
 DrivenPiece savedDriven{};
 if(s.version>=18){
  payloadEnd-=sizeof savedDriven;std::memcpy(&savedDriven,payloadEnd,sizeof savedDriven);
  if(savedDriven.slot< -1||savedDriven.slot>=kingSlot||!(savedDriven.life>=0&&savedDriven.life<=.5f))return false;
 }
 if(s.version>=17){payloadEnd-=sizeof savedBomb;std::memcpy(&savedBomb,payloadEnd,sizeof savedBomb);}
 if(!(savedBomb.age>=-1.f&&savedBomb.age<=bombFuse+bombBlastDuration&&
    savedBomb.cooldown>=0&&savedBomb.cooldown<=10.f))return false;
 for(vec2 point:{savedBomb.origin,savedBomb.target})
  if(!(std::abs(point.x)<32.f&&std::abs(point.y)<32.f))return false;
 if(s.version>=16){payloadEnd-=sizeof savedArcAge;std::memcpy(&savedArcAge,payloadEnd,sizeof savedArcAge);}
 if(!(savedArcAge>=0&&savedArcAge<=10.5f))return false;
 if(s.version>=15){payloadEnd-=sizeof arc;std::memcpy(&arc,payloadEnd,sizeof arc);}
 if(!std::isfinite(arc.cooldown)||arc.target< -1||arc.target>=N)return false;
 const uint8_t savedLayout=s.version>=14?payloadEnd[-1]:0;
 if(savedLayout>1)return false;
 const auto* suffix=payloadEnd-(s.version>=14?sizeof savedLayout:0);
 uint8_t savedLoadout=s.version>=13?*--suffix:0;
 if(s.version>=12)std::memcpy(&savedMarks,suffix-sizeof savedMarks,sizeof savedMarks);
 constexpr int scooterRank=Kukirin-QuickCastle,kikoRank=Pomeranian-QuickCastle;
 if(savedMarks>markLimit||(savedLoadout&~loadoutMask)||
    ((savedLoadout&scooterDisabled)&&!extraRanks[scooterRank])||
    ((savedLoadout&kikoDisabled)&&!extraRanks[kikoRank]))return false;
 if(s.version>=6){
  const size_t campaignBytes=s.version>=7?sizeof campaign:2*sizeof(uint32_t);
  const auto* at=data.data()+prefix+sizeof extras+sizeof savedMint+buildBytes+sizeof savedRelics;
  std::memcpy(campaign,at,campaignBytes);
  std::memcpy(&rivetCooldown,at+campaignBytes,sizeof rivetCooldown);
  if(!std::isfinite(rivetCooldown))return false;
  if(s.version>=7){
   at+=campaignBytes+sizeof rivetCooldown;
   std::memcpy(&banned,at,sizeof banned);
   std::memcpy(&savedTrial,at+sizeof banned,sizeof savedTrial);
   if(s.version>=9)std::memcpy(&savedDiscoveries,at+sizeof banned+sizeof savedTrial,sizeof savedDiscoveries);
   if(s.version>=10)savedLandmarks=at[sizeof banned+sizeof savedTrial+sizeof savedDiscoveries];
   if(s.version>=11)std::memcpy(&savedScooter,at+sizeof banned+sizeof savedTrial+sizeof savedDiscoveries+sizeof savedLandmarks,sizeof savedScooter);
  }
 }
 if(!std::isfinite(savedScooter.yaw)||std::abs(savedScooter.yaw)>Pi||
    !std::isfinite(savedScooter.wallYaw)||std::abs(savedScooter.wallYaw)>Pi||
    !(savedScooter.wallTime>=0&&savedScooter.wallTime<=1.f))return false;
 if((savedDiscoveries.opened&curseMask)&&!(savedDiscoveries.opened&(1u<<chestBit)))return false;
 if((savedDiscoveries.opened&guestContract)&&!(savedDiscoveries.opened&curseMask))return false;
 if((savedDiscoveries.opened&overtimeMask)&&(!s.courtState.defeated||
    !std::isfinite(s.courtState.timer)||s.courtState.timer<0||s.courtState.timer>60))return false;
 unsigned discoveryMask=s.version>=32?63u:s.version>=31?7u:3u;
 if(s.version>=35&&s.run.mode==counterMode&&savedRole==PieceRole::Knight)discoveryMask|=spillwayPaid;
 if((savedDiscoveries.opened&~discoveryMask)||savedDiscoveries.brass<0||savedDiscoveries.brass%cacheBrass||
    int64_t(savedDiscoveries.brass)>int64_t(s.courtState.floor)*cacheBrass||
    ((savedDiscoveries.opened&1u)&&savedDiscoveries.brass<cacheBrass))return false;
 if(campaign[0]>maximumDifficulty||campaign[1]>1)return false;
 // Low nibble is the current floor, two bits each for contacts and evidence.
 uint8_t evidence=0;
 if(s.version>=27){evidence=savedLandmarks>>6;savedLandmarks&=0x3f;}
 if(savedLandmarks>landmarkMask&&!(s.version>=29&&savedRoute==Route::Regular)&&(savedRoute!=Route::Subbasement||
    (savedLandmarks&landmarkMask)!=landmarkMask||(savedLandmarks>>4)>3))return false;
 if(savedTrial.phase>TrialPhase::Expired||!(savedTrial.time>=0&&savedTrial.time<=legacyTrialDuration)||
    savedTrial.captures<0||savedTrial.captures>s.courtState.captures)return false;
 const std::bitset<64> savedBans(banned);
 if((banned>>UpgradeCount)||savedBans[Recovery]||savedBans.count()>banishesPerRun)return false;
 if(campaign[2]!=legacyFinalFloor&&campaign[2]!=uint32_t(campaignLength(int(campaign[0]))))return false;
 if(campaign[1]&&s.courtState.floor<int(campaign[2]))return false;
 if((next.tradedHere||(next.paid&&savedWhiteDeal!=WhiteDeal::BorrowedTime))&&
    (!campaign[1]||s.courtState.floor<=int(campaign[2])||savedWhiteDeal==WhiteDeal::None))return false;
 if(s.run.mode==7&&(!campaign[1]||s.courtState.floor!=int(campaign[2])||!s.courtState.defeated))return false;
 if(s.run.mode!=1&&s.run.mode!=2&&s.run.mode!=5&&s.run.mode!=6&&s.run.mode!=7&&s.run.mode!=counterMode)return false;
 if(s.run.mode==counterMode&&(s.version<12||!s.courtState.defeated||!counterFloor(s.courtState.floor)))return false;
 if(s.run.mode==6&&(!s.courtState.summoned||s.courtState.defeated||
    s.enemies[kingSlot].phase!=-2.f||s.courtState.beat<0||s.courtState.beat>=3))return false;
 if(!(s.run.hp>0&&s.run.hp<=(savedWhiteDeal==WhiteDeal::ThreeHearts?3.f:6+2.f*s.courtState.vitality-next.paid))||s.courtState.floor<1||s.courtState.floor>10000000)return false;
 // A legacy run keeps its current XP threshold and pending selection. The
 // first committed level after loading installs the new curve.
 if(!(s.run.level>=1&&s.run.level<=levelLimit&&s.run.level==std::floor(s.run.level))||
    !(s.run.xp>=0&&std::isfinite(s.run.xp))||!(s.run.goal>=1&&std::isfinite(s.run.goal))||
    (s.run.mode==2&&s.run.xp<s.run.goal))return false;
 for(int weapon=0;weapon<3;++weapon){
  float rank=s.run.levels[weapon];
  if(!(rank>=0&&rank<=catalog[weapon].cap&&rank==std::floor(rank)))return false;
 }
 for(int id=Boots;id<legacyUpgradeCount;++id)if(s.rank[id]<0||s.rank[id]>rankLimit(id))return false;
 for(int id=SteelSpool;id<QuickCastle;++id)if(extras.ranks[id-SteelSpool]<0||extras.ranks[id-SteelSpool]>rankLimit(id))return false;
 for(int id:s.hand)if(id< -1||id>=UpgradeCount)return false;
 auto inside=[](float x,float z){return std::isfinite(x)&&std::isfinite(z)&&std::abs(x)<32&&std::abs(z)<32;};
 if(!inside(result.at.x,result.at.y)||!inside(result.hit.x,result.hit.y)||
    (result.ally&&(!next.played||!next.tape.floor||next.echoSlot||next.won))||
    (result.power!=PowerMode::Normal&&savedRoute!=Route::Foundry&&!savedDebt.active))return false;
 if(!inside(s.run.x,s.run.z)||!(s.run.clock>=0&&s.run.clock<=86400000.f)||!std::isfinite(s.run.kills)||s.run.kills<0||s.run.kills>1e9f)return false;
 if(!std::isfinite(s.run.weapon)||s.run.weapon!=std::floor(s.run.weapon)||s.run.weapon<0||s.run.weapon>(s.version>=17?BombSlot:s.version>=15?ArcSlot:s.version>=6?RivetSlot:s.version==1?2:SpoolSlot))return false;
 for(auto& u:s.enemies){
  if(!inside(u.x,u.z)||(u.kind!=0&&u.kind!=1&&u.kind!=2&&u.kind!=3&&u.kind!=4&&!variantKind(u.kind))||
     !std::isfinite(u.hp)||!std::isfinite(u.maxHp))return false;
  if(s.version<8){
   // Older checkpoints stored a touched flag in this field.
   if(u.kind==4)u.maxHp=std::max(u.hp,float(s.courtState.kingHealth));
   else if(u.maxHp>0)u.maxHp=std::max(u.hp+1.f,float(pieceHealth(u,s.courtState.floor,s.run.clock,int(campaign[0]))));
   else u.maxHp=std::max(u.hp,0.f);
  }else if(u.maxHp<0)return false;
 }
 for(uint32_t i=0;i<s.lootCount;i++){
  Drop drop;
  std::memcpy(&drop,data.data()+sizeof s+i*sizeof drop,sizeof drop);
  if(drop.type<Loot::Shard||drop.type>Loot::Crown||!inside(drop.x,drop.z))return false;
 }
 if(progress)*progress=runProgress(s.run,s.courtState.floor,campaign[1]!=0);
 if(!apply)return true;
 runPreset=preset;pendingFeats=0;
 night=next;mastery=progressWeapons;consequences=result;
 battleDamage=savedDamage;resetField();fieldPreview=false;field=savedField;
 roles={savedRole,PieceRole::Rook};route=savedRoute;
 if(savedLayout)dungeon.generateDistrict(s.courtState.seed,districtDepth(s.courtState.floor));
 else dungeon.generate(s.courtState.seed);
 banishedUpgrades=savedBans;
 banishedUpgrades.reset(Kukirin);banishedUpgrades.reset(Pomeranian);
 pieceMove={};knightHop={};hammerWave={};miracles=savedMiracles;passes=savedPasses;castleChain={};castleCanCheck=false;walkVelocity={};lastMinorUpgrade=-1;minorGrantSerial=0;driven=savedDriven;
 g=s.run;
 if(s.version<24)g.goal=levelGoal(int(g.level));
 disabledLoadout=savedLoadout;marks=s.version>=12?int(savedMarks):int(std::min(float(markLimit),g.kills+4.f*(s.courtState.floor-1)));callPomeranian();resetBursts();scooter={savedScooter.yaw,0,0};scooterContact=false;rivetShot={};runDifficulty=int(campaign[0]);runWon=campaign[1]!=0;runFinalFloor=int(campaign[2]);static_cast<CourtState&>(court)=s.courtState;mint=savedMint;carriedRelics=savedRelics;trial=savedTrial;discoveries=savedDiscoveries;placeMint();placeTrial();placeDiscoveries();placeLandmarks(savedLandmarks);placeChest();
 endingEvidence=evidence;
 if(route==Route::Archive&&usedLandmarks==landmarkMask)endingEvidence|=ShiftRegister;
 if(reserveStep==3)endingEvidence|=ReservePower;
 debt=savedDebt;runUnlocks=savedUnlocks;
 whiteDeal=savedWhiteDeal;whiteCastlePending=savedWhitePending;
 if(debt.active){setCollectionLayout();++kwietekMusicSerial;}
 resetEnemyDoors();
 std::copy(s.enemies,s.enemies+N,units);planScreens();std::copy(s.cards,s.cards+P,shots);
 std::copy(s.rank,s.rank+legacyUpgradeCount,ranks);std::copy(std::begin(extras.ranks),std::end(extras.ranks),ranks+legacyUpgradeCount);std::copy(extraRanks.begin(),extraRanks.end(),ranks+QuickCastle);std::copy(s.hand,s.hand+3,offers);
 // Earlier saves only had the recipe, never a per-weapon tally.
 if(s.version<37)for(int slot=0;slot<weaponKinds;slot++)
  if(rankOf(weaponUpgradeIds[slot])>=3&&rankOf(evolutions[slot].support))mastery.preset(slot);
 std::copy(s.previous,s.previous+3,previousOffers);rng=s.random;spawnCount=s.spawned;placeWhite();
 spawn=s.spawnTime;std::copy(s.cooldown,s.cooldown+3,cool);cool[SpoolSlot]=extras.cooldown;cool[RivetSlot]=rivetCooldown;cool[ArcSlot]=arc.cooldown;arcTarget=arc.target;arcAge=savedArcAge;bomb=savedBomb;castleCooldown=extras.castleRecovery;castleTime=0;spool=extras.spool;
 recoil=s.recoilValue;guardTimer=s.guard;echoAt=s.echo;echoX=s.ex;echoZ=s.ez;
 drops.resize(s.lootCount);court.target.resize(s.tileCount);
 const auto* at=data.data()+sizeof s;
 if(s.lootCount)std::memcpy(drops.data(),at,s.lootCount*sizeof(Drop));
 if(s.tileCount)std::memcpy(court.target.data(),at+sizeof(Drop)*s.lootCount,s.tileCount*sizeof(Dungeon::Cell));
 if(s.version<6&&std::all_of(std::begin(weaponUpgradeIds),std::begin(weaponUpgradeIds)+4,[](int id){return rankOf(id)>0;})){
  int equipped=weaponUpgradeIds[int(g.weapon)];
  int weakest=-1;
  for(int id:weaponUpgradeIds)if(id!=RivetGun&&id!=ArcLance&&id!=Bomb&&id!=equipped&&(weakest<0||rankOf(id)<rankOf(weakest)))weakest=id;
  if(weakest<3)g.levels[weakest]=0;else {ranks[SteelSpool]=0;spool={};}
 }
 if(g.mode==2){
  if(std::all_of(offers,offers+3,[](int id){return id<0;})||
     std::any_of(offers,offers+3,[](int id){return id>=0&&id!=Recovery&&!rankAvailable(id);}))draft();
  else if(keepSoloDraftRoute())std::copy(offers,offers+3,previousOffers);
  else for(int slot=0;slot<3;++slot)if(counterExclusive(offers[slot]))draft(slot);
 }
 if((night.cellFlags&BoothOpen)&&!openBooth())night.cellFlags&=~BoothOpen;
 dungeon.updateFlow(g.x,g.z);return true;
}
