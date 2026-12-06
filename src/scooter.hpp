#pragma once

// Steering follows a heading, independent of the way auto-attacks face.
struct ScooterState {
 float yaw=0,wallYaw=0,wallTime=0;
};
static ScooterState scooter;
static unsigned scooterBumps=0;
static constexpr float scooterSpeed=5.45f,scooterTurnRate=3.9f;
static vec2 scooterDirection(float yaw){return {sinf(yaw),cosf(yaw)};}
static void mountScooter(){
 scooter={atan2f(travelDirection.x,travelDirection.y),0,0};
 castleTime=castleCooldown=0;castleCanCheck=false;
 emitBurst(BurstKind::Dust,g.x,.08f,g.z);
}
static void stepScooter(float dt,float mx,float mz){
 scooter.wallTime=std::max(0.f,scooter.wallTime-dt);
 float target=scooter.yaw;
 if(scooter.wallTime>0)target=scooter.wallYaw;
 else if(mx*mx+mz*mz>.01f)target=atan2f(mx,mz);
 float difference=std::remainder(target-scooter.yaw,2*Pi);
 scooter.yaw=std::remainder(scooter.yaw+std::clamp(difference,-scooterTurnRate*dt,scooterTurnRate*dt),2*Pi);
 vec2 heading=scooterDirection(scooter.yaw),before(g.x,g.z);
 float travel=scooterSpeed*(1.f+.06f*ranks[Boots])*dt;
 move(g.x,g.z,heading.x*travel,heading.y*travel,.35f);
 vec2 moved=vec2(g.x,g.z)-before;
 // If the deck catches the wall head-on, steer toward a clear tangent.
 // The guide uses the same turn limit as player steering.
 if(scooter.wallTime==0&&glm::dot(moved,heading)<travel*.46f){
  scooter.wallYaw=scooter.yaw+Pi;
  for(float turn:{Pi*.5f,-Pi*.5f,Pi*.75f,-Pi*.75f}){
   float candidate=scooter.yaw+turn;
   vec2 end=vec2(g.x,g.z)+scooterDirection(candidate)*.72f;
   if(dungeon.clear(g.x,g.z,end.x,end.y,.35f)){scooter.wallYaw=candidate;break;}
  }
  scooter.wallYaw=std::remainder(scooter.wallYaw,2*Pi);
  scooter.wallTime=std::abs(std::remainder(scooter.wallYaw-scooter.yaw,2*Pi))/scooterTurnRate+.12f;
  emitBurst(BurstKind::Steel,g.x,.12f,g.z,heading);
  ++scooterBumps;
 }
 if(g.phase>.6f)g.heading=scooter.yaw;
}
