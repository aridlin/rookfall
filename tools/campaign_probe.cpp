// Fixed-input campaign sample. Compile the same source against either revision.
#define ROOK_BENCH
#include "src/app.cpp"
#include <cstdio>

static int selectCard(){
 // Seek a ranged complement, a continuous beam and one fork for the starter.
 for(int preferred:{ArcLance,Cards,PileDriver,ArcBridge,SplitDeck,Aftershock,Plating,Hammer,Spring}){
  for(int slot=0;slot<3;slot++)if(offers[slot]==preferred)return slot;
 }
 for(int slot=0;slot<3;slot++)if(offers[slot]>=0)return slot;
 std::abort();
}
static int crownChoice(){
 for(int preferred:{IronSigil,ClockSpring,Heartwood,KingBrand,Lodestone})
  for(int slot=0;slot<3;slot++)if(relicOffer(court.seed,slot)==preferred)return slot;
 return 0;
}
static vec2 approach(vec2 goal){
 const vec2 here(g.x,g.z);
 if(!dungeon.clear(g.x,g.z,goal.x,goal.y,.35f)){
  auto tile=Dungeon::cell(goal.x,goal.y);
  if(!dungeon.open(tile.x,tile.z))return {};
  static std::array<short,Dungeon::area> distance;
  static std::array<int,Dungeon::area> cells;
  int count=0;
  dungeon.flood(Dungeon::index(tile.x,tile.z),distance,cells,count);
  goal=Dungeon::next(g.x,g.z,distance);
 }
 vec2 offset=goal-here;
 return offset/std::max(.20f,glm::length(offset));
}
static vec2 goalForBot(float t){
 vec2 center=vec2(1.7f*std::cos(.64f*t),1.7f*std::sin(.64f*t));
 int best=0;
 float nearest=100;
 for(const auto& drop:drops){
  int priority=drop.type==Loot::Crown?4:drop.type==Loot::Seal?3:drop.type==Loot::Repair&&g.hp<=3?2:0;
  if(!priority)continue;
  vec2 spot(drop.x,drop.z);
  float distance=glm::length(spot-vec2(g.x,g.z));
  if(priority>best||(priority==best&&distance<nearest)){
   best=priority;nearest=distance;center=spot;
  }
 }
 if(!best&&units[kingSlot].hp>0)center={units[kingSlot].x,units[kingSlot].z};
 return center;
}
int main(){
 constexpr float step=1.f/60;
 puts("seed,tier,protected,floor,level,active_s,drafts,kills,result");
 for(unsigned seed:{19u,74u,707u})for(int tier:{0,4})for(int protect:{0,1}){
  sandboxRun=true;spoolUnlocked=true;dumbassMode=true;sound=false;
  start(Hammer,seed,tier);
  int drafts=0,frames=0;
  vec2 intent{};
  auto report=[&](const char* ending){
   std::printf("%u,%d,%d,%d,%.0f,%.2f,%d,%.0f,%s\n",seed,tier,protect,court.floor,g.level,
               frames*step,drafts,g.kills,ending);
  };
  while(frames<60*60*20){
   if(g.mode==2){pick(selectCard());++drafts;continue;}
   if(g.mode==3){report("defeat");break;}
   if(g.mode==7){report("victory");break;}
   if(g.mode==5){report("crown");promote(crownChoice());continue;}
   if(g.mode==counterMode){buyCounterItem(0);advanceFloor();continue;}
   if(g.mode==6){
    // Use the game's optional timed checker throw at its target position.
    openArbiter();checkerThrow.age=checkerAim/1.12f;arbiterPress(arbiterThrowButton);
    advanceCheckerThrow(checkerThrowDuration+.28f);
    if(!irisMidpoint)std::abort();
    irisMidpoint();irisMidpoint=nullptr;irisElapsed=irisDuration=0;
    continue;
   }
   if(frames%6==0)intent=approach(goalForBot(frames*step));
   if(protect)g.inv=1.f;
   tick(step,intent.x,intent.y);++frames;
  }
  if(frames==60*60*20)report("timeout");
 }
}
