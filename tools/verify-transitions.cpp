#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static int cuts=0;
static void changeRoom(){++cuts;screen=Screen::Puzzle;}

static void shopExit(){
 sandboxRun=true;
 auto enterShop=[]{
  start(Hammer,717);
  while(!counterFloor(court.floor))advanceFloor();
  court.defeated=true;
  g.mode=counterMode;
  show(Screen::Counter);
 };
 auto finished=[](Route expected){
  const int shopFloor=court.floor;
  assert(irisDuration>0);
  while(irisDuration>0)tickFrame(.1f);
  assert(screen==Screen::Play&&court.floor==shopFloor+1&&route==expected);
 };
 enterShop();
 assert(!byShopExit());
 savedRun=captureRun();
 show(Screen::Title);
 resumeRun();
 assert(screen==Screen::Counter&&counterWalker==counterEntrance);
 platformGameKey(counterNextFloorKey,1,1);
 assert(irisDuration==0);
 platformGameKey(counterNextFloorKey,1,0);
 finished(Route::Regular);

 // Each corner can be approached from the landing without a buy or a
 // stale route-button release taking the customer out of the shop.
 for(int i:{0,counterStockSize-1,counterStockSize,counterDisplayCount-1}){
  enterShop();
  marks=500;
  const bool left=i%counterStockSize==0;
  counterWalker=counterDisplayPosition(i)+vec2(left?0.f:.39f,
      (i<counterStockSize?1.f:-1.f)*(left?.86f:.76f));
  assert(onCounterLanding()&&!byShopExit()&&nearbyCounterDisplay()==i);
  invoke(counterExitAction);
  platformGameKey(12,1,0);
  assert(!irisDuration&&marks==500);
  const int item=counterItemAt(court.floor,court.seed,i%counterStockSize,i/counterStockSize);
  platformGameKey(4,1,0);
  assert(!irisDuration&&ownsCounterItem(item)&&marks==500-counterOffers[item].price);
 }

 for(const auto side:{-1,1}){
  for(const int key:{12,4}){
   enterShop();
   counterWalker=side<0?vec2(-4.18f,2.64f):vec2(4.04f,3.28f);
   assert(byShopExit()&&nearbyCounterDisplay()<0);
   platformGameKey(key,1,0);
   const auto destination=side<0?(key==12?Route::Archive:Route::Subbasement):
                                 (key==12?Route::Foundry:Route::Treasury);
   finished(destination);
  }
 }

 coopActive=networkCoop=true;
 onlineSeat=1;
 enterShop();
 // Only the host chooses a route. The guest can browse even on the outer mat.
 counterWalker={4.04f,3.28f};
 assert(nearbyCounterDisplay()==counterDisplayCount-1&&!byShopExit());
 platformGameKey(counterNextFloorKey,1,0);
 applyRoomAction(1,2,counterNextFloorAction,0);
 assert(irisDuration==0);
 applyRoomAction(0,2,counterNextFloorAction,0);
 // A second route command already in flight cannot overwrite the first.
 applyRoomAction(0,2,6,0);
 finished(Route::Regular);
}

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
 shopExit();
 puts("The resumed shop exits directly, all lift routes work, and online exit follows the host.");
}
