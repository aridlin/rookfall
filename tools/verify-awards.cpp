#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

int main(){
 sound=false;
 start(Hammer,117);
 show(Screen::Awards);
 for(int first=0;first<AwardCount;first+=awardsPerPage){
  assert(awardPage*awardsPerPage==first);
  invoke(1);
 }
 assert(awardPage==0);
 for(bool reduced:{false,true})for(bool audio:{false,true})for(bool rare:{false,true}){
  screen=Screen::Over;screenAge=1.f;accessibilityMode=reduced;sound=audio;
  buildUnlockReview(1u<<(rare?FinalCrown:FirstMint),0);
  assert(unlockReviewVisible()&&unlockCards[0].rare==rare);
  effectMix={};effectMix.collecting=true;
  tickUnlockReview(.01f);
  assert(effectMix.count==int(audio));
  if(audio)assert(effectMix.events[0].id==(rare?RoyalCardCue:DraftLockCue));
  effectMix.count=0;
  tickUnlockReview(unlockBurstTime-.02f);
  assert(!effectMix.count);
  tickUnlockReview(.05f);
  assert(effectMix.count==int(audio&&!reduced&&rare));
  if(effectMix.count)assert(effectMix.events[0].id==FirstNote+9);
  effectMix.count=0;
  tickUnlockReview(.16f);assert(!effectMix.count);
 }
 puts("All award pages and unlock cue timings passed with audio and reduced motion toggled.");
}
