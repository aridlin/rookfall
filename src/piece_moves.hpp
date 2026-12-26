#pragma once
#include "crown_rush.hpp"

// Movement belongs to the fighter. Room prediction advances the same timers
// and geometry, but only the simulation may spend a hit or award a promotion.
struct PieceMove {
 static constexpr float anchorTime=2.6f,braceTime=.46f,promotionTime=5.f;
 static constexpr float courtTime=2.65f,returnTime=.32f,spreadTime=.34f;
 static constexpr int followers=3;
 // The spoon, its ink and the swept collision sector share this timeline.
 static constexpr float scoopTime=.34f,scoopStart=.12f,scoopEnd=.82f;
 static float scoopPhase(float left){return std::clamp(1.f-left/scoopTime,0.f,1.f);}
 static int scoopFrame(float left){
  const float phase=scoopPhase(left);
  if(phase<scoopStart)return -1;
  if(phase>.91f)return 7;
  return std::clamp(int(std::round((phase-scoopStart)*6/(scoopEnd-scoopStart))),0,6);
 }
 static float scoopAngle(float phase){
  const float t=std::clamp((phase-scoopStart)/(scoopEnd-scoopStart),0.f,1.f);
  return 1.35f-2.7f*t*t*(3-2*t);
 }
 static vec2 scoopRay(vec2 dir,float angle){
  return dir*cosf(angle)+vec2(-dir.y,dir.x)*sinf(angle);
 }
 static float scoopRadius(float reach){return 2.15f*reach;}
 CrownRush rush;
 vec2 anchor{},from{},to{},impact{};
 float anchorLeft=0,trail=0,promoted=0,pulse=0,pulseRadius=0;
 float orbitLeft=0,rotation=0,spread=0;
 uint64_t hit=0;
 bool blink=false,rewind=false,blocked=false;
 bool returning()const{return orbitLeft>0&&orbitLeft<=returnTime;}
 bool secondPress(PieceRole role)const{
  return (role==PieceRole::Bishop&&anchorLeft>0)||
         (role==PieceRole::Queen&&orbitLeft>returnTime&&orbitLeft<=courtTime-spreadTime);
 }
 float pace(PieceRole role,float dash)const{
  if(role==PieceRole::Queen&&orbitLeft>0)return 1.36f;
  if(role==PieceRole::Fishguy&&dash>0)return .72f;
  if(role==PieceRole::Pawn)return dash>0?.38f:promoted>0?1.32f:1.f;
  return 1.f;
 }
 void begin(PieceRole role,vec2 origin,vec2 dir,bool again){
  if(role==PieceRole::Bishop){
   blink=true;rewind=again;
   if(!again)anchor=origin;
   anchorLeft=again?0:anchorTime;
  }else if(role==PieceRole::Fishguy){
   hit=0;blocked=false;
  }else if(role==PieceRole::Pawn)blocked=false;
  else if(role==PieceRole::Queen){
   if(!again){rotation=atan2f(dir.y,dir.x);spread=0;}
   orbitLeft=again?returnTime:courtTime;
   hit=0;
  }
 }
 void advance(float dt,vec2 input){
  rush.advance(dt);
  anchorLeft=std::max(0.f,anchorLeft-dt);
  promoted=std::max(0.f,promoted-dt);
  pulse=std::max(0.f,pulse-dt);
  trail=std::max(0.f,trail-dt);
  if(orbitLeft<=0)return;
  if(!returning())spread+=std::clamp(std::min(1.f,glm::length(input))-spread,-dt*3.6f,dt*3.6f);
  const float before=orbitLeft;
  orbitLeft=std::max(0.f,orbitLeft-dt);
  // One hit per enemy per circuit, plus a separate hit on the inward spiral.
  if((before>returnTime&&orbitLeft<=returnTime)||
     int((courtTime-before)/.9f)!=int((courtTime-orbitLeft)/.9f))hit=0;
  rotation+=dt*(returning()?9.f:2*Pi/.9f);
 }
 float radius(float reach)const{
  const float open=std::min({1.f,(courtTime-orbitLeft)/spreadTime,orbitLeft/returnTime});
  return .28f+(.76f+1.05f*spread)*reach*open;
 }
 vec2 follower(vec2 center,int i,float reach)const{
  const float angle=rotation+i*(2*Pi/followers);
  return center+radius(reach)*vec2(cosf(angle),sinf(angle));
 }
};
static PieceMove pieceMove;
static PieceRole displayedRole(){
 return activeRole()==PieceRole::Pawn&&pieceMove.promoted>0?PieceRole::Queen:activeRole();
}

static float abilityDuration(PieceRole role){
 if(role==PieceRole::Fishguy)return PieceMove::scoopTime;
 return role==PieceRole::Pawn?PieceMove::braceTime:castleDuration;
}
static bool abilityReady(PieceRole role,const PieceMove& skill,float dash,float cooldown){
 if(dash>0)return false;
 if(skill.secondPress(role))return true;
 if(role==PieceRole::Queen&&skill.orbitLeft>0)return false;
 return cooldown<=0;
}

// A blink must clear the full footprint. Stop flush with the first wall
// even on long diagonals. Illegal Move can still breach a single tile.
static void blinkStep(PieceMove& skill,float& x,float& z,vec2 dir,float reach,bool phase,bool& crossed){
 skill.blink=false;
 skill.from={x,z};skill.trail=.30f;
 const vec2 delta=skill.rewind?skill.anchor-skill.from:
    dir*((2.9f+.65f*std::abs(2.f*dir.x*dir.y))*reach);
 const vec2 end=skill.from+delta;
 if(!shuttersDown()&&dungeon.clear(x,z,end.x,end.y,rookFootprint)){
  x=end.x;z=end.y;skill.to=end;return;
 }
 const int steps=std::max(1,int(std::ceil(glm::length(delta)/.075f)));
 for(int i=1;i<=steps;i++){
  const vec2 p=skill.from+delta*(float(i)/steps);
  if(crossesShutter(x,z,p.x,p.y))break;
  if(!dungeon.clear(x,z,p.x,p.y,rookFootprint)){
   if(phase)phaseStep(x,z,p-vec2(x,z),true,crossed);
   break;
  }
  x=p.x;z=p.y;
 }
 skill.to={x,z};
}
