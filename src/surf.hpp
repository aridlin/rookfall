#pragma once

// Course coordinates are across, up and distance down the spillway. Render
// with -distance as world Z. Both the mesh and collision use these planes.
namespace spillway {
struct Bank {
 float start,end,center,width,slope;
 float lip()const{return slope==0?end:end-3.1f;}
 float grade(float s)const{return slope==0?0:s<lip()?-.185f:.14f;}
 float height(float x,float s)const{
  if(slope==0)return -.185f*start-.057f*start-1.f;
  return -.185f*s-.057f*start+slope*(x-center)+.325f*std::max(0.f,s-lip());
 }
 bool covers(float x,float s)const{
  return s>=start&&s<=end&&std::abs(x-center)<=width*.5f;
 }
};
constexpr Bank banks[]={
 {0,20,-1.3f,9,1.08f},{24,46,1.3f,9,-1.10f},{51,75,-1.4f,9,1.16f},
 {81,110,1.4f,9,-1.16f},{116,143,-1.2f,9,1.12f},{150,181,1.2f,9,-1.12f},
 {187,230,0,14,0}
};
constexpr int finish=int(std::size(banks))-1;
constexpr float tick=1.f/120;
struct Run {
 vec3 pos{},velocity{};
 float clock=0,spin=0,carry=0,flash=0,tilt=0;
 int bank=0,checkpoint=0,falls=0,reward=0;
 bool started=false,won=false,hintsDismissed=false;
 bool showHints()const{return !hintsDismissed&&checkpoint<2&&!won;}
 int guide()const{
  return checkpoint<finish&&pos.z>=banks[checkpoint+1].start?checkpoint+1:checkpoint;
 }
 void respawn(){
  bank=checkpoint;
  const auto& b=banks[bank];
  const float x=b.center-(b.slope>0?1.6f:-1.6f);
  pos={x,b.height(x,b.start+1),b.start+1};
  const float speed=11.f+1.15f*bank;
  velocity={0,speed*b.grade(pos.z),speed};
  tilt=0;started=false;
 }
 void reset(){*this={};respawn();}
 void retry(){
  const bool hide=!showHints();
  reset();hintsDismissed=hide;
 }
 void step(vec2 input){
  flash=std::max(0.f,flash-tick);
  if(won)return;
  spin+=tick;
  // Do not carry the failing input through the remaining substeps on respawn.
  if(!started&&(flash>0||glm::dot(input,input)<.04f))return;
  started=true;clock+=tick;
  const float side=std::clamp(input.x,-1.f,1.f);
  // Cap the gain along the requested direction, never the existing speed.
  // Pushing into the high side opposes the sideways slide from gravity.
  if(std::abs(side)>.01f){
   const float sign=side<0?-1.f:1.f;
   float gain=std::max(0.f,(bank<0?2.45f:2.1f)-sign*velocity.x);
   velocity.x+=sign*std::min(gain,std::abs(side)*tick*(bank<0?17.f:76.f));
  }
  velocity.z=std::max(7.f,velocity.z-tick*4.f*std::max(0.f,input.y));
  if(input.y<0&&velocity.z<16)velocity.z-=tick*4.f*input.y;
  velocity.y-=22.f*tick;
  const vec3 old=pos;
  pos+=velocity*tick;

  bank=-1;
  for(int i=checkpoint;i<=finish;++i){
   const auto& b=banks[i];
   if(!b.covers(pos.x,pos.z))continue;
   const float floor=b.height(pos.x,pos.z);
   if(pos.y>floor||old.y<b.height(old.x,old.z)-.09f)break;
   vec3 normal=glm::normalize(vec3(-b.slope,1,-b.grade(pos.z)));
   velocity-=normal*std::min(0.f,glm::dot(normal,velocity));
   pos.y=floor;bank=i;
   if(i>checkpoint){checkpoint=i;flash=.32f;}
   if(i==finish&&pos.z>=194.f){won=true;velocity={};}
   break;
  }
  // Release from the high edge with the velocity tangent to the bank.
  if(bank>=0)tilt+=(banks[bank].slope-tilt)*tick*9;
  else tilt*=1-4*tick;
  if(pos.y<-.242f*pos.z-10||std::abs(pos.x)>16||pos.z>banks[finish].end){
   ++falls;respawn();flash=.48f;
  }
 }
 void advance(float dt,vec2 input){
  carry+=std::clamp(dt,0.f,.1f);
  while(carry>=tick-1.e-7f){step(input);carry-=tick;}
 }
};
}
