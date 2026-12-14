#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include "legacy-rank-fixture.hpp"

static void restore(){
 auto checkpoint=captureRun();
 const auto evidence=endingEvidence;
 start(Hammer,97);
 assert(!endingEvidence&&unpack(checkpoint,true)&&endingEvidence==evidence);
}
static void explore(Route detour,bool finish){
 assert(counterFloor(court.floor)&&court.floor<runFinalFloor);
 advanceFloor(detour);
 court.arrival=0;
 for(unsigned i=0;i<landmarks.size();++i){
  if(!finish&&i==3&&detour==Route::Archive)break;
  auto p=landmarks[i].center;
  g.x=p.x;g.z=p.y;dungeon.updateFlow(g.x,g.z);
  assert(useLandmark()==int(i));
  restore();
 }
 if(detour==Route::Subbasement){
  assert(reserveOpen());
  for(unsigned i=0;i<(finish?3u:2u);i++){
   auto p=reserveContact(i);
   g.x=p.x;g.z=p.y;g.freeze=0;
   stepReserve(.01f);
   restore();
  }
 }
}
int main(){
 start(Hammer,117);
 auto old=captureV27();
 RunSave header;
 std::memcpy(&header,old.data(),sizeof header);
 header.version=26;
 header.checksum=digest(old);
 std::memcpy(old.data(),&header,sizeof header);
 endingEvidence=3;
 assert(unpack(old,true)&&!endingEvidence);
 for(int level:{0,4,8})for(bool archiveFirst:{false,true})for(bool complete:{false,true}){
  start(Hammer,173,level);
  while(court.floor<4)advanceFloor();
  explore(archiveFirst?Route::Archive:Route::Subbasement,complete);
  const int first=archiveFirst?ShiftRegister:ReservePower;
  assert(endingEvidence==(complete?first:0));
  while(court.floor<8){advanceFloor();restore();}
  if(level>=4)explore(archiveFirst?Route::Subbasement:Route::Archive,complete);
  while(court.floor<runFinalFloor)advanceFloor();
  court.summoned=court.defeated=true;
  court.seals=court.issued=court.quota();
  drops.clear();leaveDrop(Loot::Crown,g.x,g.z);g.freeze=0;g.mode=1;
  gather(crownSettleTime+.01f);
  assert(runWon&&g.mode==7);
  restore();
  assert(endingEvidence==(complete?(level>=4?3:first):0));
  assert(secretEnding()==complete);
  assert(endingDuration()==(complete?3.8f:0.f));
  if(complete){
   assert(endingAward()==(level>=4?ShiftEnding:archiveFirst?RegisterEnding:LiftEnding));
   profile={};awardRead=awardWrite=0;
   assert(unlockAward(endingAward())&&!unlockAward(endingAward()));
   Bytes restored;Profile copy{};
   decodeProfile(encodeProfile(profile,captureRun()),copy,restored);
   assert((copy.awards&(1u<<endingAward()))&&unpack(restored,true));
   assert(endingEvidence==(level>=4?3:first));
   screen=Screen::Victory;screenAge=endingDuration()+.2f;
   unlockCards.clear();unlockCard=0;unlockCards.push_back({nullptr,AscensionUnlock,1,false});
   assert(crowning()&&!unlockReviewVisible());
   invoke(0);
   assert(screen==Screen::Victory&&!crowning()&&unlockReviewVisible()&&unlockCard==0);
   screenAge=victoryCelebrationTime;
   unlockCards.clear();unlockCard=0;unlockCards.push_back({nullptr,AscensionUnlock,1,false});
   assert(!unlockReviewVisible());
   screenAge+=endingDuration();assert(unlockReviewVisible());
   accessibilityMode=true;assert(endingDuration()==0&&secretEnding());
   accessibilityMode=false;
   sandboxRun=true;incidentPage=0;assert(!secretEnding());
   sandboxRun=false;incidentPage=-1;
  }
 }
 puts("12 campaigns passed including partial objectives, both route orders, crown pickup, victory reload, unlock timing and incident isolation.");
}
