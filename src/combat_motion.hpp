#pragma once

// A pose is sampled from the attack clock, including on a replay or a guest
// tick. The pivot stays at the foot of the atlas cell. Never advance an
// animation from a draw call (the selfie and gameplay cameras share it).
namespace combatMotion {
struct Pose {
 vec3 shift{};
 float lean=0,press=0,turn=0;
 void weight(vec3 axis,float angle,float travel=0){
  lean+=glm::dot(axis,spriteRight)*angle;
  shift+=axis*travel;
 }
};
static float beat(float t,float start,float top,float end){
 return smooth(start,top,t)*(1-smooth(top,end,t));
}
static Pose fighter(bool second,vec2 velocity){
 Pose pose;
 if(accessibilityMode||g.hp<=0||ridingScooter())return pose;
 const vec3 front(g.dirX,0,g.dirZ),side(front.z,0,-front.x);
 const float pace=std::min(1.f,glm::length(velocity)/3.2f);
 const float stride=sinf(g.clock*17.f);
 pose.weight({velocity.x,0,velocity.y},.026f);
 pose.lean+=stride*.037f*pace;
 pose.shift.y=.057f*pace*stride*stride;
 pose.press=(.033f-.068f*stride*stride)*pace;

 if(g.serial>0&&g.phase<.7f){
  const float t=hammerContact[second].pending&&g.weapon==Hammer?.23f:g.phase;
  if(g.weapon==Hammer||g.weapon==Chair){
   // Take the load over the back edge, throw the body through contact,
   // then pull the grip back after the head has stopped.
   const bool hammer=g.weapon==Hammer;
   const float load=beat(t,0,.151f,.225f),strike=beat(t,.155f,.23f,.405f);
   const float settle=beat(t,.28f,.405f,.585f);
   float swing=strike-load*.81f-settle*.33f;
   pose.weight(front,(hammer?.27f:.13f)*swing,.105f*swing);
   pose.weight(side,(hammer?.115f:.24f)*swing,.052f*swing);
   pose.turn=(hammer?.53f:-.97f)*swing;
   pose.press+=.10f*load+.087f*strike-.047f*settle;
   pose.shift.y+=.084f*beat(t,.135f,.19f,.23f);
  }else if(g.weapon==RivetSlot||g.weapon==Cards){
   const bool gun=g.weapon==RivetSlot;
   const float age=t-(gun?rivetFireTime:0);
   const float brace=gun?beat(age,-rivetWindup,-.012f,.02f):0;
   const float kick=beat(age,-.006f,.038f,.19f)-.34f*beat(age,.115f,.19f,.32f);
   pose.weight(front,.115f*brace-.21f*kick,-.095f*kick);
   pose.turn+=gun?0:.64f*kick;
   pose.press+=.06f*(brace+kick);
  }else if(g.weapon==SpoolSlot){
   const float pull=beat(t,0,spoolLaunch,.26f)-beat(t,.23f,spoolTurn,.54f)+.6f*beat(t,.53f,.61f,spoolCatch);
   pose.weight(front,.22f*pull,.075f*pull);
   pose.turn=.35f*pull;
  }
 }
 if(arcLocked()){
  const float pulse=sinf(arcAge*27.f);
  pose.weight(front,-.095f-.041f*pulse);
  pose.press+=.04f*(1.f+pulse);
 }
 if(castleTime>0&&activeRole()==PieceRole::Rook){
  float t=1-castleTime/castleDuration;
  pose.weight({castleDirection.x,0,castleDirection.y},.26f*sinf(t*Pi));
  pose.press+=.118f*(1-t)-.055f*sinf(t*Pi);
 }
 if(activeRole()==PieceRole::Fishguy&&castleTime>0){
  // Plant, drive through the arc, then catch the weight on the far foot.
  const float t=PieceMove::scoopPhase(castleTime);
  const float load=beat(t,0,.12f,.43f),drive=beat(t,.12f,.53f,.93f),settle=beat(t,.70f,.84f,1);
  pose={};
  pose.weight({castleDirection.x,0,castleDirection.y},-.085f*load+.145f*drive,.085f*drive-.045f*load);
  pose.press=.075f*load-.026f*drive+.05f*settle;
  return pose;
 }
 if(activeRole()==PieceRole::Bishop&&pieceMove.trail>0){
  const float t=1.f-pieceMove.trail/.30f;
  pose.shift.y+=.23f*sinf(t*Pi);
  pose.press-=.12f*(1.f-t);
  pose.turn+=.66f*(1.f-t);
 }
 if(activeRole()==PieceRole::Pawn){
  if(castleTime>0)pose.press+=.17f*smooth(0,.08f,PieceMove::braceTime-castleTime);
  if(pieceMove.pulse>0){
   const float jump=beat(.36f-pieceMove.pulse,0,.12f,.36f);
   pose.shift.y+=(pieceMove.blocked?.40f:.17f)*jump;
   pose.press-=.1f*jump;
  }
 }
 if(activeRole()==PieceRole::Queen&&pieceMove.orbitLeft>0){
  const float t=PieceMove::courtTime-pieceMove.orbitLeft;
  pose.shift.y+=(.18f+.036f*sinf(9*t))*smooth(0,.22f,t)*smooth(0,.23f,pieceMove.orbitLeft);
  pose.turn+=2.f*Pi*smooth(0,.44f,t);
 }
 if(bomb.age>=0&&bomb.age<.32f){
  vec2 aim=bomb.target-bomb.origin;
  aim/=std::max(glm::length(aim),.001f);
  const float throwWeight=beat(bomb.age,0,.061f,.22f)-.28f*beat(bomb.age,.16f,.215f,.32f);
  pose.weight({aim.x,0,aim.y},.27f*throwWeight,.075f*throwWeight);
  pose.press+=.08f*throwWeight;
 }
 if(court.hurt>.45f){
  const float age=.74f-court.hurt;
  const float flinch=beat(age,-.01f,.041f,.15f)-.32f*beat(age,.11f,.175f,.29f);
  pose.weight({-court.bearingX,0,-court.bearingZ},.27f*flinch,.08f*flinch);
  pose.press+=.12f*flinch;
 }else if(court.block>0)pose.press+=.1f*beat(guardFeedbackTime-court.block,-.01f,.035f,.19f);
 pose.press=std::clamp(pose.press,-.12f,.19f);
 pose.lean=std::clamp(pose.lean,-.39f,.39f);
 return pose;
}
static Pose opponent(const Unit& u,int slot){
 Pose pose;
 if(accessibilityMode)return pose;
 const bool pin=u.kind==1&&u.phase<0,ram=u.kind==2,jump=u.kind==3;
 const vec3 dir(u.ax,0,u.az);
 const vec3 v(u.vx,0,u.vz);
 if(u.stun>0){
  // The foot hits first. The top still has momentum on the rebound.
  const float down=beat(.52f-u.dust,-.01f,.035f,.147f);
  const float spring=beat(.52f-u.dust,.075f,.155f,.28f);
  pose.press=.19f*down-.063f*spring;
  const float hit=beat(.37f-u.dust,-.04f,.008f,.118f);
  pose.weight(v,.041f*(1-.5f*down)+.023f*hit);
  pose.press+=.113f*hit-.056f*std::min(1.f,u.y*3.f);
  pose.turn=.44f*u.y;
  if(ram)pose.weight(dir,.21f*down-.11f*spring);
 }else if(variantKind(u.kind)){
  // The articulated parts already animate in the atlas. Move the footing
  // with the same four wind and four release poses.
  auto& attack=variantAttack(int(u.kind));
  const float load=u.wind>0?smooth(0,1,1-u.wind/attack.wind):0;
  const float fire=u.burst>0?1-smooth(0,attack.flash,attack.flash-u.burst):0;
  if(u.kind==BellKind)pose.press=.13f*load-.125f*fire;
  if(u.kind==MortarKind)pose.press=.09f*load+.17f*fire;
  if(u.kind==SweeperKind)pose.weight(dir,.18f*(fire-load),.068f*(fire-load));
 }else if(u.wind>0){
  const float t=1-u.wind/enemyWind(int(u.kind),pin,elite(u));
  const float load=smooth(.03f,.74f,t);
  const float release=smooth(.84f,1,t);
  pose.weight(dir,(ram?-.14f:-.21f)*load+.12f*release,-.099f*load+.05f*release);
  pose.press=(jump?.24f:ram?.159f:.09f)*load-.046f*release;
  pose.turn=(pin?-.34f:jump?-.56f:.20f)*load;
 }else if(u.burst>0){
  const float t=1-u.burst/enemyBurst(int(u.kind),pin,elite(u));
  if(jump){
   pose.turn=-.54f+1.12f*sinf(t*Pi)+.54f*t;
   pose.weight(dir,.27f*cosf(Pi*t));
   pose.press=-.124f*(1-smooth(.11f,.75f,t));
  }else{
   const float hit=1-smooth(.54f,1,t);
   pose.weight(dir,(pin?-.26f:ram?.22f:.31f)*hit,(pin?-.097f:.06f)*hit);
   pose.press=(ram?.05f:-.076f)*hit;
   if(pin)pose.turn=.46f*hit;
  }
 }else{
  const float pace=std::min(1.f,glm::length(v)/1.16f);
  const float stride=sinf(g.clock*(ram?9.f:jump?13.f:16.f)+slot*2.39f);
  pose.weight(v,.065f);
  pose.shift.y=(ram?.012f:jump?.108f:.042f)*stride*stride*pace;
  pose.press=(.035f-.08f*stride*stride)*pace;
  pose.lean+=stride*pace*(ram?.03f:.057f);
 }
 pose.lean=std::clamp(pose.lean,-.44f,.44f);
 return pose;
}
// Two scratches trail a sliding foot. Only draw over ground already crossed.
// In particular, never extend the warning into a second apparent attack.
static void skid(Mesh& m,const Unit& u,vec3 foot){
 if(accessibilityMode||u.burst<=0||u.wind>0||u.stun>0||
    (u.kind!=1&&u.kind!=2)||(u.kind==1&&u.phase<0))return;
 const bool ram=u.kind==2;
 const float elapsed=enemyBurst(int(u.kind),false,elite(u))-u.burst;
 if(elapsed<=0)return;
 const float length=std::min(ram?1.32f:.89f,elapsed*enemyRushSpeed(int(u.kind),elite(u)));
 const vec3 dir(u.ax,0,u.az),side(-u.az,0,u.ax);
 const float tail=length*smooth(0,.045f,u.burst);
 for(float s:{-1.f,1.f}){
  vec3 start=foot+side*(s*(ram?.32f:.24f))+vec3(0,.05f,0);
  vec3 end=start-dir*tail;
  tri(m,start-side*.037f,start+side*.037f,end,.52f,69);
  vec3 point=start+vec3(0,ram?.29f:.56f,0);
  tri(m,point,point+vec3(0,.047f,0),point-dir*tail*.82f,1,7);
  if(ram){
   float sparks=elapsed*9.f+(s>0?.5f:0.f);
   sparks-=floorf(sparks);
   vec3 p=start+(end-start)*sparks+side*(s*.19f*sparks)+vec3(0,.2f*sinf(Pi*sparks),0);
   tri(m,p-side*.038f,p+side*.038f,p-dir*.17f,1,6);
  }
 }
}
// A short cast silhouette grounds the billboard. The stencilled dots thin
// out as the piece lifts, while its contact patch stays at the landing point.
static void shadow(Mesh& m,vec3 foot,float height,float radius,const Pose& pose={}){
 if(accessibilityMode)return;
 float air=std::max(0.f,foot.y+pose.shift.y);
 const vec3 sun(.67f,0,.33f),across(-.442f,0,.897f);
 vec3 root=vec3(foot.x,.009f,foot.z)+sun*air;
 vec3 reach=sun*(height*(1-pose.press))+vec3(pose.shift.x,0,pose.shift.z)+
            spriteRight*(height*.43f*pose.lean);
 const vec3 end=root+reach;
 if(!dungeon.clear(foot.x,foot.z,end.x,end.z,.025f))return;
 constexpr float bands[]={0,.25f,.63f,.73f,.92f,1};
 const float width[]={1,.96f,.37f,.73f,.72f,.43f};
 float strength=.34f/(1+1.86f*air);
 for(int i=0;i<5;i++){
  vec3 a=root+reach*bands[i],b=root+reach*bands[i+1];
  vec3 ua=across*(width[i]*radius),ub=across*(width[i+1]*radius);
  quad(m,a-ua,a+ua,b+ub,b-ub,strength*(1-.56f*bands[i]),69);
 }
}
static void enemy(Mesh& sprites,Mesh& ground,const Unit& u,int slot,vec3 foot,vec3 eye){
 const auto pose=opponent(u,slot);
 shadow(ground,foot,u.kind?1.26f:.92f,u.kind?.326f:.28f,pose);
 drawEnemyPiece(sprites,u,foot+pose.shift,eye,pose.lean,-1,pose.press,pose.turn);
}
}
