// Build from the repository root with the desktop development headers:
// c++ -std=c++17 -O2 -Iinclude $(pkg-config --cflags opusfile) tools/verify-motion.cpp -lGLESv2 -lSDL2 -lopusfile -pthread -o verify-motion
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static vec2 travelTrace(int hz,vec2 input){
 vec2 position{},velocity{};
 auto advance=[&](vec2 intent,int frames){
  for(int frame=0;frame<frames;++frame)
   walkRook(position.x,position.y,velocity,intent,0,1.f/hz);
 };
 advance(input,hz/2);advance(-input,hz/4);advance({},hz/4);
 assert(velocity==vec2(0));
 return position;
}

int main(){
 start(Hammer,717);
 const int middle=Dungeon::side/2;
 for(int z=middle-3;z<=middle+3;++z)for(int x=middle-3;x<=middle+3;++x)
  dungeon.floor[Dungeon::index(x,z)]=1;
 dungeon.rebuildClearance();
 const vec2 reference=travelTrace(120,{1,0});
 for(int hz:{20,40,60,120,240}){
  assert(glm::distance(travelTrace(hz,{1,0}),reference)<.0001f);
  assert(std::abs(glm::length(travelTrace(hz,{1,1}))-glm::length(reference))<.0001f);
 }
 // Measure steady-state precision separately: half-deflection reaches half speed.
 float x=0,z=0;
 vec2 v{};
 walkRook(x,z,v,{.5f,0},0,.1f);assert(std::abs(v.x-1.55f)<.0001f);
 walkRook(x,z,v,{1,0},0,.1f);
 const float before=x;
 walkRook(x,z,v,{},0,.1f);
 assert(v==vec2(0)&&x>before&&x-before<.051f);
 printf("60 Hz and 20–240 Hz traces agree. Straight stop distance %.4f.\n",x-before);

 // Replay the same quantized commands through the live footwork and predictor.
 for(int row=middle-3;row<=middle+3;++row)dungeon.floor[Dungeon::index(middle+1,row)]=0;
 dungeon.rebuildClearance();
 coopActive=networkCoop=true;onlineSeat=0;
 resetPartner();
 auto predicted=snapshotLocalRook();
 for(int frame=0;frame<135;++frame){
  vec2 intent=unpackMotion(packMotion(frame<40?vec2(1,.36f):frame<65?vec2(-1,0):frame<100?vec2(0,-.52f):vec2(0),false));
  const bool dash=frame==75;
  if(dash)assert(launchCastle(intent));
  moveFighter(roomStep,intent.x,intent.y);
  predictRook(predicted,intent,dash,roomStep);
  assert(glm::distance(predicted.position,{g.x,g.z})<.0001f);
  assert(glm::distance(predicted.walkVelocity,walkVelocity)<.0001f);
  assert(dungeon.fits(g.x,g.z,.35f));
 }
 {
  GuestFighter guest;
  assert(walkVelocity==vec2(0));
  moveFighter(roomStep,-1,0);
  assert(walkVelocity.x<0);
 }
 assert(walkVelocity==vec2(0));
 puts("Authority and replay agree on wall slides, reversal, Castle and guest isolation.");

 networkCoop=false;onlineSeat=-1;screen=Screen::Play;
 updatePad(0,0,{.1f,0},localPadInput);assert(padTravel[0]==vec2(0));
 updatePad(0,0,{.59f,0},localPadInput);assert(std::abs(padTravel[0].x-.5f)<.0001f);
 updatePad(0,0,{1,1},localPadInput);assert(std::abs(glm::length(padTravel[0])-1.f)<.0001f);
 puts("Controller dead zone, analog scaling and diagonal speed verified.");
}
