#pragma once

// Both the sealed Foundry and the shop detour use these machines. Only the
// detour carries the extra hot-plate rules and XP.
static bool foundryWorks(){
 return route==Route::Foundry||(inIncident()&&currentIncident().enemy==MortarKind);
}
struct ForgeBay {WallBay wall; float phase;};
static std::vector<ForgeBay> forgeBays;
struct CastingRun {vec3 center;float direction;};
static std::vector<CastingRun> castingRuns;
static void bakePress(FloorRelief& p){
 p.reliefBox(0,1.74f,2.38f,3.44f,.055f,.16f);
 for(float s:{-1.f,1.f}){
  p.reliefBox(s*1.08f,1.8f,.17f,3.5f,.19f,.43f);
  for(float y:{.48f,1.8f,3.18f})p.disk({s*1.08f,y},.054f,5,1,.21f,8);
  p.reliefBox(s*.73f,1.42f,.14f,1.9f,.12f,.68f);
  p.plate(s*.73f-.026f,.6f,.052f,1.7f,5,1,.14f);
 }
 p.reliefBox(0,3.48f,2.46f,.19f,.2f,.34f);
 p.reliefBox(0,.27f,2.2f,.51f,.20f,.30f);
 p.plate(-.96f,.32f,1.92f,.10f,6,1,.223f);
 p.plate(-.58f,.52f,1.16f,.12f,5,1,.21f);
 p.disk({0,2.72f},.67f,7,1,.08f,24);
 p.disk({0,2.72f},.61f,8,.59f,.09f,24);
 p.disk({0,2.72f},.49f,7,1,.10f,24);
}
// Recessed drive wheels flank the lift. The opposite gears share a pitch
// point and turn at the inverse tooth ratio.
static void driveWheel(Mesh& m,vec3 c,float radius,int teeth,float angle){
 for(int i=0;i<teeth;i++){
  float a=angle+2*Pi*i/teeth;
  vec3 axis(cosf(a),0,sinf(a)),side(-axis.z,0,axis.x);
  vec3 root=c+axis*(radius-.072f),tip=c+axis*(radius+.056f);
  quad(m,root-side*.067f,root+side*.067f,tip+side*.045f,tip-side*.045f,1,7);
  if(i%(teeth/4)==0){
   vec3 end=c+axis*(radius-.10f);
   quad(m,c-side*.040f,c+side*.040f,end+side*.040f,end-side*.040f,1,7);
   vec3 bolt=c+axis*(radius-.16f)+vec3(0,.004f,0);
   quad(m,bolt-axis*.038f-side*.038f,bolt-axis*.038f+side*.038f,
        bolt+axis*.038f+side*.038f,bolt+axis*.038f-side*.038f,1,i==0?6:5);
  }
 }
}
static void bakeCastingRuns(Mesh& m){
 castingRuns.clear();
 if(!foundryWorks()||debt.active)return;
 for(float side:{-1.f,1.f}){
  for(int j:{0,1}){
   float radius=j?.40f:.60f;
   vec3 c(side*1.27f,.019f,float(j)-.51f);
   ring(m,c,.015f,radius+.12f,0,2*Pi,.64f,8);
   ring(m,c+vec3(0,.005f,0),radius-.21f,.16f,0,2*Pi,1,7);
   ring(m,c+vec3(0,.024f,0),.02f,.093f,0,2*Pi,1,6);
  }
 }
 for(auto& room:dungeon.rooms){
  using Role=Dungeon::Role;
  if(room.role!=Role::Entrance&&room.role!=Role::Combat&&room.role!=Role::Arena&&room.role!=Role::Junction)continue;
  for(float s:{-1.f,1.f}){
   if(s<0&&room.role==Role::Combat)continue; // landmark bench
   vec3 c(Dungeon::center(room.center.x),.021f,0);
   bool fits=false;
   for(float lane:{2*Dungeon::tile,3*Dungeon::tile,1.72f}){
    if(room.role!=Role::Entrance&&lane!=1.72f)continue;
    c.z=Dungeon::center(room.center.z)+s*lane;
    fits=true;
    for(int i=-3;i<=3;++i)if(!dungeon.fits(c.x+.7f*i,c.z,.37f))fits=false;
    if(fits)break;
   }
   for(auto plate:hotPlates())if(route==Route::Foundry&&fabsf(plate.center.x-c.x)<3.42f&&fabsf(plate.center.y-c.z)<1.32f)fits=false;
   if(!fits)continue;
   castingRuns.push_back({c,s});
   if(room.role==Role::Entrance&&s<0){
    float len=-c.z-1.49f;
    for(float side:{-1.f,1.f})for(float rail:{-.14f,.14f})
     box(m,{side*1.27f+rail,.019f,-1.16f-len*.5f},{.08f,.02f,len},.23f,8);
   }
   box(m,c,{4.9f,.012f,.63f},.16f,8);
   for(float edge:{-1.f,1.f}){
    box(m,c+vec3(0,.015f,edge*.31f),{4.9f,.025f,.055f},.52f,8);
    box(m,c+vec3(edge*2.31f,.054f,0),{.32f,.11f,.68f},.32f,8);
   }
   for(int i=-8;i<=8;i++)
    box(m,c+vec3(i*.25f,.016f,0),{.079f,.018f,.53f},.64f,8);
  }
 }
}
static void soundFoundry(float previous){
 if(!foundryWorks()||consequences.power==PowerMode::Cut||accessibilityMode||previous>=g.clock||drawnGeneration!=dungeon.generation)return;
 float nearest=5.5f;
 for(auto& machine:forgeBays){
  if(floorf(factoryTime(previous)*.5f+machine.phase)==floorf(factoryTime(g.clock)*.5f+machine.phase))continue;
  vec2 gap=cameraRook()-machine.wall.center;
  if(glm::dot(gap,machine.wall.inward)>0)nearest=std::min(nearest,glm::length(gap));
 }
 if(nearest<5.5f)playClip(GateSlam,.32f*(1.f-nearest/5.5f));
}
static void drawFoundry(Mesh& m,const ViewVolume& view,vec3 eye){
 if(!foundryWorks()||debt.active||inPractice())return;
 const float time=accessibilityMode?0.f:factoryTime(g.clock);
 if(view.containsSphere({0,0,0},2.4f))for(float side:{-1.f,1.f}){
  float turn=side*time*Pi*.5f;
  driveWheel(m,{side*1.27f,.032f,-.51f},.60f,12,turn);
  driveWheel(m,{side*1.27f,.032f,.49f},.40f,8,Pi/8-1.5f*turn);
 }
 for(auto& run:castingRuns){
  if(!view.containsSphere(run.center,2.5f))continue;
  // Feed hot billets through the rollers in short steps between strokes.
  float feed=floorf(time)+smooth(.17f,.83f,time-floorf(time));
  for(int j=0;j<5;++j){
   float x=(fmodf(feed*.94f+j*.94f,4.7f)-2.35f)*run.direction;
   float half=std::min(.28f,2.35f-fabsf(x));
   if(half<.01f)continue;
   vec3 p=run.center+vec3(x,.049f,0);
   box(m,p,{2*half,.036f,.34f},1,6);
   box(m,p+vec3(0,.021f,-.08f),{half*1.6f,.004f,.045f},1,5);
  }
 }
 for(auto& machine:forgeBays){
  FloorRelief p(m,machine.wall);
  if(glm::dot(eye-p.origin,p.normal)<.22f||!view.containsSphere(p.origin+vec3(0,1.75f,0),2.25f))continue;
  float cycle=fmodf(time*.5f+machine.phase,1.f);
  float angle=2*Pi*cycle-Pi*.5f;
  vec2 hub(0,2.72f),pin=hub+.39f*vec2(cosf(angle),sinf(angle));
  // Constrain the ram to its rails and keep the connecting rod a fixed length.
  float y=pin.y-sqrtf(1.38f*1.38f-pin.x*pin.x);
  for(int i=0;i<6;i++){
   float a=angle+i*Pi/3;
   vec2 rim=vec2(cosf(a),sinf(a));
   p.stroke(hub,hub+rim*.55f,.11f,8,.75f,.126f);
   p.disk(hub+rim*.55f,.045f,i==0?6:7,1,.133f,7);
  }
  p.disk(hub,.17f,6,1,.14f);
  p.stroke(pin,{0,y},.145f,8,.85f,.152f);
  p.disk(pin,.11f,6,1,.159f);
  p.plate(-.88f,y-.14f,1.76f,.28f,8,.56f,.175f);
  for(int i=-3;i<=3;i++)p.stroke({i*.22f-.06f,y-.11f},{i*.22f+.06f,y+.11f},.10f,7,1,.187f);
  p.disk({0,y},.09f,5,1,.195f);
  p.plate(-.48f,y-.27f,.96f,.13f,5,1,.184f);
  p.plate(-.43f,.645f,.86f,std::min(.18f,y-.92f),6,1,.181f);
  if(!accessibilityMode&&consequences.power!=PowerMode::Cut&&cycle<.21f)for(int i=0;i<8;i++){
   float t=cycle/.21f,s=i%2?1.f:-1.f;
   vec2 a(s*(.29f+t*(.49f+i*.052f)),.68f+t*(.6f+(i%3)*.51f)-1.21f*t*t);
   p.stroke(a,a+vec2(.073f*s,.09f-.18f*t),.042f*(1-t),6,1,.222f);
  }
 }
}
