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

static void verifyChecks(){
 constexpr float dt=1.f/60;
 for(int kind:{0,1,2,3,int(SweeperKind),int(MortarKind),int(BellKind)}){
  for(int phase=0;phase<3;phase++){
   start(Hammer,717);
   auto& unit=units[0];unit.x=1;unit.z=.66f;unit.kind=kind;unit.hp=unit.maxHp=8;
   if(phase==1)unit.wind=.04f;
   if(phase==2)unit.burst=.2f;
   assert(launchCastle({1,0}));
   for(int i=0;i<18;i++){
    moveFighter(dt,1,0);g.inv-=dt;
    assert(g.inv>0);
   }
   assert(castleChecks==1&&!castleCanCheck&&castleImpact.interrupted==(phase!=0));
   assert(unit.hp==7&&unit.wind==0&&unit.burst==0&&unit.stun>.8f);
   assert(castleCooldown<=castlePeriod()*.5f);
  }
 }
 start(Hammer,717);
 auto& rear=units[0];rear.x=-.3f;rear.hp=3;rear.wind=.4f;
 units[1]=rear;units[1].x=.6f;units[1].z=.77f;
 units[2]=rear;units[2].x=.4f;units[2].kind=4;
 assert(launchCastle({1,0}));
 for(int i=0;i<11;i++)moveFighter(dt,1,0);
 assert(castleChecks==0&&!castleCanCheck);
 // Blood Castle charges only a miss. Ordinary contact counts even on a kill.
 for(bool hit:{false,true}){
  start(Hammer,717);whiteDeal=WhiteDeal::BloodCastle;
  if(hit){units[0].x=.55f;units[0].hp=1;}
  assert(launchCastle({1,0}));
  for(int i=0;i<11;i++)moveFighter(dt,0,0);
  assert(!whiteCastlePending&&g.hp==(hit?6:5));
 }
 start(Hammer,717);ranks[Bomb]=1;sandboxRun=true;sound=false;screen=Screen::Play;
 platformGameKey(25,true,false);
 assert(castleTime>0&&bombDashTap.remaining==0&&bomb.age<0);
 start(Hammer,717);ranks[Bomb]=1;g.freeze=.085f;
 platformGameKey(4,true,false);
 assert(castleTime>0&&g.freeze==0&&bomb.age<0);
 platformGameKey(4,true,true);
 assert(bomb.age<0);
 platformGameKey(4,false,false);
 bombDashTap.advance(.2f);platformGameKey(4,true,false);
 assert(bomb.age>=0&&bombDashTap.remaining==0);
 start(Hammer,717);ranks[Bomb]=1;
 platformGameKey(4,false,false);platformGameKey(4,true,false);
 bombDashTap.advance(.31f);assert(bombDashTap.remaining==0&&bomb.age<0);
 start(Hammer,717);ranks[Bomb]=1;
 clearInput();dragging=true;
 pointer(4,.3f,.4f,true);assert(castleTime==0&&bomb.age<0);
 stick={1,0};pointer(4,.3f,.4f,true);
 assert(castleTime>0&&castleDirection.x>.99f&&bomb.age<0);
 pointer(4,.3f,.4f,true);assert(bomb.age>=0&&touchBombWindow==0);
 clearInput();touch=false;
 sandboxRun=false;screen=Screen::Title;
 puts("Check contacts, interruption, recovery, misses, Blood Castle and instant dash passed.");
}

static void verifyBounce(){
 constexpr float dt=1.f/60;
 auto setup=[](){
  start(Hammer,717);
  for(int i=0;i<4;i++){
   auto& u=units[i];u={};u.hp=u.maxHp=8;u.x=.85f+i*.88f;
  }
  assert(launchCastle({1,0}));
 };
 setup();
 for(int i=0;i<32;++i)moveFighter(dt,1,0);
 assert(castleChecks==3&&castleImpact.count==3&&!castleCanCheck&&castleTime==0);
 assert(castleCooldown<=castlePeriod()*.20f);
 for(int i=0;i<4;++i)assert(units[i].hp==(i<3?7:8));
 setup();
 for(int i=0;i<20;++i)moveFighter(dt,0,0);
 assert(castleChecks==1&&walkVelocity==vec2(0));
 setup();
 units[1].x=.2f;units[1].z=1.3f;
 moveFighter(dt,0,1);
 assert(castleDirection==vec2(0,1)&&castleChain.hop>0);
 for(int i=0;i<7;++i)moveFighter(dt,0,1);
 assert(castleChecks==2&&units[1].hp==7);
 auto checkpoint=captureRun();
 assert(unpack(checkpoint,true)&&!castleCanCheck&&!castleChain.count&&castleTime==0);
 start(Hammer,717);
 auto prediction=snapshotLocalRook();
 assert(launchCastle({1,0}));
 for(int i=0;i<11;++i){
  moveFighter(dt,1,0);predictRook(prediction,{1,0},i==0,dt);
  assert(glm::distance(prediction.position,{g.x,g.z})<.0001f);
 }
 assert(walkVelocity.x>6&&walkVelocity==prediction.walkVelocity);
 for(int i=0;i<6;++i)moveFighter(dt,0,0);
 assert(glm::length(walkVelocity)<.001f);
 setup();
 const int mid=Dungeon::side/2;
 dungeon.floor[Dungeon::index(mid+1,mid)]=0;
 dungeon.rebuildClearance();
 units[0].x=.24f;units[1].x=2.15f;
 for(int i=0;i<30;++i)moveFighter(dt,1,0);
 assert(castleChecks==1&&units[1].hp==8&&g.x<Dungeon::tile*.5f&&walkVelocity.x==0);
 setup();coopActive=true;resetPartner();
 {GuestFighter guest;
  assert(launchCastle({1,0}));
  moveFighter(dt,1,0);assert(castleChain.count==1);
 }
 assert(!castleChain.count&&guestBuild.castleChain.count==1);
 coopActive=false;
 puts("Three distinct checks, release, redirected hop, save recovery, momentum, prediction and guest isolation passed.");
}
static void verifyChestActions(){
 sandboxRun=true;sound=false;screen=Screen::Play;
 for(int first:{0,1})for(int local:{0,1}){
  coopActive=networkCoop=true;onlineSeat=local;
  start(Cards,119);marks=50;
  guestRook.x=g.x=treasure.at.x;guestRook.z=g.z=treasure.at.y+1.16f;
  const int reward=treasureReward();
  applyRoomAction(first,2,4,0); // Free cache input must never authorize a purchase.
  assert(!discoveryOpened(chestBit)&&marks==50);
  applyRoomAction(first,2,chestAction,0);
  applyRoomAction(1-first,2,chestAction,0);
  assert(treasure.seat==first&&treasure.reward==reward&&marks==50-chestPrice());
  assert(rankOf(reward)==int(first==0));
  {GuestFighter guest;assert(rankOf(reward)==int(first==1));}
  treasure.age=3;
  applyRoomAction(first,2,curseAction,0);
  applyRoomAction(1-first,2,curseAction,0);
  assert(bossCursed()&&bool(discoveries.opened&guestContract)==bool(first));
  summonKing();
  auto& boss=units[kingSlot];boss.wait=0;boss.x=g.x;boss.z=g.z-1.6f;
  {GuestFighter killer(first==0);damage(boss,100,1,0,0,0,false,false,Cards);}
  assert(treasure.prize&&treasure.seat==first&&court.defeated);
  treasure.age=3;drops.back().age=3;
  applyRoomAction(first,2,overtimeAction,0);
  assert(overtime());court.timer=22;
  applyRoomAction(1-first,2,overtimeAction,0);
  assert(court.timer==22&&overtimeTier()==2);
 }
 onlineSeat=-1;coopActive=networkCoop=sandboxRun=false;screen=Screen::Title;
 puts("Chest requests from both seats replayed in both orders with exactly one charge.");
}
static void verifyTraversal(){
 constexpr float dt=1.f/60;
 for(int walls:{1,2})for(int sign:{1,-1})for(bool enabled:{false,true}){
  start(Cards,117);
  int mid=Dungeon::side/2;
  for(int x=-5;x<=5;++x)for(int z=-3;z<=3;++z)
   dungeon.floor[Dungeon::index(mid+x,mid+z)]=int(x*sign<=0||x*sign>walls);
  dungeon.rebuildClearance();
  auto& behind=units[0];behind.hp=behind.maxHp=8;behind.x=-.26f*sign;
  auto& ahead=units[1];ahead.hp=ahead.maxHp=8;ahead.x=2.7f*sign;ahead.z=1.1f;
  ranks[IllegalMove]=enabled;
  vec2 input(sign,0);
  auto predicted=snapshotLocalRook();
  assert(launchCastle(input));
  for(int i=0;i<11;++i){
   moveFighter(dt,sign,0);
   predictRook(predicted,input,i==0,dt);
   assert(glm::distance(predicted.position,{g.x,g.z})<.0001f);
   assert(dungeon.fits(g.x,g.z,rookFootprint));
  }
  bool through=enabled&&walls==1;
  assert(castleChain.crossed==through&&behind.hp==8&&ahead.hp==(through?4:8));
 }
 start(Cards,119);
 ranks[EnPassant]=1;
 for(int i=0;i<6;i++){
  auto& u=units[i];u.hp=u.maxHp=8;u.x=.5f;u.z=i%2?1.f:-1.f;
 }
 assert(launchCastle({1,0}));
 for(int i=0;i<5;++i)moveFighter(dt,0,0);
 assert(passes.cuts[0].slot==0&&passes.cuts[3].slot==3&&castleChecks==0);
 stepCuts(.18f);assert(units[0].hp==8);
 auto saved=captureRun();start(Hammer,117);assert(unpack(saved,true));
 units[1].hp=0;units[2].x+=3;
 stepCuts(.05f);stepCuts(.25f);
 assert(units[0].hp==5&&units[1].hp==0&&units[2].hp==8&&units[3].hp==5&&units[4].hp==8);
 coopActive=true;resetPartner();
 {GuestFighter guest;assert(passes.cuts[0].slot<0);}
 coopActive=false;
 puts("Thin and double walls, prediction, landing damage, slash cap, delayed save, stale targets and guest isolation passed.");
}
static void verifyMiracles(){
 start(Cards,119);ranks[PromotionFraud]=1;
 auto& pawn=units[0];
 for(int n=1;n<=20;++n){
  pawn={};pawn.hp=pawn.maxHp=1;pawn.x=-.9f;
  damage(pawn,2,0,0,0,0);
  assert(miracles.pawns==n%20&&bool(miracles.life)==(n==20));
  if(n==19){resetCastle();assert(miracles.pawns==19);}
 }
 auto& victim=units[1];victim.hp=victim.maxHp=20;victim.x=.8f;
 stepMiracles(.33f);assert(victim.hp==18);
 ranks[DivineIntervention]=1;
 pawn.kind=1;
 int rolls=0;
 for(int n=0;n<10000;++n){
  captureMiracle(pawn,false);assert(!miracles.fall);
  captureMiracle(pawn,true);rolls+=miracles.fall>0;miracles.fall=0;
 }
 assert(rolls>320&&rolls<480);
 miracles.drop={.8f,0};miracles.fall=.72f;
 stepMiracles(.6f);assert(victim.hp==18);
 auto saved=captureRun();start(Hammer,117);assert(!miracles.life&&!miracles.fall);
 assert(unpack(saved,true)&&miracles.life>13&&miracles.fall>0);
 stepMiracles(.13f);assert(units[1].hp==6&&!miracles.fall);
 stepMiracles(.01f);assert(units[1].hp==6);
 coopActive=true;resetPartner();
 {GuestFighter guest;assert(!miracles.life&&!miracles.fall);miracles.pawns=9;}
 assert(miracles.life&&miracles.pawns==0);
 coopActive=false;
 printf("Promotion, guest isolation, checkpoint slam and %d/10000 divine rolls passed.\n",rolls);
}
int main(){
 verifyMiracles();
 verifyTraversal();
 verifyChestActions();
 verifyBounce();
 verifyChecks();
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
 // Direction changes must cross zero during the second tick at 60 Hz.
 for(int boots:{0,1,3}){
  vec2 p{},speed{};
  auto step=[&](float d){walkRook(p.x,p.y,speed,{d,0},boots,1.f/60);};
  step(1);assert(speed.x>1.f);step(1);step(1);
  assert(std::abs(speed.x-3.1f*(1+.12f*boots))<.0001f);
  step(-1);assert(speed.x>0);step(-1);assert(speed.x<0);
 }
 // Measure steady-state precision separately: half-deflection reaches half speed.
 float x=0,z=0;
 vec2 v{};
 walkRook(x,z,v,{.5f,0},0,.1f);assert(std::abs(v.x-1.55f)<.0001f);
 walkRook(x,z,v,{1,0},0,.1f);
 const float before=x;
 walkRook(x,z,v,{},0,.1f);
 assert(v==vec2(0)&&x>before&&x-before<.040f);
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
