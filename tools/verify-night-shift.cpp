#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include <cstdio>

static void stand(vec2 p){
 g.x=p.x;g.z=p.y;dungeon.updateFlow(g.x,g.z);rig.reset();
}
static void campaign(unsigned seed){
 start(Hammer,seed);night.campaign=1;
 show(Screen::Play);accumulator=0;runIris=false;
}
static void reload(){
 Bytes save=captureRun();assert(unpack(save,false));
 start(Chair,333);
 assert(unpack(save,true));
}
static int landmark(LandmarkKind kind){
 for(int i=0;i<4;i++)if(landmarks[i].kind==kind)return i;
 return -1;
}
static void talk(){
 campaign(77991);
 while(!whitePresent()&&court.floor<7)advanceFloor();
 assert(whitePresent());stand(whiteCenter);
 invoke(whiteAction);assert(screen==Screen::WhiteOffer&&blackDialogue::exchange.locked);
 barePiecesMode=true;assert(!blackMateAvailable());barePiecesMode=false;
 invoke(0);invoke(1);assert(whiteDeal==WhiteDeal::None&&night.refused);
 assert(night.talks.heard==RefusalTopic);
 for(int i=0;i<10;i++){invoke(blackSpeech);invoke(blackIdentity);invoke(blackTalk);}
 assert(!(profile.black.clues&Named)&&!blackCanAsk(blackIdentity));
 invoke(whiteLeave);reload();
 assert(night.refused&&whitePresent()&&profile.black.visits==1);
 assert(night.talks.wait>11&&night.talks.heard==RefusalTopic);
 stand(whiteCenter);invoke(whiteAction);
 assert(!blackDialogue::exchange.branch&&!blackCanAsk(blackIdentity));
 invoke(whiteLeave);
 summonKing();court.defeated=true;units[kingSlot].hp=0;court.arrival=0;
 tickFrame(1.f/60);
 assert(screen==Screen::WhiteOffer&&!blackDialogue::exchange.locked);
 assert(!night.refused&&profile.black.clues&Proved);
 for(int i=0;i<200;i++)tickFrame(.05f);
 assert(!blackCanAsk(blackTalk));
 for(int i=0;i<50;i++)tickFrame(.05f);
 assert(blackCanAsk(blackTalk));
 invoke(blackTalk);
 for(int i=0;i<4;i++)invoke(blackSpeech);
 assert(profile.black.clues&Witness);
 assert(night.talks.full());
 invoke(whiteLeave);reload();stand(whiteCenter);invoke(whiteAction);
 for(int i=0;i<300;i++)tickFrame(.05f);
 invoke(blackIdentity);invoke(blackTalk);
 assert(!blackDialogue::exchange.branch&&!blackCanAsk(blackTalk));
 const auto offer=whiteOptions[blackDeals(court.seed)[0]].deal;
 invoke(0);invoke(1);
 assert(whiteDeal==offer&&profile.black.lastDeal==unsigned(offer)&&profile.black.clues&Signed);
 assert(!whitePresent());reload();assert(whiteDeal==offer&&!whitePresent());
 Profile copy;Bytes saved;
 decodeProfile(encodeProfile(profile,captureRun()),copy,saved);
 assert(copy.black.lastDeal==unsigned(offer)&&copy.black.clues==profile.black.clues);
 profile=Profile{};assert(!profile.black.lastDeal&&!profile.black.clues);
 profile=copy;profile.black.result=1;
 campaign(77991);
 while(!whitePresent()&&court.floor<7)advanceFloor();
 stand(whiteCenter);invoke(whiteAction);
 assert(blackDialogue::exchange.welcome.top&&profile.black.visits==2);
 assert(night.talks.heard==HistoryTopic);
 for(int i=0;i<250;i++)tickFrame(.05f);
 invoke(blackIdentity);
 for(int i=0;i<4;i++)invoke(blackSpeech);
 assert(profile.black.clues&Named);
 assert(night.talks.full());
 advanceFloor();assert(night.talks.full());
 invoke(whiteLeave);
}
static void endlessVisits(){
 for(int difficulty:{0,4,8})for(int seed=1;seed<=12;seed++){
  start(Hammer,seed,difficulty);night.campaign=1;
  while(court.floor<runFinalFloor)advanceFloor();
  runWon=true;
  for(int cycle=0;cycle<2;cycle++){
   int visits=0;
   for(int f=0;f<4;f++){
    advanceFloor();
    if(!whitePresent())continue;
    ++visits;
    auto spot=whiteCenter;
    placeWhite();assert(whitePresent()&&whiteCenter==spot);
   }
   assert(visits==1);
  }
 }
 profile={};profile.black.clues=Proved;
 campaign(2347);
 while(court.floor<runFinalFloor)advanceFloor();
 runWon=true;whiteDeal=WhiteDeal::BorrowedTime;night.paid=1;
 for(int i=0;i<4&&!whitePresent();i++)advanceFloor();
 assert(whitePresent());stand(whiteCenter);
 night.talks.heard=IdentityTopic|WhiteTopic;
 auto spot=whiteCenter;
 reload();assert(whitePresent()&&spot==whiteCenter&&night.talks.full());
 invoke(whiteAction);assert(screen==Screen::WhiteOffer&&!blackCanAsk(blackTalk));
 const float health=g.hp,score=g.score,clock=g.clock;
 const int beat=court.beat,hits=court.hits;
 const auto cut=[](){for(int i=0;i<16;++i)tickFrame(.05f);};
 const auto mateButton=[](){
  clearUi();buttons.clear();whiteDialog(mat4(1));
  for(auto b:buttons)if(b.id==blackMate)return b;
  return Button{};
 };
 assert(!barePiecesMode&&!barePiecesActive()&&!blackMateAvailable());
 focused=whiteLeave;inputKey(3,true,false);inputKey(3,false,false);assert(focused==0);
 assert(!mateButton().w);
 invoke(blackMate);cut();assert(screen==Screen::WhiteOffer&&!arbiter.friendly);
 barePiecesMode=true;assert(barePiecesActive()&&blackMateAvailable());
 const auto button=mateButton();assert(button.w>0);
 const float x=(button.x+button.w/2)/uw,y=(button.y+button.h/2)/uh;
 pointer(0,x,y,true);pointer(2,x,y,true);cut();
 assert(screen==Screen::Puzzle&&arbiter.friendly&&arbiter.remaining==1);
 arbiterKey(5);cut();assert(screen==Screen::WhiteOffer&&!night.mateSolved&&!night.bare);
 invoke(blackMate);cut();
 arbiterPress(arbiterHintButton);
 const auto solution=arbiter.hint;assert(solution.from>=0);
 arbiterPress(solution.from);arbiterPress(solution.to);
 assert(arbiter.turn==ArbiterTurn::Mate);
 cut();cut();assert(screen==Screen::WhiteOffer&&night.bare&&night.mateSolved);
 assert(g.hp==health&&g.score==score&&clock==g.clock&&court.beat==beat&&court.hits==hits&&!court.defeated);
 assert(!unlockedAward(PuzzleMate)&&night.talks.full()&&whitePresent());
 invoke(blackMate);assert(!barePiecesActive());invoke(blackMate);assert(barePiecesActive());
 barePiecesMode=false;assert(!mateButton().w&&!barePiecesActive());
 pointer(0,x,y,true);pointer(2,x,y,true);invoke(blackMate);
 assert(screen==Screen::WhiteOffer&&night.bare);
 const auto deals=blackDeals(court.seed);
 assert(deals[0]!=deals[1]);
 for(int i:deals)assert(whiteOptions[i].deal!=whiteDeal);
 invoke(0);assert(!whitePresent()&&night.tradedHere);
 reload();assert(!whitePresent()&&night.bare&&night.paid==1&&night.talks.full());
 assert(!barePiecesActive());
 assert(whiteDeal==whiteOptions[deals[0]].deal);
 advanceFloor();assert(!night.tradedHere);
 campaign(110);assert(!night.bare&&!night.mateSolved&&!night.talks.full());
}
static void rewind(){
 campaign(2);for(int i=0;i<3;i++)advanceFloor();
 whiteDeal=WhiteDeal::BorrowedTime;g.inv=0;
 for(int i=0;i<360;i++){
  g.x=float(i)*.005f;g.clock=i/60.f;
  borrowedTime::sample(1.f/60);
 }
 hurtRook(g.x,1,7,0);assert(g.mode==3);
 assert(borrowedTime::rescue()&&g.hp==5&&g.mode==1&&night.spent&&night.paid==1);
 assert(std::abs(g.x-.3f)<.001f&&std::abs(g.clock-1)<.01f&&court.hits==1);
 reload();assert(night.spent&&court.maxHP()==5);
 borrowedTime::sample(1.f/60);g.inv=0;hurtRook(0,1,6,0);
 assert(g.mode==3&&!borrowedTime::rescue());
 g.hp=1;g.mode=1;
 for(int hp=4;hp>0;hp--){
  advanceFloor();assert(!night.spent);
  borrowedTime::sample(1.f/60);
  g.inv=0;hurtRook(1,1,9,0);
  assert(borrowedTime::rescue()&&court.maxHP()==hp);
  reload();
 }
 advanceFloor();assert(!borrowedTime::armed());
}
static void previousRun(){
 campaign(19);roles[0]=PieceRole::Knight;ranks[Boots]=1;
 tape.clear();for(int i=0;i<210;i++){g.x=i*.005f;tape.record();}
 g.inv=0;hurtRook(0,1,9,0);tickFrame(.02f);
 assert(screen==Screen::Over);
 Profile copy;Bytes saved;decodeProfile(encodeProfile(profile,{}),copy,saved);
 const auto& lost=copy.black.lost;
 assert(lost.floor==1&&lost.frames==32&&lost.rank[Boots]&&lost.role==1&&lost.trace[0].x<0);
 for(unsigned seed=0;seed<64;seed++){
  campaign(seed);night.tape=lost;night.cellFlags=Signal;
  assert(landmark(LostRecording)<0);
  advanceFloor();
  int index=landmark(LostRecording);
  assert(index>=0&&landmark(ObservationCell)>=0&&landmark(GreedAltar)>=0);
  auto site=landmarks[index].center;
  for(vec2 p:discoveryCenters)assert(glm::distance(p,site)>3.f);
  stand(site);invoke(3);assert(screen==Screen::Decision);screenAge=1;invoke(0);
  assert(night.echoSlot&&night.played&&landmarkUsed(index));
  reload();
  assert(landmarkUsed(index)&&night.echoSlot&&landmark(LostRecording)==index);
  auto& u=units[night.echoSlot-1];
  assert(recordingPrize()==Boots);
  damage(u,200,0,1,0,0);
  assert(night.won&&!night.echoSlot&&rankOf(Boots)==1);
  assert(!startRecordingFight(site));
  reload();assert(night.won&&night.played&&rankOf(Boots)==1);
 }
}
static void events(){
 int seen[6]={};
 for(int seed=1;seed<=256;seed++){
  campaign(seed);advanceFloor();++seen[int(night.event)];
  const auto event=night.event;
  night.age=9;reload();assert(night.event==event&&night.age==9);
 }
 for(int n:seen)assert(n>0);
 campaign(19);night.event=Disturbance::Lockdown;night.age=4;
 bool blocked=false;
 for(int z=2;z<47&&!blocked;z++)for(int x=2;x<47&&!blocked;x++){
  float X=Dungeon::center(x)+Dungeon::tile*.5f-.01f,Z=Dungeon::center(z);
  if(!crossesShutter(X,Z,X+.1f,Z))continue;
  const float before=X;move(X,Z,.1f,0,.24f);assert(before==X);
  night.age=7;move(X,Z,.1f,0,.24f);assert(before<X);blocked=true;
 }
 assert(blocked);
 night.event=Disturbance::Mutiny;
 units[0]={};units[1]={};units[1].x=.6f;units[1].hp=units[0].hp=2;
 assert(fightRival(0,.01f,3)&&!units[1].hp&&!court.captures&&!g.kills);
 night.event=Disturbance::Flood;night.age=10;assert(floodStage()==1);
 assert(!risingWater(24,24)&&risingWater(25,25));
 night.event=Disturbance::Fallen;rig.reset();assert(rig.lens().y<2);
 court.summoned=true;tick(.016f,0,0);assert(!activeEvent(Disturbance::Fallen));
 coopActive=true;advanceFloor();assert(night.event==Disturbance::Quiet);coopActive=false;
}
static void operatorStory(){
 profile={};profile.black.clues=Named|Witness|Signed|Proved;
 campaign(4);night.cellFlags=Signal;placeLandmarks();
 int i=landmark(ObservationCell);
 assert(i>=0);stand(landmarks[i].center);invoke(3);
 assert(!boothOpen()&&(profile.black.clues&WhiteHeard));
 while(!whitePresent()&&court.floor<7)advanceFloor();
 stand(whiteCenter);invoke(whiteAction);invoke(blackSpeech);invoke(blackSpeech);
 assert(profile.black.clues&Transmission);invoke(whiteLeave);
 balance::floor={};balance::recording=true;
 winArbiter();balance::recording=false;
 assert(profile.black.clues&Judgement);
 assert(balance::floor.enemyCombat[balance::ArbiterEnemy][2]==1);
 assert(balance::floor.kills[7]==1&&balance::floor.enemies[4]==1);
 advanceFloor(Route::Archive);
 for(auto& site:landmarks){stand(site.center);invoke(3);}
 assert(profile.black.clues&RegisterFound);
 advanceFloor(Route::Subbasement);
 for(auto& site:landmarks){stand(site.center);invoke(3);}
 assert(reserveOpen());g.xp=0;
 for(int i=0;i<3;i++){stand(reserveContact(i));tickFrame(1.f/60);}
 assert(profile.black.clues&PowerFound);
 for(int seed=1;seed<=256;seed++){
  campaign(seed);night.cellFlags=Signal;placeLandmarks();
  i=landmark(ObservationCell);assert(i>=0);stand(landmarks[i].center);invoke(3);
  assert(boothOpen());
  auto target=Dungeon::cell(boothCenter.x,boothCenter.y);
  assert(dungeon.distance[Dungeon::index(target.x,target.z)]>0);
  auto layout=dungeon.floor;auto position=boothCenter;
  stand(position);reload();
  assert(dungeon.floor==layout&&nearBooth()&&position==boothCenter&&!secretEnding());
  invoke(boothAction);assert(night.transmitted&&!nearBooth());
  advanceFloor();assert(!boothOpen()&&lastOperator());
  reload();assert(secretEnding()&&endingAward()==LastOperator);
 }
 while(court.floor<runFinalFloor)advanceFloor();
 court.summoned=court.defeated=true;
 leaveDrop(Loot::Crown,g.x,g.z);drops.back().age=crownSettleTime;
 tickFrame(.02f);
 assert(screen==Screen::Victory&&unlockedAward(LastOperator)&&profile.black.clues&Released);
 reload();assert(g.mode==7&&endingAward()==LastOperator);
 campaign(1);assert(!secretEnding());
}
static void migration(){
 campaign(155);advanceFloor();applyLevelReward(Boots);
 auto prior=captureRun();
 RunSave h;std::memcpy(&h,prior.data(),sizeof h);
 night.talks.take(WhiteTopic);
 const size_t extra=sizeof(Mastery)+sizeof(Consequences);
 assert(h.version==38&&unpack(prior,true));
 prior.resize(prior.size()-sizeof(FieldState));
 h.version=37;h.bytes=prior.size();h.checksum=digest(prior);std::memcpy(prior.data(),&h,sizeof h);
 assert(unpack(prior,true));
 prior.resize(prior.size()-extra);
 h.version=36;h.bytes=prior.size();h.checksum=digest(prior);std::memcpy(prior.data(),&h,sizeof h);
 assert(unpack(prior,true)&&!night.talks.heard&&night.talks.ready());
 prior.resize(prior.size()-sizeof(NightShift));
 h.version=35;h.bytes=prior.size();h.checksum=digest(prior);std::memcpy(prior.data(),&h,sizeof h);
 Profile before{};before.awards=(1u<<ShiftEnding)|(1u<<PuzzleMate)|(1u<<ComplexFeelings);before.feats=4;
 auto data=encodeProfile(before,prior);
 data.erase(data.begin()+featsHeaderSize,data.begin()+profileHeaderSize);
 uint32_t header[]={profileWithFeats,uint32_t(data.size()),0};
 std::memcpy(data.data(),header,sizeof header);header[2]=digest(data);std::memcpy(data.data(),header,sizeof header);
 Bytes saved;decodeProfile(data,profile,saved);
 assert(profile.feats==before.feats&&saved==prior&&unpack(saved,true));
 restoreStoryMilestones();
 assert(night.campaign&&rankOf(Boots)==1&&court.floor==2&&!profile.black.lost.floor);
 assert(profile.black.clues==(Witness|Judgement|RegisterFound|PowerFound));
 auto broken=captureRun();
 broken[broken.size()-sizeof(FieldState)-extra-sizeof(NightShift)+offsetof(NightShift,echoSlot)]=255;
 std::memcpy(&h,broken.data(),sizeof h);h.checksum=digest(broken);std::memcpy(broken.data(),&h,sizeof h);
 assert(!unpack(broken,true));
 for(std::array<uint8_t,3> invalid:{std::array<uint8_t,3>{7,0,0},{2,0,241},{0,2,0}}){
  broken=captureRun();
  std::memcpy(broken.data()+broken.size()-sizeof(FieldState)-extra-3,invalid.data(),3);
  std::memcpy(&h,broken.data(),sizeof h);h.checksum=digest(broken);std::memcpy(broken.data(),&h,sizeof h);
  assert(!unpack(broken,true));
 }
}
static void previews(){
 auto saved=encodeProfile(profile,savedRun);
 for(auto scene:{"recording","blackout","lockdown","civil war","flood","camera failure","rewind","black"}){
  show(Screen::Title);snprintf(debugInput,sizeof debugInput,"%s",scene);runDebugCommand();
  assert(sandboxRun&&!night.campaign);
  if(!strcmp(scene,"recording")){
   assert(landmarkAt(1.48f)==landmark(LostRecording));
   invoke(3);assert(screen==Screen::Decision);screenAge=1;invoke(0);assert(night.echoSlot);
  }else if(!strcmp(scene,"black"))assert(screen==Screen::WhiteOffer&&blackDialogue::exchange.locked);
  else if(!strcmp(scene,"rewind"))assert(borrowedTime::armed());
  else assert(night.event!=Disturbance::Quiet);
  leaveSandbox();assert(encodeProfile(profile,savedRun)==saved);
 }
}
int main(){
 sound=false;
 talk();rewind();previousRun();events();operatorStory();migration();previews();endlessVisits();
 puts("Black, five-second rescue, 64 lost builds, five events, 256 control rooms and ending passed.");
}
