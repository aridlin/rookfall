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
static void flourish(){
 for(int hz:{30,60,120,240}){
  arena();
  trailerPlaceUnit(0,0,{g.x+1,g.z},40);
  trailerPlaceUnit(1,1,{g.x-1.3f,g.z},40);
  trailerPlaceUnit(2,2,{g.x+2,g.z},40);
  knightHop.streak=3;
  for(int frame=0;frame<int(2*trickCycle*hz);++frame){
   const float dt=1.f/hz;
   knightHop.grace=KnightHop::late;
   moveFighter(dt,0,0);
  }
  assert(units[0].hp==14&&units[1].hp==30&&units[2].hp==40);
 }
 arena();
 trailerPlaceUnit(0,0,{g.x+1,g.z},20);
 knightHop.spin=.18f;knightHop.streak=2;strikeFlourish();assert(units[0].hp==20);
 knightHop.streak=3;strikeFlourish();assert(units[0].hp==19&&units[0].stun==0);
 trailerPlaceUnit(1,1,{g.x-.8f,g.z},20);
 strikeFlourish();assert(units[0].hp==19&&units[1].hp==19);
 knightHop.spin=pokePeak;strikeFlourish();
 assert(units[0].hp==19&&units[1].hp==11&&units[1].vx<0);
 // A second target moving in while the poke is still out cannot take it too.
 units[1].hp=0;strikeFlourish();assert(units[0].hp==19);
 arena();
 auto cell=Dungeon::cell(g.x,g.z);
 g.x+=.40f;
 dungeon.floor[Dungeon::index(cell.x+1,cell.z)]=0;dungeon.rebuildClearance();
 trailerPlaceUnit(0,0,{g.x+2,g.z},20);assert(units[0].hp==20);
 trailerPlaceUnit(kingSlot,4,{g.x-.8f,g.z},20);
 knightHop.streak=3;knightHop.spin=pokePeak;strikeFlourish();
 assert(units[0].hp==20&&units[kingSlot].hp==20);
 units[kingSlot].wait=0;strikeFlourish();assert(units[kingSlot].hp==12);
 coopActive=true;start(Hammer,717);
 roles[0]=roles[1]=PieceRole::Knight;
 for(auto& u:units)u={};
 trailerPlaceUnit(0,0,{g.x+1,g.z},20);
 guestRook.x=g.x;guestRook.z=g.z;
 for(int seat:{0,1}){
  GuestFighter partner(seat==1);
  knightHop.streak=3;knightHop.spin=.14f;
  strikeFlourish();strikeFlourish();
  assert(knightHop.trickHits==1);
 }
 assert(units[0].hp==16); // two contacts and the co-op follow-up
 coopActive=false;
}

static void draftGuard(){
 for(int control:{0,1,2,3,4}){
  arena();
  g.xp=g.goal;g.mode=2;draft();show(Screen::Upgrade);
  assert(offers[0]>=0);
  buttons={{0,0,uw,uh,0}};
  const auto press=[&](bool down){
   if(control<2)platformGameKey(control?6:4,down,0);
   else if(control==4)updatePad(0,down?1u<<4:0,{},localPadInput);
   else platformPointer(down?0:2,.5f,.5f,control==3);
  };
  press(true);press(false);assert(screen==Screen::Upgrade);
  screenAge=knightDraftDelay-.01f;press(true);
  screenAge=knightDraftDelay+.01f;press(false);
  assert(screen==Screen::Upgrade);
  press(true);press(false);assert(screen==Screen::Play&&g.level==2);
 }
 arena();roles[0]=PieceRole::Rook;
 g.xp=g.goal;g.mode=2;draft();show(Screen::Upgrade);
 platformGameKey(4,true,0);platformGameKey(4,false,0);
 assert(screen==Screen::Play&&g.level==2);
 arena();show(Screen::Promotion);assert(knightDraftLocked());
 coopActive=true;roles[1]=PieceRole::Rook;coopDraftSeat=1;assert(!knightDraftLocked());
 roles[1]=PieceRole::Knight;roles[0]=PieceRole::Rook;
 assert(knightDraftLocked());
 // Pending room hands have a separate presentation clock, even after long play.
 networkCoop=true;start(Hammer,717);show(Screen::Play);screenAge=14;
 for(int seat:{0,1}){
  onlineSeat=seat;roles[seat]=PieceRole::Knight;roles[1-seat]=PieceRole::Rook;
  onlineDrafts[seat].pending=true;roomDraftAge=0;assert(roomDraftVisible());
  platformGameKey(4,true,0);assert(keyPress<0);
  roomDraftAge=.6f;platformGameKey(4,false,0);assert(keyPress<0);
  platformGameKey(4,true,0);assert(keyPress==0);
  clearInput();
  // Applying an already accepted choice cannot depend on the receiving
  // client's local UI clock.
  {GuestFighter fighter(seat==1);g.xp=g.goal;draft();}
  roomDraftAge=0;
  applyRoomAction(seat,9,0,onlineDrafts[seat].revision);
  assert(!onlineDrafts[seat].pending&&(seat?guestRook:g).level==2);
 }
 onlineSeat=-1;onlineDrafts={};coopActive=networkCoop=false;
}

static void surfReward(){
 arena();
 for(int i=1;i<4;i++)advanceFloor();
 court.defeated=true;g.mode=counterMode;show(Screen::Counter);
 counterWalker={-2.40f,-.07f};invoke(surfAction);
 assert(screen==Screen::Surf&&surfRun.showHints());
 surfRun.checkpoint=2;surfRun.respawn();assert(!surfRun.showHints());
 const int before=marks;
 auto finish=[]{
  surfRun.checkpoint=spillway::finish;surfRun.respawn();
  for(int i=0;i<42;i++){keys[2]=true;tickFrame(1.f/60);}
  assert(surfRun.won);
 };
 finish();assert(marks==before+50&&surfRun.reward==50);
 invoke(1);assert(!surfRun.showHints());finish();assert(marks==before+50&&surfRun.reward==0);
 invoke(0);assert(screen==Screen::Counter);
 auto saved=captureRun();discoveries.opened=0;marks=0;
 assert(unpack(saved,true)&&marks==before+50);
 invoke(surfAction);finish();assert(marks==before+50&&surfRun.reward==0);
 invoke(0);advanceFloor();assert(!(discoveries.opened&spillwayPaid));
 show(Screen::Play);enterSurf();finish();assert(marks==before+50&&surfRun.reward==0);
}

static void deals(){
 constexpr int count=std::size(whiteOptions);
 bool seen[count][count]={};
 for(int seed=1;seed<512;++seed){
  auto pair=blackDeals(seed);
  assert(pair[0]!=pair[1]&&pair==blackDeals(seed));
  seen[pair[0]][pair[1]]=true;
 }
 for(int i=0;i<count;++i)for(int j=0;j<count;++j)assert(seen[i][j]==(i!=j));
 for(int slot:{0,1}){
  arena();whitePlaced=true;whiteCenter={g.x,g.z};
  auto pair=blackDeals(court.seed);auto before=rng;
  invoke(whiteAction);assert(screen==Screen::WhiteOffer);
  platformGameKey(8,true,0);assert(whiteDeal==WhiteDeal::None&&!blackDialogue::exchange.toldJoke);
  invoke(whiteLeave);invoke(whiteAction);
  assert(blackDeals(court.seed)==pair&&rng==before);
  platformGameKey(6+slot,true,0);
  assert(whiteDeal==whiteOptions[pair[slot]].deal);
 }
}

int main(){
 hops();shopCourse();impact();course();flourish();draftGuard();surfReward();deals();
 puts("Knight buffers, charge, prediction, co-op, hammer, flourish hits, draft input, surf rewards and Black deals passed.");
}
