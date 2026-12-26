#pragma once
#include "knight.hpp"
static constexpr float rookFootprint=.35f;
static constexpr float castleRecharge=3.4f,castleDuration=.18f;
static float castleCooldown=0,castleTime=0;
static bool castleCanCheck=false;
static unsigned castleChecks=0;
struct CastleImpact {vec2 at{};bool interrupted=false;int count=1;};
struct CastleChain {
 std::array<int,3> slots{};
 int count=0;
 bool crossed=false;
 uint64_t passed=0;
 float hop=0;
 bool contains(int slot)const{
  for(int i=0;i<count;++i)if(slots[i]==slot)return true;
  return false;
 }
};
static CastleChain castleChain;
struct PassCut {vec2 at{};int slot=-1;float remaining=0;};
struct PassState {std::array<PassCut,4> cuts{};};
static PassState passes;
struct MiracleState {
 vec2 queen{},beam{},drop{};
 float life=0,wait=0,fall=0,landed=0;
 int pawns=0;
 void leaveFloor(){int kept=pawns;*this={};pawns=kept;}
};
static MiracleState miracles;
// Resolve a single axial wall face. A diagonal corner slide must never buy a
// second crossing or place a player outside the traversable floor.
static bool phaseStep(float& x,float& z,vec2 v,bool enabled,bool& crossed){
 const vec2 start(x,z);
 move(x,z,v.x,v.y,rookFootprint);
 if(!enabled||crossed)return false;
 const bool horizontal=std::abs(v.x)>std::abs(v.y);
 if(horizontal?(x!=start.x||v.x==0):(z!=start.y||v.y==0))return false;
 const int dx=horizontal?(v.x>0?1:-1):0,dz=horizontal?0:(v.y>0?1:-1);
 auto c=Dungeon::cell(x,z);
 if(dungeon.open(c.x+dx,c.z+dz)||!dungeon.open(c.x+2*dx,c.z+2*dz))return false;
 float tx=dx?Dungeon::center(c.x+2*dx):x,tz=dz?Dungeon::center(c.z+2*dz):z;
 if(!dungeon.fits(tx,tz,rookFootprint))return false;
 x=tx;z=tz;crossed=true;return true;
}
#include "piece_moves.hpp"
// Carry a fraction of a forward dash into the first strides. Braking and
// reversal still use ordinary walk physics. Never carry through a wall.
static void carryCastle(PieceRole role,vec2 direction,vec2 input,vec2 displacement,vec2& velocity){
 if(role!=PieceRole::Rook||glm::dot(input,direction)<.55f||glm::dot(displacement,direction)<.001f)return;
 velocity+=direction*std::clamp(10.f-glm::dot(velocity,direction),0.f,6.9f);
}
static CastleImpact castleImpact;
static vec2 travelDirection(0,-1),castleDirection(0,-1);
// Ground travel is local to each fighter. Castle and recoil remain independent impulses.
static vec2 walkVelocity{};
template<class Move>
static void walkRook(float& x,float& z,vec2& velocity,vec2 input,int boots,float dt,Move moveRook,float pace=1.f){
 const float input2=glm::dot(input,input);
 if(input2==0&&velocity==vec2(0))return;
 const float speed=3.1f*pace*(1+.12f*boots);
 if(input2>1.f)input/=sqrtf_(input2);
 const vec2 target=input*speed;
 vec2 distance{};
 // Stop the old slide before starting a reversal. Split the tick at rest so
 // replay and fractional-frame previews integrate the same acceleration.
 if(glm::dot(target,velocity)<0){
  const float stop=glm::length(velocity)/(speed*48.f);
  const float slice=std::min(dt,stop);
  const vec2 next=velocity*(1.f-slice/stop);
  distance+=(velocity+next)*(.5f*slice);
  velocity=next;dt-=slice;
 }
 const vec2 change=target-velocity;
 const float difference=sqrtf_(glm::dot(change,change));
 // Full speed in 45 ms, stop from full speed in 26 ms, at every boot rank.
 const float rate=speed*(glm::dot(change,velocity)<0?39.f:22.f);
 const float ramp=std::min(dt,difference/rate);
 const vec2 next=difference>rate*dt?velocity+change*(rate*dt/difference):target;
 distance+=(velocity+next)*(.5f*ramp)+next*(dt-ramp);
 const vec2 before(x,z);
 moveRook(x,z,distance.x,distance.y,rookFootprint);
 velocity=next;
 if(distance.x!=0&&x==before.x)velocity.x=0;
 if(distance.y!=0&&z==before.y)velocity.y=0;
}
// A short skid covers the gap between taps. Releasing in flight coasts,
// steering redirects momentum, and a deliberate reversal still brakes.
static void travelFighter(float& x,float& z,vec2& velocity,vec2 input,int boots,float dt,
                          PieceRole role,const KnightHop& hop,const PieceMove& skill,float dash,bool phase,bool& crossed){
 float pace=rolePace(role,input)*skill.pace(role,dash);
 if(activeEvent(Disturbance::Flood)&&hop.air<=0){
  const auto tile=Dungeon::cell(x,z);
  if(risingWater(tile.x,tile.z))pace*=1.f-.35f*floodStage();
 }
 if(role!=PieceRole::Knight||!hop.sliding()){
  // A brace, scoop and the opening of Orbit let the player walk. Illegal Move
  // applies to that travel instead of granting a separate dash.
  if(phase&&dash>0&&(role==PieceRole::Pawn||role==PieceRole::Queen||role==PieceRole::Fishguy)){
   walkRook(x,z,velocity,input,boots,dt,[&](float& px,float& pz,float dx,float dz,float){
    phaseStep(px,pz,{dx,dz},true,crossed);
   },pace);
  }else walkRook(x,z,velocity,input,boots,dt,move,pace);
  return;
 }
 const float limit=3.1f*pace*(1+.12f*boots)*hop.pace();
 const float speed=glm::length(velocity),amount=glm::length(input);
 vec2 next=velocity;
 if(amount>.05f){
  const vec2 steer=input/amount;
  const float along=glm::dot(velocity,steer);
  if(along<-.6f*speed){
   next+=steer*std::min(limit*std::min(amount,1.f)-along,limit*dt*24.f);
  }else{
   const vec2 direction=velocity*(1.f-std::min(dt*15.f,1.f))+steer*(std::max(.1f,speed)*std::min(dt*15.f,1.f));
   const float target=std::max(speed,limit*std::min(amount,1.f));
   next=glm::normalize(direction)*std::min(speed+limit*dt*13.f,target);
  }
 }else next*=std::max(0.f,1.f-dt*(hop.air>0?.83f:13.f));
 const vec2 delta=(velocity+next)*(.5f*dt),before(x,z);
 move(x,z,delta.x,delta.y,rookFootprint);
 velocity=next;
 if(x==before.x&&delta.x!=0)velocity.x=0;
 if(z==before.y&&delta.y!=0)velocity.y=0;
}
static void walkRook(float& x,float& z,vec2& velocity,vec2 input,int boots,float dt){
 walkRook(x,z,velocity,input,boots,dt,move,rolePace(activeRole(),input));
}
static void resetCastle(){pieceMove={};knightHop={};hammerWave={};miracles.leaveFloor();passes={};castleChain={};walkVelocity={};castleTime=castleCooldown=0;castleCanCheck=false;castleChecks=0;travelDirection={0,-1};}
static float castlePeriod(){
 const float bearing=hasRelic(CounterBearing)&&!ridingScooter()?1.15f:1.f;
 return (challengeRules&HeavyCastle?2.f:1.f)*castleRecharge*roleData(activeRole()).recharge*castleRankFactor(ranks[QuickCastle])*(ranks[Overclock]?1.30f:1.f)/bearing;
}
static bool launchCastle(vec2 direction){
 if(ridingScooter()||g.mode!=1||g.hp<=0)return false;
 const bool jump=activeRole()==PieceRole::Knight;
 const bool again=pieceMove.secondPress(activeRole());
 const bool charged=abilityReady(activeRole(),pieceMove,castleTime,castleCooldown)&&(!whiteCastlePending||again);
 if(jump){
  if(!knightHop.request())return false;
  knightHop.takeOff(charged);
  pieceMove.rush.commit();
  emitBurst(BurstKind::Dust,g.x,.05f,g.z,-travelDirection);
  g.freeze=0;
  if(!charged)return true;
 }else if(!charged)return false;
 g.freeze=0; // A ready castle breaks melee hit-stop.
 float length=glm::length(direction);
 castleDirection=length>.05f?direction/length:travelDirection;
 if(!jump)pieceMove.rush.commit();
 pieceMove.begin(activeRole(),{g.x,g.z},castleDirection,again);
 if(again&&activeRole()==PieceRole::Queen)return true;
 if(balance::recording)++balance::floor.castles;
 if(coopActive)teamPlay.dashWindow[guestFighterActive?1:0]=.24f;
 castleChain={};
 castleTime=abilityDuration(activeRole());castleCanCheck=true;
 if(!again)castleCooldown=castlePeriod();
 whiteCastlePending=!again&&whiteDeal==WhiteDeal::BloodCastle;
 if(activeRole()!=PieceRole::Pawn&&activeRole()!=PieceRole::Fishguy)g.inv=std::max(g.inv,castleDuration+.04f);
 return true;
}
static void advanceAbility(PieceRole role,PieceMove& skill,float& x,float& z,vec2& velocity,
                           vec2 direction,vec2 input,float& dash,float dt,float reach,bool phase,bool& crossed){
 skill.advance(dt,input);
 if(dash<=0)return;
 const vec2 start(x,z);
 const float slice=std::min(dt,dash);
 if(role==PieceRole::Bishop&&skill.blink){
  blinkStep(skill,x,z,direction,reach,phase,crossed);
  velocity={};
 }else if(role==PieceRole::Rook||role==PieceRole::Knight){
  const float speed=(4.f+8.f*dash/castleDuration)*reach*roleData(role).reach;
  if(role==PieceRole::Rook||glm::dot(input,input)>.01f){
   const vec2 travel=(role==PieceRole::Knight?glm::normalize(input):direction)*(speed*slice);
   phaseStep(x,z,travel,phase,crossed);
  }
 }
 dash-=slice;
 if(role==PieceRole::Pawn&&skill.blocked)dash=0;
 if(dash<=0)carryCastle(role,direction,input,vec2(x,z)-start,velocity);
}
static void stepCastle(float dt,float mx,float mz){
 castleChain.hop=std::max(0.f,castleChain.hop-dt);
 castleCooldown=std::max(0.f,castleCooldown-dt);
 vec2 movement(mx,mz);float len=glm::length(movement);
 if(len>.1f)travelDirection=movement/len;
 advanceAbility(activeRole(),pieceMove,g.x,g.z,walkVelocity,castleDirection,movement,castleTime,dt,
                hasRelic(LongStep)?1.33f:1.f,ranks[IllegalMove]!=0,castleChain.crossed);
}
