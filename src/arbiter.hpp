#pragma once
#include "chess_puzzle.hpp"

static constexpr int arbiterRounds=3,arbiterHintButton=64,arbiterExitButton=65,arbiterThrowModeButton=66,arbiterThrowButton=67;
// Two equal pools. A run draws one mate in one and two distinct mates in two.
static constexpr chessPuzzle::Puzzle arbiterPuzzles[]={
 {"k7/2K5/2R5/8/8/8/8/1R6",1},
 {"8/8/8/4QN2/8/3k2p1/8/3K4",1},
 {"8/8/8/4Q3/8/3k1K2/8/B2r4",1},
 {"7k/3Q4/5K2/8/8/8/8/8",1},
 {"8/8/8/6K1/8/6k1/5R1p/4N3",1},
 {"8/7k/8/8/6R1/3K4/6R1/8",1},
 {"8/8/3R3n/1K1pR3/3k2r1/5R2/8/8",1},
 {"8/8/8/7N/6N1/7p/R4K2/7k",1},
 {"2k1K3/7b/3B4/8/7r/8/8/5B2",1},
 {"5k2/5r1Q/8/1K6/8/8/B7/8",1},
 {"3k3b/6R1/8/8/1R6/3N4/5K2/8",1},
 {"3N1k2/8/3K4/6RB/8/3p4/8/8",1},
 {"7k/8/4BK2/r7/5pQ1/8/5B2/r7",1},
 {"5r2/2K5/1B6/7r/2B5/8/3N1r2/k7",1},
 {"8/1r6/8/k1K1R3/8/8/8/5R2",1},
 {"K7/2b5/k3N3/8/2N5/7p/8/8",1},
 {"k5B1/8/K7/8/8/5r2/1R6/6n1",1},
 {"8/8/1B1p3Q/r7/6K1/8/R7/3k4",1},
 {"8/8/5p2/8/1N6/K6n/2B5/k3b1R1",1},
 {"1b5k/8/4B2K/8/7N/8/4R3/8",1},
 {"3k1K2/8/6p1/2B5/2b5/7B/8/8",1},
 {"1k4b1/1b1R4/8/8/b5K1/1QR5/8/8",1},
 {"8/4K2k/n7/8/8/6R1/6R1/8",1},
 {"8/8/8/4B3/3R2Pk/2r5/7K/8",1},
 {"8/8/8/8/7K/1Q6/8/6k1",2},
 {"8/7B/8/1r6/7K/8/6k1/4Q3",2},
 {"R7/8/7K/4R3/8/8/7k/8",2},
 {"8/4p3/k2N4/8/1Q6/8/8/5K2",2},
 {"4R3/8/N7/2p5/5K2/8/8/7k",2},
 {"8/8/8/8/2K1N3/p7/4Q3/2k5",2},
 {"6R1/6B1/8/6K1/3R2b1/8/7k/8",2},
 {"k7/5n2/2N4Q/3p4/8/8/7b/1RK5",2},
 {"8/8/8/nN6/2p5/8/2R3N1/k4K2",2},
 {"8/3R4/8/8/2K2Rpk/8/7N/8",2},
 {"8/8/2p3B1/8/B7/7n/4R3/k4K2",2},
 {"8/3N3k/1n6/2K4P/6R1/8/4r3/2b5",2},
 {"6B1/2k5/K3b3/8/8/4B3/8/3Q4",2},
 {"8/8/4Q1b1/8/3K4/8/6k1/RR6",2},
 {"3k4/N7/4K3/5Rp1/8/8/8/8",2},
 {"8/2K5/k4P2/8/2n5/8/4Q1R1/8",2},
 {"7k/2N5/5R2/5Bp1/8/8/8/3K4",2},
 {"5Q2/1n6/8/6k1/8/BK5R/8/8",2},
 {"4K1B1/8/8/4R3/4p1b1/8/6R1/7k",2},
 {"3k4/6NR/8/7r/1R6/7r/6K1/8",2},
 {"2k2B2/8/2p1K3/8/2N5/3p4/1R6/8",2},
 {"7B/2k5/3R4/8/5p1Q/8/8/1K6",2},
 {"1K1k4/8/8/8/8/p7/8/6RR",2},
 {"8/4K2k/8/1p6/2Q4N/8/8/8",2},
};
enum class BoardCut { None, Enter, Leave, Exchange };
static BoardCut boardCut=BoardCut::None;
static void foldBoard(BoardCut kind,void (*change)()){
 boardCut=kind;
 irisCut(change,accessibilityMode?.05f:kind==BoardCut::Exchange?.14f:.31f);
}
enum class ArbiterTurn { White, Black, Retry, Mate };
struct ArbiterBoard {
 bool friendly=false;
 chessPuzzle::Position board{};
 chessPuzzle::Move last{},hint{};
 chessPuzzle::Defense reply{};
 ArbiterTurn turn=ArbiterTurn::White;
 int cursor=52,selected=-1,remaining=0;
 float wait=0,boardAge=0,markAge=0,moveAge=1,hintNotice=0;
};
static ArbiterBoard arbiter;
struct CheckerThrow {
 bool active=false,hit=false;
 float age=0,flight=-1;
};
static CheckerThrow checkerThrow;
static constexpr float checkerThrowDuration=.48f,checkerAim=.73f,checkerWindow=.082f;
static float checkerNeedle(){
 float phase=std::fmod(checkerThrow.age*1.12f,2.f);
 return phase<=1.f?phase:2-phase;
}

static void setPosition(const chessPuzzle::Puzzle& puzzle,bool friendly){
 arbiter={};arbiter.friendly=friendly;
 arbiter.board=chessPuzzle::readPosition(puzzle.position);
 arbiter.remaining=puzzle.moves;
 for(int i=56;i>=0;i-=8){
  for(int j=0;j<8;j++)if(arbiter.board[i+j]>0){arbiter.cursor=i+j;return;}
 }
}
static void resetArbiter(){
 constexpr unsigned size=sizeof arbiterPuzzles/sizeof arbiterPuzzles[0]/2;
 const auto first=(court.seed>>11)%size,second=(court.seed>>4)%size;
 const auto third=(second+1+(court.seed%(size-1)))%size;
 auto& puzzle=arbiterPuzzles[court.beat==0?first:size+(court.beat==1?second:third)];
 setPosition(puzzle,false);
}
static void resetBlackPuzzle(){
 setPosition(arbiterPuzzles[whiteMix(court.seed^0xb1ac4u)%(std::size(arbiterPuzzles)/2)],true);
}
static void openBlackPuzzle(){
 resetBlackPuzzle();checkerThrow={};
 show(Screen::Puzzle);
 if(sound)playClip(BoardMove,.64f);
}
static void returnToBlack(){
 if(arbiter.turn==ArbiterTurn::Mate)night.mateSolved=night.bare=true;
 arbiter={};
 show(Screen::WhiteOffer,blackMate);
 if(night.campaign)checkpoint(true);
}
static void openArbiter(){
 resetArbiter();checkerThrow={};
 checkerThrow.active=onlineMatch()?onlineDumbassMode:dumbassMode;
 show(Screen::Puzzle);
 if(sound)playClip(BoardMove,.64f);
}
static void winArbiter(){
 auto& judge=units[kingSlot];judge.hp=0;judge.dead=bossBreakDuration;
 court.warning=court.strike=0;court.target.clear();
 if(sound)playClip(RoyalShearCue,.64f);
 court.defeated=true;
 balance::hit(7,4,0,0,balance::ArbiterEnemy);
 recordCapture();g.score+=1500*court.floor;
 if(!checkerThrow.active){
  if(night.campaign)profile.black.clues|=Judgement;
  unlockAward(PuzzleMate);
 }
 checkerThrow={};unlockAward(RoyalCapture);
 leaveDrop(Loot::Crown,g.x,g.z);
 g.inv=std::max(g.inv,1.5f);g.mode=1;
 flashAge=10;runIris=false;
 show(Screen::Play);
 checkpoint();
}
static void advanceArbiter(float dt){
 auto& a=arbiter;
 a.boardAge+=dt;
 a.moveAge+=dt;
 if(a.hintNotice>0){a.hintNotice=std::max(0.f,a.hintNotice-dt);if(a.hintNotice==0)renderRequested=true;}
 if(a.markAge>0){
  a.markAge=std::max(0.f,a.markAge-dt);
  if(a.markAge==0)renderRequested=true;
 }
 if(a.turn==ArbiterTurn::White||(a.wait-=dt)>0)return;
 renderRequested=true;
 if(a.turn==ArbiterTurn::Mate){
  if(a.friendly){foldBoard(BoardCut::Leave,returnToBlack);return;}
  if(court.beat+1==arbiterRounds){foldBoard(BoardCut::Leave,winArbiter);return;}
  foldBoard(BoardCut::Exchange,[]{
   ++court.beat;resetArbiter();checkpoint();
   if(sound)playClip(BoardMove,.48f);
  });
 }else if(a.turn==ArbiterTurn::Retry)foldBoard(BoardCut::Exchange,a.friendly?resetBlackPuzzle:resetArbiter);
 else{
  if(a.reply.move.from>=0){
   a.board=chessPuzzle::play(a.board,a.reply.move);a.last=a.reply.move;a.moveAge=0;
   if(sound)playClip(BoardReply,.55f);
  }
  if(a.reply.refutes){
   a.turn=ArbiterTurn::Retry;a.wait=.20f;
  }else a.turn=ArbiterTurn::White;
 }
}
static void leaveArbiter(){
 if(arbiter.friendly){foldBoard(BoardCut::Leave,returnToBlack);return;}
 if(coopActive){leaveCoop();return;}
 if(sandboxRun){leaveSandbox();return;}
 checkpoint(true);
 if(!saveError)show(Screen::Title,1);
}
static void changeCheckerMode(){
 if(checkerThrow.flight>=0)return;
 bool open=!checkerThrow.active;
 checkerThrow={};checkerThrow.active=open;
 if(open)clearInput();
 renderRequested=true;
}
static void throwChecker(){
 if(checkerThrow.flight>=0)return;
 checkerThrow.hit=std::abs(checkerNeedle()-checkerAim)<=checkerWindow;
 checkerThrow.flight=0;
 if(sound)playClip(CardCut,.68f);
}
static void failCheckerThrow(){
 g.mode=3;
 checkerThrow={};
 if(!sandboxRun&&!coopActive){recordDefeat();saveProgress({},true);}
 show(Screen::Over);
}
static void advanceCheckerThrow(float dt){
 checkerThrow.age+=dt;
 if(checkerThrow.flight<0)return;
 float before=checkerThrow.flight;
 checkerThrow.flight+=dt;
 if(before<checkerThrowDuration&&checkerThrow.flight>=checkerThrowDuration){
  if(sound)playClip(checkerThrow.hit?BoardMate:RookDamageCue,.76f);
  if(!checkerThrow.hit){
   g.hp=std::max(0.f,g.hp-1.f);++court.hits;court.lastLoss=1;balance::received(4,1,balance::ArbiterEnemy);
   if(g.hp>0)checkpoint(true);
  }
 }
 if(checkerThrow.flight<checkerThrowDuration+.27f)return;
 if(checkerThrow.hit){irisCut(winArbiter,.16f);return;}
 if(g.hp<=0.f){irisCut(failCheckerThrow,.085f);return;}
 checkerThrow.flight=-1;
}
static void arbiterPress(int square){
 auto& a=arbiter;
 if(checkerThrow.active){
  if(square==arbiterThrowModeButton)changeCheckerMode();
  else if(square==arbiterThrowButton)throwChecker();
  return;
 }
 if(square==arbiterExitButton){leaveArbiter();return;}
 if(a.turn!=ArbiterTurn::White)return;
 if(square==arbiterHintButton){
  if(a.hint.from>=0)return;
  if(!a.friendly&&g.hp<=1.f){a.hintNotice=1.6f;return;}
  auto hint=chessPuzzle::solution(a.board,a.remaining);
  if(hint.from<0)return;
  a.hint=hint;
  if(a.friendly){if(sound)playClip(BoardMove,.42f);return;}
  g.hp-=1.f;++court.hits;balance::received(6,1);
  if(sound)playClip(Hurt,.63f);
  checkpoint(true);
  return;
 }
 if(square<0||square>=64)return;
 a.cursor=square;
 if(a.board[square]>0){
  a.selected=a.selected==square?-1:square;
  return;
 }
 if(a.selected<0)return;
 chessPuzzle::Move move{a.selected,square};
 if(!chessPuzzle::legal(a.board,move,1)){a.markAge=.36f;return;}
 bool capture=a.board[square]!=0;
 a.board=chessPuzzle::play(a.board,move);
 a.hint={};a.selected=-1;a.last=move;a.moveAge=0;
 if(sound)playClip(capture?BoardReply:BoardMove,.65f);
 auto replies=chessPuzzle::moves(a.board,-1);
 if(replies.empty()&&chessPuzzle::inCheck(a.board,-1)){
  a.turn=ArbiterTurn::Mate;a.wait=.78f;
  if(sound)playClip(BoardMate,.64f);
 }else{
  a.turn=ArbiterTurn::Black;a.wait=.31f;
  a.reply=chessPuzzle::defense(a.board,--a.remaining);
 }
}
static void arbiterKey(int key){
 auto& a=arbiter;
 if(checkerThrow.active){
  if(key==4)throwChecker();
  if(key==5)changeCheckerMode();
  return;
 }
 if(key==4)arbiterPress(a.cursor);
 else if(key==5){if(a.selected>=0)a.selected=-1;else leaveArbiter();}
 else if(key==11)arbiterPress(arbiterHintButton);
 else if(key>=0&&key<4){
  int x=a.cursor%8,z=a.cursor/8;
  x=std::clamp(x+(key==1)-(key==0),0,7);
  z=std::clamp(z+(key==3)-(key==2),0,7);
  a.cursor=z*8+x;
 }
}
