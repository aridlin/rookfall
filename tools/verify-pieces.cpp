#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include "legacy-rank-fixture.hpp"

static void fixture(PieceRole role){
 start(Hammer,117);
 roles[0]=role;
 g.freeze=0;
 court.arrival=0;
 for(auto& u:units)u.hp=0;
}

static constexpr float frame=1.f/60;
static vec2 pos(){return {g.x,g.z};}
static void arena(PieceRole role){
 coopActive=networkCoop=false;onlineSeat=-1;
 fixture(role);
 auto c=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(c.x)-1.4f;g.z=Dungeon::center(c.z);
 g.inv=0;g.phase=5;cool[Hammer]=100;spawn=30;
 for(auto& u:units)u={};
}
static Unit& target(int slot,vec2 offset){
 auto& u=units[slot];u={};
 u.x=g.x+offset.x;u.z=g.z+offset.y;
 u.hp=u.maxHp=15;u.wait=8;
 return u;
}
static void moveFrames(int count,vec2 dir={}){
 for(int i=0;i<count;i++)moveFighter(frame,dir.x,dir.y);
}
static void bishop(){
 arena(PieceRole::Bishop);
 const auto origin=pos();
 auto& a=target(0,{1,0});auto& b=target(1,{2,0});
 auto& side=target(2,{1,1.3f});
 assert(launchCastle({1,0}));moveFrames(1);
 assert(g.x-origin.x>2.8f&&pieceMove.anchor==origin);
 assert(a.hp==14&&b.hp==14&&side.hp==15&&castleChecks==1);
 assert(!launchCastle({1,0}));
 moveFrames(15,{0,1});
 assert(castleCooldown>0&&pieceMove.anchorLeft>0&&pos().y>origin.y);
 assert(launchCastle({0,1}));moveFrames(1);
 assert(glm::distance(pos(),origin)<.001f&&pieceMove.anchorLeft==0);
 assert(a.hp==10&&b.hp==10&&castleChecks==2);
 moveFrames(16);assert(!launchCastle({0,1}));
 arena(PieceRole::Bishop);
 assert(launchCastle({1,0}));moveFrames(160);
 assert(!pieceMove.anchorLeft&&!launchCastle({-1,0}));
 arena(PieceRole::Bishop);
 g.x=g.z=0;
 const auto wall=Dungeon::cell(Dungeon::tile,0);
 dungeon.floor[Dungeon::index(wall.x,wall.z)]=0;dungeon.rebuildClearance();
 auto& hidden=target(0,{1.9f,0});
 assert(launchCastle({1,0}));moveFrames(20);
 assert(g.x<.34f&&hidden.hp==15&&dungeon.fits(g.x,g.z,rookFootprint));
}
static void pawn(){
 arena(PieceRole::Pawn);
 const vec2 start=pos();
 auto& a=target(0,{1,0});auto& b=target(1,{-2.15f,0});
 const float hp=g.hp;
 ranks[Plating]=1;
 assert(launchCastle({1,0}));moveFrames(12);
 assert(pos()==start&&a.hp==15&&g.inv==0);
 hurtRook(a.x,a.z,3,0);
 assert(g.hp==hp&&!court.hits&&court.blocked==1&&guardTimer==0);
 moveFrames(1);
 assert(pieceMove.pulse>0&&castleTime==0&&a.hp==10&&b.hp==10&&castleChecks==1);
 assert(displayedRole()==PieceRole::Queen&&activeRole()==PieceRole::Pawn);
 assert(weaponDamage(3,Hammer,a)==6);
 moveFrames(305);
 assert(!pieceMove.promoted&&displayedRole()==PieceRole::Pawn&&weaponDamage(3,Hammer,a)==3);
 arena(PieceRole::Pawn);
 target(0,{.85f,0});
 assert(launchCastle({1,0}));moveFrames(30);
 assert(a.hp==13&&castleChecks==1&&!pieceMove.promoted);
 arena(PieceRole::Pawn);
 assert(launchCastle({1,0}));moveFrames(30);hurtRook(g.x,g.z,1,0);
 assert(g.hp==hp-1&&!pieceMove.promoted);
 arena(PieceRole::Pawn);
 assert(launchCastle({1,0}));hurtRook(g.x,g.z,1,6,true);
 assert(g.hp==hp-1&&!pieceMove.promoted);
}
static void queen(){
 arena(PieceRole::Queen);
 const auto origin=pos();
 auto& a=target(0,{1,0});auto& b=target(1,{1.95f,0});
 assert(launchCastle({1,0}));moveFrames(25);
 assert(pos()==origin&&a.hp==14&&b.hp==15&&castleChecks==1);
 assert(pieceMove.radius(1)<1.1f);
 moveFrames(19,{1,0});
 assert(pieceMove.radius(1)>2&&g.x>origin.x+.95f);
 const float cooldown=castleCooldown;
 assert(launchCastle({0,1})&&pieceMove.returning());
 assert(!launchCastle({1,0})&&castleCooldown==cooldown);
 auto& close=target(2,{.4f,0});
 moveFrames(25);
 assert(!pieceMove.orbitLeft&&close.hp==12&&castleChecks==1);
 arena(PieceRole::Queen);
 auto& far=target(0,{3.4f,0});
 assert(launchCastle({1,0}));moveFrames(165);
 assert(far.hp==15&&!pieceMove.orbitLeft&&!castleCanCheck);
}
static void scoop(){
 constexpr PieceRole fish=PieceRole::Fishguy;
 arena(fish);
 const auto hp=g.hp;
 auto& opening=target(0,{.4f,1.3f});
 auto& centre=target(1,{1.9f,0});
 auto& finish=target(2,{.4f,-1.3f});
 auto& behind=target(3,{-.6f,.2f});
 auto& out=target(4,{2.22f,0});
 assert(launchCastle({1,0})&&!launchCastle({0,1}));
 assert(castleCooldown==castlePeriod()&&castleTime==PieceMove::scoopTime&&g.inv==0);
 moveFrames(2);assert(opening.hp==15&&centre.hp==15);
 moveFrames(3);assert(opening.hp==13&&centre.hp==15&&finish.hp==15);
 moveFrames(5);assert(centre.hp==13&&centre.vx>5&&finish.hp==15);
 assert(std::abs(g.heading-Pi*.5f)<.001f);
 Mesh ink;
 const vec3 base(g.x,0,g.z);
 drawScoop(ink,base,base+vec3(0,3,7));assert(!ink.empty());
 for(const auto& v:ink){
  const vec2 gap(v.p.x-g.x,v.p.z-g.z);
  assert(gap.x>0&&glm::length(gap)<2.3f&&std::isfinite(v.p.y));
 }
 moveFrames(14);ink.clear();drawScoop(ink,base,base+vec3(0,3,7));
 assert(ink.empty()&&opening.hp==13&&centre.hp==13&&finish.hp==13);
 assert(behind.hp==15&&out.hp==15&&castleChecks==1&&castleTime==0);
 assert(castleCooldown>0&&castleCooldown<castlePeriod()*.5f&&!launchCastle({1,0}));

 arena(fish);
 auto& incoming=target(0,{0,1});
 assert(launchCastle({0,1}));
 moveFrames(2);
 hurtRook(g.x,g.z+1,2,0);
 assert(lastContact.guarded&&pieceMove.blocked&&court.blocked==1&&g.hp==hp);
 moveFrames(22);
 assert(incoming.hp==11&&incoming.vz>8&&!pieceMove.promoted);
 castleCooldown=g.inv=0; // Skip both recovery timers.
 assert(launchCastle({0,-1})&&!pieceMove.blocked&&!pieceMove.hit);
 hurtRook(g.x,g.z+1,1,0);assert(g.hp==hp-1&&!lastContact.guarded);
 arena(fish);
 assert(launchCastle({1,0}));moveFrames(13);
 hurtRook(g.x+1,g.z,1,0);assert(g.hp==hp-1&&!lastContact.guarded);
 arena(fish);
 assert(launchCastle({1,0}));hurtRook(g.x+1,g.z,1,hotPlateSource);
 assert(!pieceMove.blocked&&g.hp==hp-1);

 arena(fish);
 carriedRelics|=1u<<LongStep;
 auto& far=target(0,{2.7f,0});
 assert(launchCastle({1,0}));
 moveFighter(PieceMove::scoopTime,0,0);
 assert(far.hp==13&&castleChecks==1);
 arena(fish);g.x=g.z=0;
 auto wall=Dungeon::cell(Dungeon::tile,0);
 dungeon.floor[Dungeon::index(wall.x,wall.z)]=0;dungeon.rebuildClearance();
 auto& hidden=target(0,{1.9f,0});
 assert(launchCastle({1,0}));moveFrames(22);assert(hidden.hp==15);
 arena(fish);coopActive=true;roles[1]=fish;resetPartner();
 {GuestFighter partner;
  assert(launchCastle({1,0}));hurtRook(g.x+1,g.z,1,0);assert(pieceMove.blocked);
 }
 assert(!pieceMove.blocked&&guestBuild.skill.blocked&&!castleTime&&guestBuild.castleTime>0);
 coopActive=false;
}
static void motion(PieceRole role){
 arena(role);auto prediction=snapshotLocalRook();
 for(int i=0;i<164;i++){
  const vec2 intent=i<12?vec2(1,0):i<45?vec2(0,1):i<69?vec2(-1,0):vec2(0);
  bool press=i==0||i==40;
  if(press)launchCastle(intent);
  moveFrames(1,intent);
  predictRook(prediction,intent,press,frame);
  assert(glm::distance(prediction.position,pos())<.0005f);
  assert(pieceMove.anchorLeft==prediction.skill.anchorLeft&&pieceMove.orbitLeft==prediction.skill.orbitLeft);
 }
}
static void independentSeats(){
 arena(PieceRole::Bishop);coopActive=true;roles[1]=PieceRole::Queen;resetPartner();
 assert(launchCastle({1,0}));moveFrames(14);
 {GuestFighter partner;
  assert(!pieceMove.anchorLeft&&launchCastle({0,1}));moveFrames(25);
  assert(pieceMove.orbitLeft>0);
 }
 assert(!pieceMove.orbitLeft&&pieceMove.anchorLeft>0&&guestBuild.skill.orbitLeft>0);
 advanceFloor();assert(!pieceMove.anchorLeft&&!guestBuild.skill.orbitLeft);
 coopActive=false;
}

static void interactions(){
 for(auto role:{PieceRole::Pawn,PieceRole::Queen,PieceRole::Bishop,PieceRole::Fishguy}){
  arena(role);
  const float hp=g.hp;
  whiteDeal=WhiteDeal::BloodCastle;
  assert(launchCastle({1,0}));moveFrames(24);
  if(role==PieceRole::Queen){
   // Time the second press while the deal is still awaiting a hit.
   assert(whiteCastlePending&&g.hp==hp&&launchCastle({1,0}));
  }
  moveFrames(24);
  assert(!whiteCastlePending&&g.hp==hp-1);
  arena(role);
  ranks[Counterplay]=ranks[Plating]=ranks[Bomb]=1;
  guardTimer=bomb.cooldown=4.f;
  whiteDeal=WhiteDeal::BloodCastle;
  target(0,{.85f,0});
  assert(launchCastle({1,0}));moveFrames(36);
  assert(castleChecks==1&&!whiteCastlePending&&g.hp==hp&&guardTimer==0&&bomb.cooldown==0);

  arena(role);
  // A checkpoint must not import a stale anchor, active buff or court.
  assert(launchCastle({1,0}));moveFrames(7);
  const float remaining=castleCooldown;
  auto checkpoint=captureRun();
  assert(unpack(checkpoint,true)&&activeRole()==role);
  assert(castleCooldown==remaining&&!castleTime&&!castleCanCheck);
  assert(!pieceMove.anchorLeft&&!pieceMove.orbitLeft&&!pieceMove.promoted);
 }
 // Test on the real enemy wind-up, including the contact tick.
 arena(PieceRole::Pawn);
 auto& pin=target(0,{2.4f,0});pin.kind=1;pin.phase=-1;pin.wind=.21f;pin.ax=-1;
 const float before=g.hp;
 assert(launchCastle({1,0}));
 for(int i=0;i<18;i++)tick(frame,0,0);
 assert(g.hp==before&&court.blocked==1&&pieceMove.promoted>4&&pin.hp==10);
}
int main(){
 roomLocalDirections[1]=true;
 requestRoomCastle();
 roomLocalDirections[1]=false;
 assert(commandDirection(localMovement())==vec2(1,0));
 localCastlePress=false;
 assert(commandDirection(localMovement())==vec2(0));
 interactions();bishop();pawn();queen();scoop();independentSeats();
 for(int i=0;i<roleCount;++i)motion(PieceRole(i));
 for(int i=0;i<roleCount;++i){
  auto role=PieceRole(i);
  start(Hammer,117);
  roles[0]=role;
  auto checkpoint=captureRun();
  start(Hammer,100);
  assert(activeRole()==PieceRole::Rook);
  assert(unpack(checkpoint,true)&&activeRole()==role);
  auto rewrite=[&](int version){
   RunSave s;
   std::memcpy(&s,checkpoint.data(),sizeof s);
   s.version=version;s.bytes=checkpoint.size();s.checksum=digest(checkpoint);
   std::memcpy(checkpoint.data(),&s,sizeof s);
  };
  // The legacy fixture removes NightShift and both visitor markers.
  const auto legacy=role==PieceRole::Fishguy?PieceRole::Rook:role;
  checkpoint=captureV27();assert(unpack(checkpoint,true)&&activeRole()==legacy);
  checkpoint.resize(checkpoint.size()-sizeof(BattleDamage));
  rewrite(25);
  assert(unpack(checkpoint,true)&&activeRole()==legacy);
  checkpoint.back()=roleCount;
  rewrite(25);
  assert(!unpack(checkpoint,true));
  checkpoint.pop_back();
  rewrite(24);
  assert(unpack(checkpoint,true)&&activeRole()==PieceRole::Rook);

  // The Rook and Knight retain their original contact and landing rules.
  if(role!=PieceRole::Rook&&role!=PieceRole::Knight)continue;
  fixture(role);
  auto& u=units[0];u={};u.hp=10;u.x=g.x+.4f;u.z=g.z;
  assert(launchCastle({1,0}));
  moveFighter(.01f,0,0);
  assert(castleChecks==1&&u.hp==9);
  assert(castleCooldown>0&&castleCooldown<=castlePeriod()*.5f);

  fixture(role);
  vec2 origin(g.x,g.z);
  assert(launchCastle({1,0}));
  for(int j=0;j<60&&(castleTime>0||knightHop.air>0);++j){
   if(std::max(castleTime,knightHop.air)<=.011f){
    u={};u.hp=10;u.x=g.x-.95f;u.z=g.z;
   }
   moveFighter(.01f,role==PieceRole::Knight?1:0,0);
  }
  assert(castleTime==0&&g.x>origin.x);
  if(role==PieceRole::Knight)assert(g.z==origin.y&&u.stun>.5f&&knightHop.streak==1);
 }
 assert(rolePace(PieceRole::Bishop,{1,1})>rolePace(PieceRole::Bishop,{1,0}));
 fixture(PieceRole::Queen);coopActive=true;onlineSeat=1;
 applyRoomAction(1,7,0,int(PieceRole::Pawn));
 applyRoomAction(1,7,0,int(PieceRole::Fishguy));
 applyRoomAction(1,7,0,roleCount);
 assert(snapshotLocalRook().role==PieceRole::Pawn&&roles[0]==PieceRole::Queen);
 puts("Blink, parry, promotion, orbit, spoon sweep, six movement predictions, saves and guest roles passed.");
}
