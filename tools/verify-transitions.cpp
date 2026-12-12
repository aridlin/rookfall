#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static int cuts=0;
static void changeRoom(){++cuts;screen=Screen::Puzzle;}
int main(){
 sound=false;
 for(bool reduced:{false,true}){
  accessibilityMode=reduced;
  screen=Screen::Play;
  cuts=0;
  irisCut(changeRoom,.2f);
  for(int frame=0;frame<4;++frame){
   tickFrame(.1f);
   assert(cuts==(frame>=1));
   assert(screen==(frame>=1?Screen::Puzzle:Screen::Play));
   assert((irisDuration>0)==(frame<3));
   ui.clear();
   irisOpen({160,90},std::abs(irisElapsed/.2f-1));
   assert(ui.empty()==(reduced||frame==3));
  }
  assert(!irisMidpoint&&arbiter.boardAge>=.34f);
 }
 puts("Shutter geometry, reduced effects, transition lock and midpoint timing passed.");
}
