#pragma once

static vec3 drawArcTool(Mesh& mesh,vec3 grip,vec3 forward,int style){
 vec3 side(-forward.z,0,forward.x);
 mat4 pose(1);
 pose[0]=glm::vec4(forward,0);pose[2]=glm::vec4(side,0);pose[3]=glm::vec4(grip,1);
 b(mesh,pose,{.04f,-.12f,0},{.21f,.31f,.16f},.12f,8);
 limb(mesh,pose,{-.27f,0,0},{.37f,0,0},.145f,.12f,.58f,8,7);
 for(int i=0;i<4;i++){
  float x=-.23f+i*.12f;
  limb(mesh,pose,{x,0,0},{x+.026f,0,0},.152f,.152f,1,i%2?7:6,7);
 }
 if(style>=5){
  static const Mesh tips[]={finishes::arc(5),finishes::arc(6),finishes::arc(7)};
  appendPosedWeapon(mesh,tips[style-5],pose);
  return worldAt(pose,{.84f,0,0});
 }
 if(style==4){
  limb(mesh,pose,{.29f,0,0},{.53f,0,0},.108f,.215f,.78f,8,4);
  limb(mesh,pose,{.53f,0,0},{.75f,0,0},.216f,.093f,.65f,8,4);
  limb(mesh,pose,{.515f,0,0},{.548f,0,0},.227f,.227f,1,6,4);
  for(float sign:{-1.f,1.f}){
   limb(mesh,pose,{.16f,0,sign*.096f},{.43f,.095f,sign*.228f},.036f,.029f,.68f,8,6);
   limb(mesh,pose,{.43f,.095f,sign*.228f},{.68f,.03f,sign*.21f},.029f,.043f,.84f,8,6);
  }
  limb(mesh,pose,{.71f,0,0},{.84f,0,0},.048f,.028f,1,6,6);
  return worldAt(pose,{.84f,0,0});
 }
 float spread=style>=3?.29f:style==1?.24f:.14f;
 for(float sign:{-1.f,1.f}){
  limb(mesh,pose,{.27f,0,sign*.08f},{.65f,.015f,sign*spread},.047f,.038f,.74f,8,6);
  limb(mesh,pose,{.65f,.015f,sign*spread},{.84f,0,sign*.055f},.038f,.027f,1,6,6);
 }
 if(style==3){
  for(float side:{-.29f,.29f})limb(mesh,pose,{.55f,-.07f,side},{.55f,.13f,side},.073f,.073f,.82f,8,7);
 }
 if(style==2){
  b(mesh,pose,{.44f,0,0},{.29f,.30f,.29f},.30f,8);
  b(mesh,pose,{.58f,0,0},{.04f,.31f,.31f},1,6);
 }
 return worldAt(pose,{.84f,0,0});
}

static void arcRibbon(Mesh& mesh,vec3 start,vec3 end,vec3 eye,float age,float width){
 vec3 tangent=end-start;
 if(glm::dot(tangent,tangent)<.035f)return;
 vec3 side=glm::normalize(glm::cross(tangent,eye-start)+vec3(.0001f));
 const float phase=accessibilityMode?0.f:std::fmod(age,arcPulseInterval)/arcPulseInterval;
 const float envelope=accessibilityMode?1.f:1.f+.70f*(1.f-phase)*(1.f-phase);
 const auto& segments=unitCircle(8);
 vec3 previous=start;
 for(int i=1;i<=8;++i){
  float t=i/8.f;
  const float bend=i==8?0.f:(i%2?1.f:-1.f)*(.065f+.064f*segments[i].y*segments[i].y);
  const float vibration=accessibilityMode?0.f:.045f*sinf(i*2.7f+age*24.f);
  vec3 next=glm::mix(start,end,t)+side*(bend+(i==8?0:vibration));
  vec3 edge=side*(width*envelope);
  quad(mesh,previous-edge,previous+edge,next+edge,next-edge,1,6);
  if(i==int(phase*8)+1){
   const vec3 tip=(previous+next)*.5f;
   quad(mesh,previous,tip+edge*2.45f,next,tip-edge*2.45f,1,7);
  }
  previous=next;
 }
}
static void drawArcAttack(Mesh& mesh,vec3 position,vec3 eye){
 const auto& target=units[arcTarget];
 vec3 hit(target.x,.63f+target.y,target.z);
 vec3 aim=glm::normalize(vec3(hit.x-position.x,0,hit.z-position.z)+vec3(.0001f,0,0));
 vec3 side(-aim.z,0,aim.x);
 const vec3 grip=position+vec3(0,.63f,0)+side*.38f+aim*.06f;
 vec3 tip=drawArcTool(mesh,grip,aim,equippedWeapon(ArcSlot));
 addKit(mesh,glm::rotate(glm::translate(mat4(1),grip),atan2f(-aim.z,aim.x),vec3(0,1,0)),ArcSlot,mastery.form[ArcSlot]);
 arcRibbon(mesh,tip,hit,eye,arcAge,.031f);
 // The bolt takes a pulse to arrive. Only flare after the damage tick.
 if(!accessibilityMode&&arcAge>=arcPulseInterval){
  const float t=std::fmod(arcAge,arcPulseInterval)/.088f;
  if(t<1){
   const auto face=pieceView(hit,eye);
   vec3 delta=eye-hit;
   const vec3 p=hit+delta*(.47f/std::max(.6f,glm::length(delta)));
   const vec3 a=(face.right*.13f+face.up*.29f)*(1-t);
   const vec3 b=(face.right*.10f-face.up*.044f)*(1-t);
   quad(mesh,p+a,p+b,p-a,p-b,1,7);
  }
 }
 int neighbor=arcNeighbor();
 if(neighbor>=0){
  const auto& other=units[neighbor];
  arcRibbon(mesh,hit,{other.x,.63f+other.y,other.z},eye,arcAge+.07f,.022f);
 }
}
