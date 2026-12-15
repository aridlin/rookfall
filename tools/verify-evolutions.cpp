#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
static void press(int key){
 inputKey(key,true,false);inputKey(key,false,false);
}
static void setupRun(unsigned seed){
 start(Hammer,seed);night.campaign=1;court.arrival=0;
 show(Screen::Play);accumulator=0;runIris=false;
}
static void restore(){
 auto b=captureRun();assert(unpack(b,false));
 start(Chair,333);
 assert(unpack(b,true));
}
static int inspect(LandmarkKind kind){
 for(int i=0;i<4;i++)if(landmarks[i].kind==kind){
  auto at=landmarks[i].center;
  g.x=at.x;g.z=at.y;dungeon.updateFlow(g.x,g.z);rig.reset();
  invoke(3);assert(screen==Screen::Decision);screenAge=1;return i;
 }
 assert(false);return -1;
}
static void weaponForms(){
 for(int slot=0;slot<weaponKinds;slot++)for(int path:{1,2}){
  setupRun(115);
  setSandboxRank(weaponUpgradeIds[slot],1);
  mastery.kills[slot]=evolutions[slot].quota-1;
  Unit& u=units[0];u.hp=u.maxHp=2;u.z=.3f;
  auto hit=[&]{damage(u,1,1,0,0,0,false,false,slot);};
  hit();assert(!offerEvolution());
  hit();hit();assert(mastery.kills[slot]==evolutions[slot].quota);
  assert(offerEvolution()&&screen==Screen::Evolution&&evolutionSlot==slot);
  const float time=g.clock;
  inputKey(4,true,false);
  if(path==1)tickFrame(.36f);
  else for(int i=0;i<26;i++)tickFrame(.016f);
  assert(screenAge>=choiceDelay);
  inputKey(4,false,false);
  assert(g.clock==time&&screen==Screen::Evolution&&!evolved(slot));
  restore();assert(mastery.ready(slot));
  if(path==2)press(1);
  press(4);
  assert(screen==Screen::Play&&mastery.form[slot]==path&&!offerEvolution());
  assert(evolvedMask()==(1u<<slot));
  assert(!evolutionParts(slot,path).empty());
  restore();assert(mastery.form[slot]==path);
  advanceFloor();assert(mastery.form[slot]==path);
 }
 setupRun(99);assert(!evolvedMask()&&!mastery.kills[0]);
 // Different local views of the same network tick must agree on who chooses.
 coopActive=networkCoop=true;onlineSeat=0;
 setupRun(117);
 {GuestFighter fighter;g.levels[Hammer]=1;mastery.kills[Hammer]=evolutions[Hammer].quota;}
 onlineDrafts[1].pending=true;assert(!offerEvolution());
 onlineSeat=1;assert(!offerEvolution());onlineDrafts={};
 assert(offerEvolution()&&evolutionSeat==1);
 applyRoomAction(0,2,evolutionAction,0);assert(screen==Screen::Evolution);
 applyRoomAction(1,2,evolutionAction+2,0);assert(screen==Screen::Evolution);
 applyRoomAction(1,2,evolutionAction+1,0);
 assert(screen==Screen::Play&&guestBuild.mastery.form[Hammer]==2&&!mastery.form[Hammer]);
 networkCoop=coopActive=false;onlineSeat=-1;
}
static void alternatives(){
 for(int slot=0;slot<weaponKinds;slot++){
  setupRun(321);setSandboxRank(weaponUpgradeIds[slot],1);
  mastery.preset(slot);mastery.form[slot]=2;
  Unit& u=units[0];u.hp=u.maxHp=20;u.z=.58f;
  g.dirX=0;g.dirZ=1;
  switch(slot){
   case Hammer:
    u.hp=1;assert(strikeMelee(0)&&u.hp<=0&&hammerWave.age==0);
    units[1].hp=10;units[1].z=.95f;
    advanceHammerWave(.12f);assert(units[1].hp<10);break;
   case Chair:{
    assert(strikeMelee(1)&&u.vy>0);u.y=.5f;
    const auto hp=u.hp;damage(u,1,1,0,0,0,false,false,Chair);
    assert(u.hp==hp-4);break;
   }
   case Cards:{
    u={};float z=0;
    while(z<30&&dungeon.fits(0,z+.04f,.07f))z+=.04f;
    shots[0]={0,z,0,6.6f,1,1,0,1};
    stepCards(.01f);
    assert(shots[0].vz<0&&(shots[0].touched&banked)&&!(shots[0].touched&1));break;
   }
   case SpoolSlot:
    spool.z=.9f;spool.outbound=1;stepSpool(spoolReturn,spoolCatch);assert(u.hp==16);break;
   case RivetSlot:
    units[1]=units[2]=u;units[1].z=1.27f;units[2].z=1.86f;
    fireRivet();assert(u.hp>units[1].hp&&units[1].hp>units[2].hp&&units[2].hp<20);break;
   case ArcSlot:
    arcTarget=0;arcAge=.79f;stepArc(.02f);assert(u.hp==18);break;
   case BombSlot:
    bomb.age=bombFuse-.01f;stepBomb(.02f);assert(u.hp<16&&u.vz<0);break;
  }
 }
}
static void switches(){
 for(unsigned seed=1;seed<49;seed++){
  setupRun(seed);advanceFloor(Route::Foundry);
  int i=inspect(FoundrySwitch);press(5);
  assert(screen==Screen::Play&&!landmarkUsed(i));
  inspect(FoundrySwitch);
  const bool cut=seed%2;
  g.clock=1;invoke(cut?0:1);assert(landmarkUsed(i));
  assert(factoryTime(3)==(cut?1.f:4.f));restore();
  assert(landmarkUsed(i)&&factoryTime(3)==(cut?1.f:4.f));
  if(cut&&seed%3==0){
   debt.marks=4;debt.due=court.floor+1;
   advanceFloor();assert(debt.active);restore();assert(debt.active);
  }
  advanceFloor();
  if(cut)assert(night.event==Disturbance::Blackout);
  assert(consequences.power==PowerMode::Normal);
 }
}
static void recruit(){
 for(unsigned seed=1;seed<=35;seed++){
  setupRun(seed);auto& b=night.tape;
  b.floor=3;b.primary=seed%weaponKinds;b.rank[weaponUpgradeIds[b.primary]]=3;
  advanceFloor();int i=inspect(LostRecording);invoke(1);
  assert(night.played&&!night.echoSlot&&consequences.ally&&landmarkUsed(i));
  restore();assert(consequences.ally&&landmarkUsed(i));
  Unit& u=units[0];u.hp=u.maxHp=1;u.x=g.x+.22f;u.z=g.z;
  stepRecordingAlly(.016f);assert(u.hp<=0&&consequences.flash>0&&!mastery.kills[Hammer]);
  advanceFloor();assert(!consequences.ally);
 }
}
static void keyboard(){
 resizeGame(1280,720);savedRun.clear();show(Screen::Title,1);
 buttons.clear();clearUi();title();
 auto old=starting;
 press(1);assert(focused==titleIncidents&&starting==old);
 press(0);assert(focused==1);
 press(3);assert(focused==2||focused==3);
 press(1);press(0);assert(starting==old);
 for(auto b:buttons){
  focused=b.id;press(tabForward);assert(focused!=b.id);
  press(tabReverse);assert(focused==b.id);
 }
 focused=titlePiece;const auto before=chosenRole;
 press(1);assert(chosenRole!=before);press(0);assert(chosenRole==before);
 menuContact.advance(.016f);
 press(4);assert(chosenRole!=before);
 assert(menuContact.released==titlePiece&&menuContact.recoil(titlePiece)>0);
 menuContact.advance(.14f);assert(menuContact.recoil(titlePiece)==0);
}
int main(){
 sound=false;sandboxRun=true;
 weaponForms();alternatives();switches();recruit();keyboard();
 puts("14 forms, pending and chosen saves, two seats, 48 foundries, 35 allies and menu navigation passed.");
}
