#pragma once

static void scheduleDisturbance(){
 night.event=Disturbance::Quiet;night.age=0;
 if(!night.campaign||coopActive||court.floor<2||court.arbiter()||route!=Route::Regular)return;
 const auto roll=whiteMix(court.seed^0x7d418123u);
 if(roll%100<44)night.event=Disturbance(1+(roll/100)%5);
}
static bool factionMember(int i){
 return i<kingSlot&&!isEcho(i)&&units[i].hp>0&&units[i].kind!=4;
}
// Both factions remain hostile to the player. A nearby rival pulls an idle
// fighter off the chase, without retargeting any attack already telegraphed.
static bool fightRival(int slot,float dt,float playerDistance){
 auto& u=units[slot];
 if(!activeEvent(Disturbance::Mutiny)||!factionMember(slot)||u.wind>0||u.burst>0||u.y>0)return false;
 int rival=-1;
 float range=std::min(5.5f,playerDistance*1.35f);
 for(int j=1-slot%2;j<kingSlot;j+=2){
  if(!factionMember(j))continue;
  const auto& other=units[j];
  float d=std::hypot(other.x-u.x,other.z-u.z);
  if(d<range&&dungeon.clear(u.x,u.z,other.x,other.z,.28f)){rival=j;range=d;}
 }
 if(rival<0)return false;
 auto& other=units[rival];
 vec2 dir=vec2(other.x-u.x,other.z-u.z)/std::max(range,.001f);
 u.heading=atan2f(dir.x,dir.y);u.wait-=dt;
 if(range>.83f){
  u.vx=dir.x*1.86f;u.vz=dir.y*1.86f;
  move(u.x,u.z,u.vx*dt,u.vz*dt,.28f);
 }else{
  u.vx=u.vz=0;
  if(u.wait<=0){
   u.wait=.71f;other.hp=std::max(0.f,other.hp-2);
   other.stun=.16f;other.vx=dir.x*2.f;other.vz=dir.y*2.f;
   other.wind=other.burst=0;
   if(!other.hp)other.dead=unitDeathHold;
   // No player kill, seal or XP for an enemy-on-enemy capture.
   emitBurst(other.hp?BurstKind::Steel:BurstKind::Shatter,other.x,.58f,other.z,dir);
  }
 }
 return true;
}
