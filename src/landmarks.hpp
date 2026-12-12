#pragma once

enum LandmarkKind { RepairBench, DeadLetters, ObservationCell, KnockBell, RejectedRook, ArchiveReader, CircuitBreaker, GreedAltar, LandmarkCount };
struct Landmark {
 LandmarkKind kind;
 vec2 center;
};
static std::array<Landmark,4> landmarks{};
static uint8_t usedLandmarks=0;
static constexpr uint8_t landmarkMask=(1u<<landmarks.size())-1;
static int landmarkNotice=-1;
static float landmarkNoticeTime=0;
static constexpr const char* landmarkNames[]={
 "REPAIR WORKSHOP","DEAD LETTER OFFICE","OBSERVATION CELL","NIGHT BELL","REJECTED ROOK","SEALED FILE","CIRCUIT BREAKER","GREED ALTAR"
};

// The four isolation switches release a three-contact lock in the entrance.
// Keep progress separate from the ordinary landmark mask during play.
// These two bits travel with the campaign, separate from the current room.
enum EndingEvidence : uint8_t { ShiftRegister=1, ReservePower=2 };
static uint8_t endingEvidence=0;
static unsigned reserveStep=0;
static float reservePulse=0;
static void placeLandmarks(uint8_t used=0){
 int rooms[]={0,2,6,8};
 if(dungeon.authored){
  int next=0;
  for(int i=0;i<int(dungeon.rooms.size())&&next<int(std::size(rooms));++i){
   const auto role=dungeon.rooms[i].role;
   if(role==Dungeon::Role::Combat||role==Dungeon::Role::BrassVault||role==Dungeon::Role::FieldVault)
    rooms[next++]=i;
  }
 }
 std::array<LandmarkKind,5> deck={RepairBench,DeadLetters,ObservationCell,KnockBell,RejectedRook};
 unsigned seed=court.seed^0x9e3779b9u;
 for(unsigned i=deck.size()-1;i>0;--i){
  seed=seed*1664525u+1013904223u;
  std::swap(deck[i],deck[(seed>>16)%(i+1)]);
 }
 // Regular floors share the two route-specific switch bits with the altar.
 greedTier=route==Route::Regular?used>>4:0;
 if(route==Route::Regular)deck[seed%landmarks.size()]=GreedAltar;
 for(unsigned i=0;i<landmarks.size();++i){
  auto tile=dungeon.rooms[rooms[i]].center;
  const auto kind=route==Route::Archive?ArchiveReader:route==Route::Subbasement?CircuitBreaker:deck[i];
  landmarks[i]={kind,{Dungeon::center(tile.x),Dungeon::center(tile.z)}};
 }
 reserveStep=route==Route::Subbasement?used>>4:0;reservePulse=0;
 usedLandmarks=used&landmarkMask;landmarkNotice=-1;landmarkNoticeTime=0;
}
// One in five rejected pieces is still awake. Stable across checkpoint reloads.
static bool mirrorPiece(){return (court.seed>>8)%5==0;}
static bool landmarkUsed(unsigned index){return (usedLandmarks&(1u<<index))!=0;}
static int landmarkAt(float radius){
 vec2 player(g.x,g.z);
 for(unsigned i=0;i<landmarks.size();++i){
  vec2 offset=player-landmarks[i].center;
  if(glm::dot(offset,offset)<=radius*radius&&dungeon.clear(g.x,g.z,landmarks[i].center.x,landmarks[i].center.y,.08f))return int(i);
 }
 return -1;
}
static int letterXp(){return 2+std::min(court.floor/2,4);}
static int useLandmark(){
 if(g.mode!=1)return -1;
 int index=landmarkAt(1.48f);
 if(index<0||landmarkUsed(index))return -1;
 const auto kind=landmarks[index].kind;
 if(kind==GreedAltar){
  if((landmarkNotice==index&&landmarkNoticeTime>0)||greedTier>=3||court.defeated||g.hp<=0||debt.active||trial.phase==TrialPhase::Running)return -1;
  ++greedTier;
  if(greedTier==3)usedLandmarks|=1u<<index;
  landmarkNotice=index;landmarkNoticeTime=1.1f;
  return index;
 }
 if(kind==ArchiveReader&&court.issued<court.quota()){
  ++court.issued;
  leaveDrop(Loot::Seal,g.x,g.z);
 }else if(kind==CircuitBreaker||kind==ArchiveReader){
  g.xp+=letterXp();balance::gainedXp(letterXp());
 }else if(kind==RepairBench){
  if(g.hp>=court.maxHP())return -1;
  balance::heal(g.hp,std::min(float(court.maxHP()),g.hp+2.f));
 }else if(kind==RejectedRook&&mirrorPiece()){
  if(g.hp<court.maxHP())balance::heal(g.hp,g.hp+1);
  else earnMarks(12);
  emitBurst(BurstKind::Repair,g.x,.47f,g.z);
 }else if(kind==DeadLetters){g.xp+=letterXp();balance::gainedXp(letterXp());}
 usedLandmarks|=1u<<index;
 if(kind==ArchiveReader&&usedLandmarks==landmarkMask)endingEvidence|=ShiftRegister;
 landmarkNotice=index;landmarkNoticeTime=3.25f;
 return index;
}

static bool reserveOpen(){
 return route==Route::Subbasement&&!debt.active&&usedLandmarks==landmarkMask;
}
static vec2 reserveContact(unsigned step){
 const float side=court.seed&1?1.f:-1.f;
 return step==1?vec2(0,1.18f):vec2(step==0?side*2:-side*1.35f,0);
}
static void stepReserve(float dt){
 reservePulse=std::max(0.f,reservePulse-dt);
 if(!reserveOpen()||reserveStep>=3)return;
 auto p=reserveContact(reserveStep);
 auto touches=[&](const Run& rook){
  return rook.hp>0&&rook.freeze<=0&&glm::distance(vec2(rook.x,rook.z),p)<=.61f;
 };
 if(!touches(g)&&!(coopActive&&touches(guestRook)))return;
 ++reserveStep;reservePulse=1.4f;
 emitBurst(reserveStep==3?BurstKind::Royal:BurstKind::Check,p.x,.15f,p.y);
 if(reserveStep==3){endingEvidence|=ReservePower;earnMarks(40);}
 else if(!court.defeated)queueEnemyWave(3);
}
