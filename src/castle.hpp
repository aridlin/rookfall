#pragma once
static constexpr float rookFootprint=.35f;
static constexpr float castleRecharge=3.4f,castleDuration=.18f;
static float castleCooldown=0,castleTime=0;
static bool castleCanCheck=false;
static unsigned castleChecks=0;
struct CastleImpact {vec2 at{};bool interrupted=false;};
static CastleImpact castleImpact;
static vec2 travelDirection(0,-1),castleDirection(0,-1);
// Ground travel is local to each fighter. Castle and recoil remain independent impulses.
static vec2 walkVelocity{};
template<class Move>
static void walkRook(float& x,float& z,vec2& velocity,vec2 input,int boots,float dt,Move moveRook){
 const float input2=glm::dot(input,input);
 if(input2==0&&velocity==vec2(0))return;
 const float speed=3.1f*(1+.12f*boots);
 if(input2>1.f)input/=sqrtf_(input2);
 const vec2 target=input*speed;
 vec2 distance{};
 // Stop the old slide before starting a reversal. Split the tick at rest so
 // replay and fractional-frame previews integrate the same acceleration.
 if(glm::dot(target,velocity)<0){
  const float stop=glm::length(velocity)/(speed*38.f);
  const float slice=std::min(dt,stop);
  const vec2 next=velocity*(1.f-slice/stop);
  distance+=(velocity+next)*(.5f*slice);
  velocity=next;dt-=slice;
 }
 const vec2 change=target-velocity;
 const float difference=sqrtf_(glm::dot(change,change));
 // Full speed in 62.5 ms, stop from full speed in 32 ms, at every boot rank.
 const float rate=speed*(glm::dot(change,velocity)<0?31.f:16.f);
 const float ramp=std::min(dt,difference/rate);
 const vec2 next=difference>rate*dt?velocity+change*(rate*dt/difference):target;
 distance+=(velocity+next)*(.5f*ramp)+next*(dt-ramp);
 const vec2 before(x,z);
 moveRook(x,z,distance.x,distance.y,rookFootprint);
 velocity=next;
 if(distance.x!=0&&x==before.x)velocity.x=0;
 if(distance.y!=0&&z==before.y)velocity.y=0;
}
static void walkRook(float& x,float& z,vec2& velocity,vec2 input,int boots,float dt){
 walkRook(x,z,velocity,input,boots,dt,move);
}
static void resetCastle(){walkVelocity={};castleTime=castleCooldown=0;castleCanCheck=false;castleChecks=0;travelDirection={0,-1};}
static float castlePeriod(){
 const float bearing=hasRelic(CounterBearing)&&!ridingScooter()?1.15f:1.f;
 return castleRecharge*(1.f-.15f*ranks[QuickCastle])*(ranks[Overclock]?1.30f:1.f)/bearing;
}
static bool launchCastle(vec2 direction){
 if(ridingScooter()||g.mode!=1||g.hp<=0||castleTime>0||castleCooldown>0||whiteCastlePending||g.freeze>0)return false;
 float length=glm::length(direction);
 castleDirection=length>.05f?direction/length:travelDirection;
 if(balance::recording)++balance::floor.castles;
 castleTime=castleDuration;castleCooldown=castlePeriod();castleCanCheck=true;
 whiteCastlePending=whiteDeal==WhiteDeal::BloodCastle;
 g.inv=std::max(g.inv,castleDuration+.04f);
 return true;
}
static void stepCastle(float dt,float mx,float mz){
 castleCooldown=std::max(0.f,castleCooldown-dt);
 vec2 movement(mx,mz);float len=glm::length(movement);
 if(len>.1f)travelDirection=movement/len;
 if(castleTime<=0)return;
 float slice=std::min(dt,castleTime);
 float speed=(4.f+8.f*castleTime/castleDuration)*(hasRelic(LongStep)?1.33f:1.f);
 vec2 travel=castleDirection*(speed*slice);
 move(g.x,g.z,travel.x,travel.y,rookFootprint);
 castleTime-=slice;
}
