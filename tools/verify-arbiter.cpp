#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include <set>

static void finishCut(){
 assert(irisDuration>0);
 for(int i=0;i<80&&irisDuration>0;++i)tickFrame(1.f/60);
 assert(!irisDuration&&boardCut==BoardCut::None);
}
int main(){
 sound=false;sandboxRun=true;
 std::set<chessPuzzle::Position> seen;
 int alternatives=0;
 for(auto puzzle:arbiterPuzzles){
  auto board=chessPuzzle::readPosition(puzzle.position);
  assert(seen.insert(board).second);
  if(puzzle.moves==2)assert(chessPuzzle::solution(board,1).from<0);
  int victories=0;
  for(auto choice:chessPuzzle::moves(board,1)){
   if(!chessPuzzle::winsAfter(chessPuzzle::play(board,choice),puzzle.moves))continue;
   ++victories;
   arbiter={};arbiter.board=board;arbiter.remaining=puzzle.moves;
   arbiterPress(choice.from);arbiterPress(choice.to);
   if(puzzle.moves==2){
    advanceArbiter(.4f);
    assert(arbiter.turn==ArbiterTurn::White);
    auto next=chessPuzzle::solution(arbiter.board,1);
    arbiterPress(next.from);arbiterPress(next.to);
   }
   assert(arbiter.turn==ArbiterTurn::Mate);
  }
  assert(victories>0);alternatives+=victories-1;
 }
 assert(alternatives>0);
 for(bool reduced:{false,true}){
  accessibilityMode=reduced;
  start(Hammer,771);screen=Screen::Play;g.mode=6;court.beat=0;
  foldBoard(BoardCut::Enter,openArbiter);finishCut();
  assert(screen==Screen::Puzzle);
  arbiter.turn=ArbiterTurn::Retry;
  auto initial=arbiter.board;advanceArbiter(.1f);finishCut();
  assert(initial==arbiter.board);
  std::set<chessPuzzle::Position> run;
  for(int round=0;round<3;++round){
   assert(court.beat==round&&run.insert(arbiter.board).second);
   while(arbiter.turn==ArbiterTurn::White){
    auto pick=chessPuzzle::solution(arbiter.board,arbiter.remaining);assert(pick.from>=0);
    arbiterPress(pick.from);arbiterPress(pick.to);
    if(arbiter.turn==ArbiterTurn::Black)advanceArbiter(.4f);
   }
   assert(arbiter.turn==ArbiterTurn::Mate);
   advanceArbiter(.85f);finishCut();
  }
  assert(screen==Screen::Play&&g.mode==1&&court.defeated);
 }
 printf("%zu puzzles, %d alternative solutions, retry, round swap, mate exit and reduced motion passed.\n",seen.size(),alternatives);
}
