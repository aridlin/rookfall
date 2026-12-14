// Build like verify-motion.cpp. Exercise both live and predicted Knight steps.
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void arena(){
 coopActive=networkCoop=false;
 onlineSeat=-1;sandboxRun=true;sound=false;
 start(Hammer,717);spawn=30;
 for(auto& u:units)u={};
 roles[0]=PieceRole::Knight;g.inv=0;g.freeze=0;
 const auto c=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(c.x);g.z=Dungeon::center(c.z);
 dungeon.updateFlow(g.x,g.z);court.arrival=0;court.summoned=false;
 runIris=false;irisDuration=0;
 show(Screen::Play);
}

static void hops(){
 arena();
 auto forecast=snapshotLocalRook();
 constexpr float tick=1.f/60;
 for(int i=0;i<90;++i){
  const vec2 steer=i<30?vec2(1,0):i<60?vec2(0,1):vec2(-1,0);
  bool press=i==0||i==19||i==54;
  if(press){
   bool started=launchCastle(steer);
   assert(i?(!started&&knightHop.queued):started);
  }
  if(i==30)g.inv=0;
  moveFighter(tick,steer.x,steer.y);
  predictRook(forecast,steer,press,tick);
  assert(glm::distance(forecast.position,vec2(g.x,g.z))<.0005f);
  assert(forecast.hop.streak==knightHop.streak);
  if(i==30)assert(knightHop.air>0&&!knightHop.charged&&castleCooldown>0&&castleTime==0&&g.inv==0);
 }
 assert(knightHop.streak==3&&knightHop.settle>0&&!nearSurf());
 assert(glm::length(walkVelocity)>4.4f);
 for(int i=0;i<17;i++)moveFighter(tick,0,0);
 assert(launchCastle({0,-1})&&knightHop.streak==3);
 for(int i=0;i<30;i++)moveFighter(tick,0,-1);
 assert(knightHop.streak==4);
 for(int i=0;i<32;i++)moveFighter(tick,0,0);
 assert(!knightHop.streak&&knightHop.settle==0&&knightHop.spin==0);
 auto saved=captureRun();
 assert(unpack(saved,true)&&activeRole()==PieceRole::Knight);
 arena();
 for(int i=0;i<4;i++){
  assert(launchCastle({0,0}));
  for(int j=0;j<30;j++)moveFighter(tick,0,0);
 }
 assert(!knightHop.streak);
 coopActive=true;roles[1]=PieceRole::Knight;
 {GuestFighter partner;knightHop.streak=9;hammerWave.age=0;}
 assert(guestBuild.hop.streak==9&&guestBuild.wave.age==0);
 assert(!knightHop.streak&&hammerWave.age==HammerWave::duration);
 coopActive=false;
}

static void shopCourse(){
 arena();
 assert(launchCastle({1,0}));
 for(int i=0;i<10;i++)moveFighter(1.f/60,1,0);
 const float speed=walkVelocity.x;
 moveFighter(1.f/60,0,0);
 assert(walkVelocity.x>speed*.95f);
 for(int i=0;i<8;i++)moveFighter(1.f/60,0,1);
 assert(walkVelocity.y>speed*.87f&&walkVelocity.x>0);
 const float clock=g.clock;
 show(Screen::Counter);
 counterWalker=counterEntrance;
 invoke(surfAction);assert(screen==Screen::Counter&&!nearSurf());
 const vec2 here(-2.40f,-.07f);
 counterWalker=here;
 roles[0]=PieceRole::Rook;
 invoke(surfAction);assert(screen==Screen::Counter&&!nearSurf());
 roles[0]=PieceRole::Knight;
 coopActive=true;assert(!nearSurf());coopActive=false;
 for(int k:{12,4}){
  assert(nearSurf());
  inputKey(k,true,false);inputKey(k,false,false);
  assert(screen==Screen::Surf);
  inputKey(1,true,false);
  for(int i=0;i<30;i++)tickFrame(1.f/60);
  assert(surfRun.pos.z>3&&surfRun.spin>.4f&&g.clock==clock);
  inputKey(5,true,false);
  assert(screen==Screen::Counter&&counterWalker==here&&g.clock==clock);
 }
}

static void impact(){
 for(int test=0;test<3;test++){
  arena();
  if(test!=0)launchCastle({1,0});
  attack(Hammer,1,0);
  if(test==1){
   assert(!strikeMelee(20)&&hammerWave.age==HammerWave::duration);
   continue;
  }
  trailerPlaceUnit(0,0,{g.x+1.1f,g.z},12);
  trailerPlaceUnit(1,0,{g.x+3.45f,g.z},12);
  assert(strikeMelee(1.1f));
  if(!test){assert(hammerWave.age==HammerWave::duration);continue;}
  assert(hammerWave.age==0&&hammerWave.touched==1);
  const float first=units[0].hp;
  assert(first<12);
  advanceHammerWave(.04f);assert(units[1].hp==12);
  advanceHammerWave(.25f);assert(units[1].hp==11&&units[1].vx>0);
  advanceHammerWave(.22f);assert(units[1].hp==11&&units[0].hp==first);
 }
}

static void course(){
 for(int hz:{30,60,120,240}){
  spillway::Run s;s.reset();
  for(int n=0;n<12*hz&&!s.won;n++){
   int i=s.checkpoint;
   if(i<spillway::finish&&s.pos.z>=spillway::banks[i+1].start+3)i++;
   float slope=spillway::banks[i].slope;
   s.advance(1.f/hz,{slope==0?0.f:slope>0?1.f:-1.f,0});
  }
  assert(s.won&&s.falls==0&&s.clock>8&&s.clock<11);
 }
 spillway::Run s;s.reset();
 for(int n=0;n<240&&!s.falls;n++)s.advance(1.f/60,{0,-1});
 assert(s.falls==1&&!s.started&&s.bank==0);
 s.checkpoint=3;s.respawn();
 for(int n=0;n<240&&s.falls==1;n++)s.advance(1.f/60,{1,0});
 assert(s.falls==2&&s.bank==3&&s.pos.z==spillway::banks[3].start+1);
 show(Screen::Title);std::strcpy(debugInput,"surf");runDebugCommand();
 assert(screen==Screen::Surf);
 invoke(0);assert(screen==Screen::Title);
}
int main(){
 hops();shopCourse();impact();course();
 puts("Knight buffers, charge, prediction, co-op, hammer, miniature, surf and checkpoint retries passed.");
}
