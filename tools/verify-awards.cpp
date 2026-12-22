#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

int main(){
 sound=false;
 for(int i=0;i<3;i++){start(Hammer,i);recordDefeat();}
 assert(!unlockedAward(PunchingBag));
 recordRunResult(RunResult::Victory);
 for(int i=0;i<3;i++){start(Hammer,i);recordDefeat();}
 assert(!unlockedAward(PunchingBag));
 runWon=true;recordDefeat();
 for(int i=0;i<4;i++){
  start(Hammer,i);recordDefeat();
  Profile restored;Bytes run;
  decodeProfile(encodeProfile(profile,{}),restored,run);profile=restored;
  assert(unlockedAward(PunchingBag)==(i==3));
 }
 assert(profile.feats==punchingBagBit&&awardWrite==1);
 recordDefeat();assert(awardWrite==1);
 profile={};awardWrite=awardRead=0;
 start(Hammer,117);
 assert(!awardVisible(ComplexFeelings)&&!awardVisible(PainfulMemories));
 show(Screen::WhiteOffer);blackDialogue::exchange={};
 const float clock=g.clock;
 invoke(blackTalk);
 for(int i=0;i<2;i++)invoke(blackSpeech);
 assert(!unlockedAward(ComplexFeelings));
 invoke(blackSpeech);
 assert(unlockedAward(ComplexFeelings)&&!awardVisible(PainfulMemories));
 assert(awardVisible(ComplexFeelings)&&awardWrite==1);
 // Even advancing the last page or waiting cannot disclose the next topic.
 for(int i=0;i<20;i++){invoke(blackSpeech);invoke(blackIdentity);invoke(blackTalk);}
 assert(night.talks.heard==WhiteTopic);
 for(int i=0;i<250;i++)tickFrame(.05f);
 assert(!unlockedAward(PainfulMemories)&&blackCanAsk(blackTalk));
 invoke(blackTalk);
 for(int i=0;i<54;i++)tickFrame(.05f);
 assert(g.clock==clock&&unlockedAward(PainfulMemories)&&awardVisible(PainfulMemories));
 // The first notification expired during the cooldown.
 assert(awardWrite-awardRead==1&&awardQueue[awardRead]==PainfulMemories&&night.talks.full());
 checkBlackMention();assert(awardWrite-awardRead==1);
 for(int i=0;i<350;i++)tickFrame(.05f);
 assert(!blackCanAsk(blackIdentity)&&!blackCanAsk(blackTalk));
 assert(awardRead==awardWrite);
 Profile copy;Bytes stored;
 decodeProfile(encodeProfile(profile,captureRun()),copy,stored);
 profile=copy;
 assert(unpack(stored,true)&&unlockedAward(PainfulMemories)&&unlockedAward(ComplexFeelings));
 awardRead=awardWrite=0;awardAge=0;
 assert(!awardVisible(LastOperator));
 assert(unlockAward(LastOperator)&&awardVisible(LastOperator));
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
