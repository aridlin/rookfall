#pragma once
static constexpr float castleRecharge=3.4f,castleDuration=.18f;
static float castleCooldown=0,castleTime=0;
static bool castleCanCheck=false;
static unsigned castleChecks=0;
static vec2 travelDirection(0,-1),castleDirection(0,-1);
static void resetCastle(){castleTime=castleCooldown=0;castleCanCheck=false;castleChecks=0;travelDirection={0,-1};}
static float castlePeriod(){return castleRecharge*(1.f-.15f*ranks[QuickCastle])*(ranks[Overclock]?1.30f:1.f);}
static bool launchCastle(vec2 direction){
 if(ridingScooter()||g.mode!=1||castleCooldown>0||g.freeze>0)return false;
 float length=glm::length(direction);
 castleDirection=length>.05f?direction/length:travelDirection;
 castleTime=castleDuration;castleCooldown=castlePeriod();castleCanCheck=true;
 g.inv=std::max(g.inv,.15f);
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
 if(coopActive)travel=stayWithPartner({g.x,g.z},partner.position,travel);
 move(g.x,g.z,travel.x,travel.y,.35f);
 castleTime-=slice;
}
