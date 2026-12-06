#pragma once

// Keep the checkpoint layout. The final two floats were the old wall assist.
struct ScooterState {
 float yaw=0,wallYaw=0,wallTime=0;
};
static ScooterState scooter;
static unsigned scooterBumps=0;
static bool scooterContact=false;
static constexpr float scooterSpeed=5.45f,scooterTurnRate=3.9f;
static vec2 scooterDirection(float yaw){
 vec2 heading(sinf(yaw),cosf(yaw));
 if(std::abs(heading.x)<.000001f)heading.x=0;
 if(std::abs(heading.y)<.000001f)heading.y=0;
 return heading;
}
static void mountScooter(){
 scooter={atan2f(travelDirection.x,travelDirection.y),0,0};scooterContact=false;
 castleTime=castleCooldown=0;castleCanCheck=false;
 emitBurst(BurstKind::Dust,g.x,.08f,g.z);
}
static void stepScooter(float dt,float mx,float mz){
 if(mx*mx+mz*mz>.01f){
  float target=atan2f(mx,mz),difference=std::remainder(target-scooter.yaw,2*Pi);
  float turn=scooterTurnRate*(hasRelic(CounterBearing)?1.30f:1.f)*dt;
  scooter.yaw=std::remainder(scooter.yaw+std::clamp(difference,-turn,turn),2*Pi);
 }
 vec2 heading=scooterDirection(scooter.yaw),before(g.x,g.z);
 float travel=scooterSpeed*(1.f+.06f*ranks[Boots])*dt;
 vec2 step=heading*travel;
 if(coopActive)step=stayWithPartner(before,partner.position,step);
 move(g.x,g.z,step.x,step.y,.35f);
 vec2 moved=vec2(g.x,g.z)-before;
 bool touching=glm::dot(moved,heading)<travel*.46f;
 if(touching&&!scooterContact){
  emitBurst(BurstKind::Steel,g.x,.12f,g.z,heading);++scooterBumps;
 }
 scooterContact=touching;
 if(g.phase>.6f)g.heading=scooter.yaw;
}
