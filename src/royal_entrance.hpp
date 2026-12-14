#pragma once

// The lift is driven by the boss's existing invulnerability clock. All
// camera and animation offsets reach zero before the first legal hit.
namespace royalEntrance {
static mat4 frame(const mat4& vp,const Unit& boss){
 if(accessibilityMode||boss.hp<=0||boss.wait<=0||boss.kind!=4||!court.summoned)return vp;
 const float t=1-boss.wait/royalEntryTime;
 const float move=smooth(0,.37f,t)*(1-smooth(.70f,1,t));
 // Reframe in the image plane. Moving the actual spider to the boss can
 // put its lens through a wall or throw the rook out of sight on portrait.
 vec2 low(1),high(-1);
 auto include=[&](vec3 at){
  auto p=vp*glm::vec4(at,1);
  if(p.w<.04f)return false;
  vec2 q=vec2(p)/p.w;
  low=glm::min(low,q);high=glm::max(high,q);
  return true;
 };
 vec2 r=cameraRook();
 if(!include({boss.x,2.52f,boss.z})||!include({boss.x,0,boss.z})||
    !include({r.x,0,r.y})||!include({r.x,1.43f,r.y}))return vp;
 if(coopActive){
  vec2 other=onlineSeat==1?vec2(g.x,g.z):partnerPosition();
  include({other.x,.6f,other.y});
 }
 const vec2 mid=(high+low)*.5f,half=(high-low)*.5f;
 const float scale=std::clamp(std::min(.75f/(half.x+.16f),.61f/(half.y+.12f)),.64f,1.24f);
 vec2 shift=glm::clamp(-mid*scale,vec2(-.42f,-.41f),vec2(.42f,.41f));
 // Never pull an in-frame player past the safe edge for a distant boss.
 const auto subject=vp*glm::vec4(r.x,.63f,r.y,1);
 vec2 player=vec2(subject)/subject.w;
 shift+=glm::clamp(player*scale+shift,vec2(-.63f),vec2(.63f))-(player*scale+shift);
 const float thump=combatMotion::beat(t,.72f,.755f,.795f)-.48f*combatMotion::beat(t,.795f,.826f,.88f);
 mat4 crop(1);
 crop[0][0]=crop[1][1]=1+(scale-1)*move;
 crop[3][0]=shift.x*move;crop[3][1]=shift.y*move-.019f*thump;
 return crop*vp;
}

struct Lift {float rise=0,turn=0,squat=0,pitch=0,scales=0;};
// Two studded halves rise in front of the lift and part on its catch.
static void portcullis(Mesh& mesh,vec3 center,float t){
 const float opened=smooth(.31f,.57f,t);
 const float height=1.56f*smooth(.10f,.27f,t)*(1-smooth(.6f,.81f,t));
 if(height<.02f)return;
 for(float sign:{-1.f,1.f}){
  vec3 base=center+vec3(sign*(.353f+.69f*opened),0,.57f-.56f*opened);
  for(int j=-1;j<=1;j++){
   vec3 root=base+vec3(.236f*j,0,0);
   float tip=height*(j==0?1.13f:1.f);
   box(mesh,root+vec3(0,tip*.42f,0),{.091f,tip*.84f,.092f},.27f,8);
   tube(mesh,root+vec3(0,tip*.84f,0),root+vec3(0,tip,0),.113f,0,4,.65f,8);
  }
  for(float y:{.23f,.69f}){
   vec3 rail=base+vec3(0,y*height,.029f);
   box(mesh,rail,{.687f,.083f,.12f},.18f,8);
   box(mesh,rail+vec3(0,0,.063f),{.59f,.026f,.009f},1,6);
  }
 }
}
static Lift draw(Mesh& mesh,const Unit& king){
 const float t=1-king.wait/royalEntryTime;
 const bool still=accessibilityMode;
 const float unlock=smooth(.08f,.30f,t),open=smooth(.19f,.43f,t);
 const float vanish=smooth(.82f,1,t);
 const float r=(still?.91f:.63f+.40f*smooth(0,.15f,t))*(1-.38f*vanish);
 const vec3 center(king.x,.017f,king.z);
 const float step=2*Pi/12;
 // The brass keys engage in pairs. Separate their toothed ends to reveal
 // a dark shaft behind the rising piece.
 for(int i=0;i<12;i++){
  const float a=step*i+(still?0:.46f*unlock);
  const float notch=i%2?.06f:0;
  auto p=[&](float x,float y,float h=0.f){
   const float angle=a+step*x;
   return center+vec3(cosf(angle)*y*r,h*(1-vanish),sinf(angle)*y*r);
  };
  tri(mesh,center,p(0,1),p(1,1),.115f,8);
  const float key=still?0:.12f*combatMotion::beat(t,.1f,.29f,.45f)+.10f*combatMotion::beat(t,.69f,.75f,.91f);
  const float inner=.025f+.77f*open;
  quad(mesh,p(.022f,inner,.016f),p(.978f,inner,.016f),p(.98f,.90f,.016f),p(.02f,.90f,.016f),i%2?.52f:.39f,8);
  quad(mesh,p(.04f,.88f,key+.03f),p(.96f,.88f,key+.03f),p(.96f,1+notch,key+.03f),p(.04f,1+notch,key+.03f),.78f,8);
  quad(mesh,p(.04f,.88f,.002f),p(.96f,.88f,.002f),p(.96f,.88f,key+.03f),p(.04f,.88f,key+.03f),.22f,8);
  quad(mesh,p(.22f,.895f,key+.032f),p(.78f,.895f,key+.032f),p(.78f,.976f,key+.032f),p(.22f,.976f,key+.032f),
       .18f,(i%6)<=unlock*6?6:8);
  if(!still&&t>.68f){
   const float s=smooth(.68f,1,t),rad=1.04f+1.28f*s;
   const float w=.14f*(1-s);
   quad(mesh,p(.03f,rad,.017f),p(.97f,rad,.017f),p(.97f,rad+w,.017f),p(.03f,rad+w,.017f),.27f,i%3?10:6);
  }
 }
 if(still)return {-2.65f*(1-smooth(.22f,.82f,t)),0,0};
 const float lift=smooth(.28f,.61f,t);
 const float fall=clamp((t-.61f)/.13f);
 const float impact=combatMotion::beat(t,.722f,.761f,.845f)-.36f*combatMotion::beat(t,.81f,.86f,.96f);
 // Keep the moment of contact common to all five entrance animations.
 if(court.gatekeeper()){
  portcullis(mesh,center,t);
  return {-2.65f*(1-lift)+.18f*(lift-fall*fall),0,.20f*impact};
 }
 if(court.hollowKnight()){
  const float spring=smooth(.32f,.57f,t);
  const float pitch=-.39f*combatMotion::beat(t,.36f,.56f,.73f)+.21f*impact;
  return {-2.65f*(1-spring)+.62f*(spring-fall*fall),-1.f*(1-smooth(.30f,.71f,t)),.17f*impact,pitch};
 }
 if(court.arbiter()){
  const float sway=.49f*sinf(t*19.f)*(1-smooth(.52f,1,t));
  return {-2.65f*(1-lift)+.14f*(lift-fall*fall),0,.086f*impact,0,sway};
 }
 const int count=court.regent()?6:4;
 const float height=combatMotion::beat(t,.16f,.51f,.735f);
 if(height>0){
  for(int i=0;i<count;i++){
   const float a=2*Pi*i/count+.59f+.41f*lift;
   vec3 axis(cosf(a),0,sinf(a)),side(-axis.z,0,axis.x);
   const vec3 at=center+axis*(.84f+.18f*lift);
   float h=height*.94f;
   if(court.regent()){
    vec3 tip=at+vec3(0,h*1.72f,0),joint=at+vec3(0,h*.57f,0);
    vec3 ridge=joint+axis*.14f;
    tri(mesh,at,joint-side*.12f,tip,.23f,8);
    tri(mesh,at,joint+side*.12f,tip,.87f,8);
    tri(mesh,ridge,tip,joint-side*.12f,1,6);
   }else{
    tube(mesh,at,at+vec3(0,h,0),.122f,.096f,6,.37f,8);
    tube(mesh,at+vec3(0,h*.75f,0),at+vec3(0,h*.85f,0),.121f,.121f,6,1,6);
    tube(mesh,at+vec3(0,h*.87f,0),at+vec3(0,h*1.06f,0),.137f,.13f,6,.8f,8);
   }
  }
 }
 const float turn=court.regent()?1.48f:.49f;
 return {-2.65f*(1-lift)+.385f*(lift-fall*fall),turn*(1-smooth(.32f,.74f,t)),.155f*impact};
}
}
