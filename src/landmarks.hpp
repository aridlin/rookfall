#pragma once

enum LandmarkKind { RepairBench, DeadLetters, ObservationCell, KnockBell, RejectedRook, ArchiveReader, CircuitBreaker, LandmarkCount };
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
 "REPAIR WORKSHOP","DEAD LETTER OFFICE","OBSERVATION CELL","NIGHT BELL","REJECTED ROOK","SEALED FILE","CIRCUIT BREAKER"
};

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
 for(unsigned i=0;i<landmarks.size();++i){
  auto tile=dungeon.rooms[rooms[i]].center;
  const auto kind=route==Route::Archive?ArchiveReader:route==Route::Subbasement?CircuitBreaker:deck[i];
  landmarks[i]={kind,{Dungeon::center(tile.x),Dungeon::center(tile.z)}};
 }
 usedLandmarks=used;landmarkNotice=-1;landmarkNoticeTime=0;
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
 landmarkNotice=index;landmarkNoticeTime=3.25f;
 return index;
}
