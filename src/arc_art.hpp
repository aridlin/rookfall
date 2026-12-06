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
 float spread=style==1?.24f:.14f;
 for(float sign:{-1.f,1.f}){
  limb(mesh,pose,{.27f,0,sign*.08f},{.65f,.015f,sign*spread},.047f,.038f,.74f,8,6);
  limb(mesh,pose,{.65f,.015f,sign*spread},{.84f,0,sign*.055f},.038f,.027f,1,6,6);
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
 vec3 previous=start;
 for(int i=1;i<=5;++i){
  float t=i/5.f;
  vec3 next=glm::mix(start,end,t)+side*(sinf(i*2.7f+age*95.f)*.095f*sinf(t*Pi));
  vec3 edge=side*width;
  quad(mesh,previous-edge,previous+edge,next+edge,next-edge,1,6);
  previous=next;
 }
}
static void drawArcAttack(Mesh& mesh,vec3 position,vec3 eye){
 vec3 aim(g.dirX,0,g.dirZ);
 vec3 tip=drawArcTool(mesh,position+vec3(0,.63f,0)+aim*.06f,aim,equippedWeapon(ArcSlot));
 if(!arcLocked())return;
 const auto& target=units[arcTarget];
 vec3 hit(target.x,.63f+target.y,target.z);
 arcRibbon(mesh,tip,hit,eye,g.phase,.031f);
 int neighbor=arcNeighbor();
 if(neighbor>=0){
  const auto& other=units[neighbor];
  arcRibbon(mesh,hit,{other.x,.63f+other.y,other.z},eye,g.phase+.07f,.022f);
 }
}
