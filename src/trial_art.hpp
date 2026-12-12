#pragma once

// The four solid piers are part of the authored room. Keep every moving
// surface inside a pier face or flush with the traversable floor.
static void drawTrial(Mesh& m,const ViewVolume& view,vec3 eye){
 vec3 center(trialCenter.x,0,trialCenter.y);
 if(court.floor<2||debt.active||inPractice()||!view.containsSphere(center+vec3(0,.8f,0),5.f))return;
 const bool active=trial.phase==TrialPhase::Running,won=trial.phase==TrialPhase::Won;
 const bool expired=trial.phase==TrialPhase::Expired,ready=trial.phase==TrialPhase::Ready;
 const bool closed=expired||(ready&&court.summoned);
 const int target=trialTarget();
 const int count=won?target:active?std::clamp(court.captures-trial.captures,0,target):0;
 float remain=active?clamp(trial.time/trialDuration()):closed?0.f:1.f;
 const float spin=accessibilityMode||won||closed?0.f:active?2*Pi*(1-remain):.12f*g.clock;
 const float advance=ready?0.f:active?smooth(0,.6f,trialDuration()-trial.time):1.f;
 auto band=[&](float r,float w,float y,int ink,float tone=1.f){
  ring(m,center+vec3(0,y,0),r,w,0,2*Pi,tone,ink);
 };
 auto sector=[&](float a,float span,float r,float w,float y,int ink,float tone){
  auto at=[&](float angle,float radius){return center+vec3(cosf(angle)*radius,y,sinf(angle)*radius);};
  quad(m,at(a,r),at(a+span,r),at(a+span,r+w),at(a,r+w),tone,ink);
 };
 band(.02f,1.05f,.023f,8,.81f);
 band(.91f,.18f,.026f,8,.18f);
 band(1.13f,.043f,.027f,7);
 band(1.44f,.055f,.027f,7);
 const float pitch=2*Pi/target;
 for(int i=0;i<target;i++){
  const float a=i*pitch-Pi*.5f;
  for(int j=0;j<3;j++)sector(a+.025f+j*(pitch-.05f)/3,(pitch-.05f)/3,1.18f,.24f,.033f,
    i<count?6:8,closed?.22f:.66f);
 }
 for(int i=0;i<24;i++){
  float a=i*Pi/12;
  sector(a+spin,.116f,.81f,.15f,.037f,7,1);
  sector(a-Pi*.5f,.044f,1.54f,i%6?.12f:.29f,.033f,7,1);
 }
 // Send a pulse down the four tracks as the doors release each wave.
 if(active&&!accessibilityMode){
  auto signal=[&](float wave){
   float t=(wave-trial.time)/.52f;
   if(t>=0&&t<1)ring(m,center+vec3(0,.088f,0),.32f+2.42f*t,.13f*(1.f-t),0,2*Pi,1,6);
  };
  signal(trialDuration());
  for(float wave:trialWaves)signal(wave);
 }
 if(active)ring(m,center+vec3(0,.042f,0),1.69f,.09f,-Pi*.5f,2*Pi*remain,1,6);
 // Radial jaws withdraw to uncover the clock when the entry fee is paid.
 for(int i=0;i<4;i++){
  float a=i*Pi*.5f+Pi*.25f;
  auto frame=glm::rotate(glm::translate(mat4(1),center),a,{0,1,0});
  b(m,frame,{0,.056f,.55f+advance*.22f},{.32f,.026f,.27f},.35f,8);
  b(m,frame,{0,.072f,.46f+advance*.22f},{.28f,.012f,.056f},1,closed?7:6);
  if(!dungeon.authored)continue;
  for(float side:{-1.f,1.f})
   b(m,frame,{side*.095f,.028f,2.25f},{.043f,.012f,.83f},1,won?6:7);
 }
 if(active){
  auto pointer=glm::rotate(glm::translate(mat4(1),center),spin,{0,1,0});
  b(m,pointer,{0,.103f,-.35f},{.093f,.028f,.78f},1,6);
  tube(m,center+vec3(0,.10f,0),center+vec3(0,.14f,0),.13f,.13f,12,1,7);
 }else{
  auto frame=glm::rotate(glm::translate(mat4(1),center),closed?Pi*.25f:0.f,{0,1,0});
  if(won){
   b(m,frame,{0,.08f,.18f},{.66f,.02f,.11f},1,6);
   for(int i=-1;i<=1;i++)b(m,frame,{i*.26f,.08f,-.086f},{.14f,.02f,i?.36f:.55f},1,6);
  }else for(float angle:{0.f,Pi*.5f})
   b(m,glm::rotate(frame,angle,{0,1,0}),{0,.081f,0},{.144f,.02f,.72f},1,7);
 }
 if(!dungeon.authored)return;
 for(int i=0;i<4;i++){
  vec2 n(i%2?-1:1,i>=2?-1:1);
  vec2 pier=trialCenter-n*(2*Dungeon::tile);
  if(!view.containsSphere({pier.x,1.3f,pier.y},2.1f))continue;
  // Do not put an instrument between the lens and the player.
  if(glm::dot(pier-trialCenter,vec2(eye.x,eye.z)-cameraRook())>0)continue;
  for(vec2 normal:{vec2(n.x,0),vec2(0,n.y)}){
   FloorRelief p(m,{pier+normal*Dungeon::tile*.5f,normal,0,1});
   if(glm::dot(eye-p.origin,p.normal)<.14f)continue;
   if(std::any_of(enemyDoors.begin(),enemyDoors.end(),[&](const EnemyDoor& door){
    return door.inward==normal&&glm::distance(door.wall,vec2(p.origin.x,p.origin.z))<1.1f;
   }))continue;
   p.reliefBox(0,1.34f,1.13f,2.66f,.065f,.24f);
   for(float sign:{-1.f,1.f})p.reliefBox(sign*.49f,1.34f,.09f,2.67f,.095f,.69f);
   p.plate(-.34f,.24f,.68f,1.5f,7,1,.083f);
   for(int j=0;j<6;j++){
    const bool lit=won||(active&&remain*6>j);
    p.plate(-.28f,.3f+.23f*j,.56f,.14f,lit?6:8,lit?1:.4f,.098f);
   }
   float shutter=expired?0.f:advance;
   p.plate(-.36f,.18f+shutter*1.50f,.72f,1.56f-shutter*1.48f,8,.56f,.108f);
   if(expired)for(float sign:{-1.f,1.f})p.stroke({-.27f,.90f-sign*.36f},{.27f,.90f+sign*.36f},.09f,7,1,.12f);
   p.disk({0,2.14f},.37f,7,1,.105f,16);
   p.disk({0,2.14f},.29f,won?6:5,1,.116f,16);
   float hand=closed?Pi*.75f:spin;
   vec2 d(-sinf(hand),cosf(hand));
   p.stroke(vec2(0,2.14f)-d*.07f,vec2(0,2.14f)+d*.26f,.07f,7,1,.13f);
  }
 }
}
