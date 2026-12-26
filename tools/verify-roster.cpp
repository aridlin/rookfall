#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static int cards(int type){
 return int(std::count_if(unlockCards.begin(),unlockCards.end(),[&](const auto& c){return c.category==type;}));
}
static void restart(){
 decodeProfile(loadedRecord,profile,savedRun);
 show(Screen::Title,1);resumeRun();
}
static void clearCampaign(){
 while(court.floor<runFinalFloor)advanceFloor();
 court.summoned=court.defeated=true;
 court.seals=court.issued=court.quota();
 drops.clear();leaveDrop(Loot::Crown,g.x,g.z);g.freeze=0;g.mode=1;
 tickFrame(crownSettleTime+.02f);
 for(int i=0;i<60&&screen==Screen::Play;++i)tickFrame(.02f);
 assert(screen==Screen::Victory&&runWon);
}
int main(){
 sound=false;accessibilityMode=true;
 using P=PieceRole;
 assert(pieceMask(Profile{})==1);
 for(int i=1;i<coreRoleCount;++i){
  auto role=P(i);const auto& path=piecePaths[i];Profile test{};
  test.lifetime.captures=path.captures-1;assert(!pieceUnlocked(test,role));
  ++test.lifetime.captures;assert(pieceUnlocked(test,role));
  test={};test.awards=1u<<path.award;
  assert(pieceMask(test)==(1u|pieceBit(role)));
  test={};test.heirloom=uint8_t(i+1);test.rosterAtStart=63;
  decodeProfile(encodeProfile(test,{}),test,savedRun);
  assert(!test.heirloom&&!test.rosterAtStart);
 }
 // No milestone, crown or inherited role substitutes for the code.
 Profile all{};
 all.awards=UINT32_MAX;all.feats=extraAwardMask;all.crowns=63;
 all.lifetime.captures=1000000;all.legacyRole=int(P::Fishguy);
 assert(!pieceUnlocked(all,P::Fishguy));
 all.feats|=crossingBit;assert(pieceUnlocked(all,P::Fishguy));
 assert(rosterStorage(0x3f)==(31|newCrown));
 assert(rosterStorage(31|pieceBit(P::Fishguy))==0x5f);
 for(int mask=0;mask<128;mask++)assert(rosterStorage(rosterStorage(mask))==mask);
 chosenRole=P::Fishguy;
 assert(localRole()==P::Rook&&roomRole()==P::Rook&&crownGoal()==5);
 profile.feats|=crossingBit;
 assert(localRole()==P::Fishguy&&roomRole()==P::Rook&&crownGoal()==6);
 chosenRole=P::Rook;profile={};
 // Old saves had no roster. An ongoing run is still playable and retains its piece.
 start(Hammer,117);roles[0]=P::Bishop;
 profile.awards=introSeen;profile.black.clues=Named;profile.black.visits=3;
 loadedRecord=encodeProfile(profile,captureRun());
 restart();assert(roles[0]==P::Bishop&&chosenRole==P::Bishop&&pieceMask(profile)==5);
 checkpoint(true);restart();assert(pieceMask(profile)==5&&profile.black.visits==3);
 assert(profile.black.clues==Named&&!profile.black.reserved);
 for(auto c:profile.black.lost.padding)assert(!c);

 // The locked start path must not delete an existing checkpoint.
 auto old=savedRun;
 show(Screen::Title);chosenRole=P::Queen;invoke(0);
 assert(screen==Screen::Roster&&old==savedRun);
 invoke(rosterBack);chosenRole=P::Queen;beginRun();
 assert(screen==Screen::Roster&&old==savedRun);
 invoke(rosterSelect);assert(screen==Screen::Roster);
 invoke(rosterEquip);assert(!profile.heirloom);
 invoke(rosterBack);assert(chosenRole==P::Rook);

 // Dismissing several unlocks must still prioritize the new piece over
 // an old one that comes first in the carousel.
 profile={};profile.awards=introSeen|brassPartySeen|(1u<<RoyalCapture);
 beginRun();assert(unlockAward(PuzzleMate));saveProgress({});show(Screen::Over);
 assert(cards(PieceUnlock)==1&&nextPiece()==P::Bishop);
 acknowledgeUnlocks(true);assert(!unlockReviewPending()&&nextPiece()==P::Bishop);

 profile={};profile.awards=introSeen|brassPartySeen;
 profile.lifetime.captures=16;beginRun();
 assert(screen==Screen::Play&&profile.rosterAtStart==1);
 g.kills=4;checkpoint(true);restart();assert(profile.lifetime.captures==20&&pieceMask(profile)==3);
 assert(unlockAward(PuzzleMate));g.kills=5;
 recordRunResult(RunResult::Defeat);saveProgress({});show(Screen::Over);
 assert(cards(PieceUnlock)==2&&cards(HeirloomUnlock)==0);
 assert(profile.lifetime.captures==21&&offerNextPiece()&&nextPiece()==P::Knight);
 acknowledgeUnlocks(true);invoke(nextPieceButton());assert(roles[0]==P::Knight);
 clearCampaign();
 assert(profile.crowns==2&&cards(HeirloomUnlock)==1&&cards(PieceUnlock)==1);
 assert(pieceUnlocked(profile,P::Queen)&&profile.lifetime.victories==1);
 restart();assert(cards(HeirloomUnlock)==1&&cards(PieceUnlock)==1);
 acknowledgeUnlocks(true);restart();assert(!cards(HeirloomUnlock)&&!cards(PieceUnlock));
 assert(profile.lifetime.victories==1);
 show(Screen::Title,1);invoke(titleRoster);invoke(1);invoke(rosterEquip);
 assert(profile.heirloom==2);
 restart();assert(profile.heirloom==2&&!hasRelic(CounterPunchDie));
 chosenRole=P::Rook;beginRun();assert(hasRelic(CounterPunchDie));
 checkpoint(true);restart();assert(hasRelic(CounterPunchDie));
 clearCampaign();assert(profile.crowns==3&&cards(HeirloomUnlock)==1);
 acknowledgeUnlocks(true);show(Screen::Title,1);invoke(titleRoster);invoke(0);invoke(rosterEquip);
 beginRun();assert(hasRelic(CounterDeadbolt)&&!hasRelic(CounterPunchDie));
 clearCampaign();assert(cards(HeirloomUnlock)==0&&crownCount()==2);
 acknowledgeUnlocks(true);
 const Bytes checkpointBytes=savedRun;
 profile.feats|=crossingBit;
 profile.black.lost.role=uint8_t(P::Fishguy);profile.black.lost.frames=3;
 assert(validLostBuild(profile.black.lost));
 for(int i=0;i<roleCount;++i){
  auto role=P(i);awardPieceCrown(profile,role);
  profile.heirloom=i+1;profile.rosterAtStart=pieceMask(profile)|newCrown;
  Profile check;Bytes run;
  decodeProfile(encodeProfile(profile,checkpointBytes),check,run);
  assert(crossingOwned(check)&&check.rosterAtStart==profile.rosterAtStart);
  assert(check.black.lost.role==uint8_t(P::Fishguy)&&check.black.lost.frames==3);
  assert(check.heirloom==i+1&&run==checkpointBytes&&check.crowns==profile.crowns);
  carriedRelics=0;applyHeirloom(check);
  assert(carriedRelics==(1u<<heirloomFor(role).relic));
 }
 assert(crownCount()==roleCount);
 auto clean=encodeProfile(profile,{});
 assert(clean.size()==profileHeaderSize);
 Profile empty;Bytes unused;
 clean.back()^=1;decodeProfile(clean,empty,unused);assert(pieceMask(empty)==1&&!empty.heirloom);
 sandboxRun=true;beginRun();assert(!hasRelic(CounterRatchet)&&checkpointBytes==savedRun);
 sandboxRun=false;coopActive=true;beginRun();assert(!hasRelic(CounterRatchet)&&checkpointBytes==savedRun);
 puts("Roster thresholds, legacy roles, unlock cards, victories, save/reload, exclusive rewards, sandbox and co-op passed.");
}
