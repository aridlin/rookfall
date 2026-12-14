// c++ -std=c++17 -O2 -I. -Iinclude $(pkg-config --cflags opusfile) tools/verify-hammer.cpp -lEGL -lGLESv2 -lSDL2 -lopusfile -o /tmp/verify-hammer
// Exercise the simulation-to-presentation boundary with a real GLES framebuffer.
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <cassert>

static constexpr int width=320,height=180;
static constexpr float step=1.f/60;

static void sameImpactDuration(){
 coopActive=false;accessibilityMode=false;
 auto& contact=hammerContact[0];
 for(bool lethal:{false,true}){
  contact.pending=false;contact.lethal=lethal;contact.cinematic=true;
  contact.age=hammerStop-.001f;assert(hasHammerImpact());
  contact.age=hammerStop;assert(!hasHammerImpact());
 }
}

static void resetArena(bool paired,bool reduced=false){
 networkCoop=false;onlineSeat=-1;coopActive=paired;sandboxRun=true;
 start(Hammer,717);spawn=20;resetEnemyDoors();
 const auto center=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(center.x);g.z=Dungeon::center(center.z);
 g.inv=2;g.goal=1000;g.heading=Pi;g.dirZ=-1;
 if(paired)resetPartnerPosition();
 dungeon.updateFlow(g.x,g.z);rig.reset();resetHit();
 accumulator=0;flashAge=guestFlashAge=10;bossIntro=0;runIris=false;
 profile.awards=~0u;learnedCues=lessonMask;sound=false;accessibilityMode=reduced;
 show(Screen::Play);
 // Only a deliberately prepared swing can go off in this fixture.
 for(auto& wait:cool)wait=10;
 if(paired)for(auto& wait:guestBuild.cool)wait=10;
}

static void target(int slot,vec2 origin,float x,float z,int hp,int kind=0){
 trailerPlaceUnit(slot,kind,origin+vec2(x,z),hp);
 assert(units[slot].hp==hp);
 units[slot].stun=1.6f;
}
static vec2 arm(int seat,int hp,int weapon=Hammer){
 GuestFighter fighter(seat==1);
 const vec2 origin(g.x,g.z);
 if(hp>0)target(0,origin,1.22f,-.06f,hp);
 attack(weapon,1,0);g.phase=.225f;
 return origin;
}
using Image=std::array<unsigned char,240*90*4>;
static Image playfield(){
 Image pixels;
 glReadPixels(40,45,240,90,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 assert(glGetError()==GL_NO_ERROR);
 return pixels;
}

static int changedPixels(const Image& a,const Image& b){
 int changed=0;
 for(size_t p=0;p<a.size();p+=4){
  if(a[p]!=b[p]||a[p+1]!=b[p+1]||a[p+2]!=b[p+2])++changed;
 }
 return changed;
}

static void displayAt(int hz,bool lethal,bool reduced,bool sweep=false){
 resetArena(false,reduced);
 vec2 origin=arm(0,lethal?1:20);
 if(sweep)target(1,origin,1.35f,.48f,1);
 bool reached=false;
 for(int frame=0;frame<2+hz/3;++frame){
  tickFrame(1.f/hz);
  const bool first=g.swing&&!reached;
  if(first)assert(hasHammerImpact()==(sweep&&!reduced)&&hammerContact[0].pending&&hammerContact[0].lethal==lethal);
  render();
  if(!first)continue;
  reached=true;
  const auto pixels=playfield();
  const auto shown=hammerContact;
  assert(!shown[0].pending);
  // Compare to the same board at the very same simulation instant. This
  // works with the quieter accessible palette as well as a white floor.
  hammerContact={};resetHit();worldUploadNeeded=true;render();
  const int changed=changedPixels(pixels,playfield());
  hammerContact=shown;resetHit();worldUploadNeeded=true;
  if(reduced||!sweep)assert(changed>=4&&changed<240*90/8);
  else{
   int light=0;
   for(size_t p=0;p<pixels.size();p+=4)if(pixels[p]>220)++light;
   assert(changed>240*90/3&&light>40);
  }
 }
 assert(reached&&!hasHammerImpact()&&!contactVisible(hammerContact[0],hammerStampTime));
}

static void directContact(){
 resetArena(false);const vec2 at=arm(0,20);
 // One victim on each wing and one surviving piece. The heavy contact must
 // track a directly struck piece even if the nearest piece survives.
 target(1,at,1.72f,.60f,1);
 target(2,at,1.50f,-.86f,7);
 tickFrame(step);
 assert(g.swing==1&&g.kills==1&&hammerContact[0].pending&&hammerContact[0].lethal);
 const auto focus=hammerContact[0].point;
 assert(glm::distance(vec2(focus.x,focus.z),vec2(units[1].x,units[1].z))<.05f);
 render();

 // A card kills a different piece in the very tick of the hammer contact.
 resetArena(false);const vec2 origin=arm(0,20);
 target(1,origin,-1.62f,0,1);
 shots[0]={units[1].x,units[1].z,0,0,.4f,1,1,0};
 tickFrame(step);
 assert(g.swing==1&&g.kills==1&&units[0].hp>0);
 assert(hammerContact[0].pending&&!hammerContact[0].lethal);
 render();

 // The bomb explodes during solo hammer hit-stop, before the next render.
 resetArena(false);const vec2 front=arm(0,30);
 target(1,front,-3.f,0,1);tickFrame(step);
 const unsigned sequence=hammerContact[0].sequence;
 bomb.target={units[1].x,units[1].z};bomb.age=bombFuse-.006f;
 tickFrame(step);
 assert(g.kills==1&&units[0].hp>0&&hammerContact[0].sequence==sequence);
 assert(hammerContact[0].pending&&!hammerContact[0].lethal);
 render();

 resetArena(false);arm(0,0);tickFrame(step);
 assert(!g.swing&&!hammerContact[0].pending);
 resetArena(false);arm(0,20,Chair);tickFrame(step);
 assert(g.swing==1&&!hammerContact[0].pending);

 resetArena(false);ranks[PileDriver]=1;const vec2 pile=arm(0,1);
 target(1,pile,2.1f,0,12);tickFrame(step);
 assert(g.swing==1&&driven.slot==0&&hammerContact[0].pending&&hammerContact[0].lethal);
 render();
 for(int i=0;i<36;++i){tickFrame(step);render();}
 assert(units[1].hp<12&&g.swing==1);

 // An echo gets its own damage beat. It cannot retroactively make the direct
 // swing lethal or create a second direct Hammer contact.
 resetArena(false);ranks[Aftershock]=1;arm(0,20);
 tickFrame(step);assert(!hammerContact[0].lethal&&echoAt>0);
 render();
 target(1,{echoX,echoZ},.25f,0,1);
 for(int i=0;i<41;++i){tickFrame(step);assert(!hammerContact[0].pending);render();}
 assert(g.swing==1&&g.kills==1&&units[1].hp<=0);
}

static void paired(int seat,bool network){
 resetArena(true);
 if(network){onlineSeat=seat;networkCoop=true;roomLoadouts=3;}
 arm(seat,20);
 tickFrame(step);
 assert((seat?guestRook:g).swing==1);
 assert(hammerContact[seat].pending&&!hammerContact[1-seat].pending);
 assert(impactSeat()==seat);
 // A room client may catch up several fixed ticks before its next render.
 if(network)for(int i=0;i<8;++i)tickFrame(step);
 render();
 assert(!hammerContact[seat].pending);
 onlineSeat=-1;networkCoop=false;
}

static void simultaneousSeats(){
 resetArena(true);
 target(0,{g.x,g.z},-1.1f,0,20);
 attack(Hammer,-1,0);g.phase=.225f;
 {
  GuestFighter partner;
  target(1,{g.x,g.z},1.4f,0,1);
  attack(Hammer,1,0);g.phase=.225f;
 }
 tickFrame(step);
 assert(g.swing==1&&guestRook.swing==1);
 assert(hammerContact[0].pending&&!hammerContact[0].lethal);
 assert(hammerContact[1].pending&&hammerContact[1].lethal);
 // Both fighters share the couch board. A simultaneous capture gets priority.
 assert(!hasHammerImpact()&&impactSeat()==1);render();
 assert(!hammerContact[0].pending&&!hammerContact[1].pending);
}

int main(){
 sameImpactDuration();
 if(!captureContext(width,height))return 2;
 resizeGame(width,height);initGame();
 for(int hz:{120,60,30,20,10}){
  displayAt(hz,false,false);displayAt(hz,true,false);
  displayAt(hz,true,false,true);displayAt(hz,true,true,true);
  displayAt(hz,false,true);displayAt(hz,true,true);
 }
 directContact();
 for(int seat:{0,1}){paired(seat,false);paired(seat,true);}
 simultaneousSeats();
 puts("Hammer contact, captures, unrelated kills, echo, Pile Driver and both seats passed at 10–120 Hz.");
}
