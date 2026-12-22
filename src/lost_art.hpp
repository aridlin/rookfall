#pragma once

// The CRT shows the final seconds of the previous fight. The dark dot is
// the closest attacker, the accent dot is the recorded player.
static void drawLostTape(Mesh& m,const ViewVolume& view){
 if(boothOpen()){
  const vec3 desk(boothCenter.x,0,boothCenter.y-1.42f);
  if(view.containsSphere(desk,3.8f)){
   auto block=[&](vec3 at,vec3 size,float tint,int ink=8){box(m,desk+at,size,tint,ink);};
   block({0,.43f,0},{3.92f,.86f,1.08f},.23f);
   block({0,.91f,0},{4.14f,.12f,1.2f},.74f);
   for(int i=-1;i<=1;i++)for(int j=0;j<2;j++){
    const vec3 monitor(i*1.35f,1.48f+j*.97f,-.1f);
    block(monitor,{1.32f,.92f,.76f},.31f);
    block(monitor+vec3(0,0,.39f),{1.18f,.76f,.04f},.90f);
    for(int row=0;row<6;row++)
     block(monitor+vec3(0,-.31f+row*.12f,.425f),{1.1f,.019f,.012f},.34f);
    block(monitor+vec3(.48f,.30f,.44f),{.10f,.075f,.02f},1,night.transmitted?6:7);
    if(!i&&!j){
     block(monitor+vec3(0,-.05f,.45f),{.26f,.37f,.03f},.1f);
     for(float side:{-.09f,.09f})block(monitor+vec3(side,.15f,.46f),{.056f,.13f,.032f},.1f);
    }else{
     for(int k=0;k<4;k++)block(monitor+vec3(-.25f+(k%2)*.5f,-.17f+(k/2)*.34f,.45f),{.38f,.19f,.03f},.42f);
    }
   }
   for(int k=0;k<12;k++)block({-1.65f+.30f*k,.65f,.56f},{.16f,.24f,.02f},.95f,k==11&&!night.transmitted?6:8);
   for(int sign:{-1,1}){
    block({sign*2.7f,1.23f,-.66f},{.78f,2.46f,1.f},.29f);
    for(int k=0;k<7;k++)block({sign*2.7f,.28f+k*.31f,-.12f},{.70f,.20f,.1f},.63f);
    block({sign*2.7f,.025f,1.4f},{.06f,.025f,2.98f},1,6);
   }
   ring(m,desk+vec3(0,.026f,1.42f),.88f,.055f,0,2*Pi,1,6);
  }
 }
 for(auto& site:landmarks)if(site.kind==LostRecording){
  vec3 center(site.center.x-.11f,1.4f,site.center.y-.79f);
  if(!view.containsSphere(center,1.f)||night.played)continue;
  const auto& lost=night.tape;
  box(m,center,{1.27f,.85f,.02f},.84f,8);
  for(int j=-3;j<=3;j++)box(m,center+vec3(0,j*.11f,.014f),{1.22f,.01f,.01f},.54f,8);
  box(m,center+vec3(-.53f,.31f,.03f),{.095f,.095f,.02f},1,6);
  if(!lost.frames)continue;
  int i=accessibilityMode?lost.frames-1:std::min(int(lost.frames)-1,int(g.clock*10)%(lost.frames+6));
  const auto s=lost.trace[i];
  auto dot=[&](int x,int y,float size,float z,int ink){
   box(m,center+vec3(x*.0041f,-y*.0025f,z),{size,size,.01f},1,ink);
  };
  if(i)for(int j=std::max(0,i-5);j<i;j++)dot(lost.trace[j].x,lost.trace[j].z,.028f,.03f,7);
  dot(s.attackerX,s.attackerZ,.09f,.04f,7);
  dot(s.x,s.z,i+1==lost.frames?.155f:.09f,.06f,6);
 }
}
static void drawLostFighter(Mesh& m,const Unit& u,vec3 base,vec3 eye,bool ally=false){
 auto& lost=night.tape;
 auto role=PieceRole(lost.role);
 const auto center=base+vec3(0,u.y,0);
 contact(m,base,.43f);
 piece(actorSprites,center,eye,u.heading,playerActor(role,rookActor(lost.skin)),
       PieceSize::Rook,0,runRookMaterial(lost.skin),fractureStage(u.hp,u.maxHp));
 const vec3 side=pieceView(center,eye).right;
 const vec3 top=center+vec3(0,1.78f,0);
 if(ally){
  for(float s:{-1.f,1.f})tube(m,top+side*s*.21f,top-vec3(0,.14f,0),.052f,.052f,5,1,6);
 }else{
 tube(m,top-side*.5f,top+side*.5f,.052f,.052f,5,1,7);
 if(u.hp>.001f)tube(m,top-side*.5f,top+side*(u.hp/u.maxHp-.5f),.059f,.059f,5,1,6);
 }
 for(int j=0;j<3;j++){
  float a=j*2*Pi/3+(accessibilityMode?0:g.clock);
  ring(m,base+vec3(0,.026f,0),.61f,.061f,a,a+1.6f,1,6);
 }
 const int slot=night.weapon;
 const int finish=lost.finish[slot]<weaponSkinCount(slot)?lost.finish[slot]:0;
 Mesh model;
 switch(slot){
  case Hammer:hammerTool(model,mat4(1),finish);break;
  case Chair:chair(model,mat4(1),finish);break;
  case Cards:model=makeCardModel(false,finish);break;
  case SpoolSlot:model=makeSpoolModel(finish);break;
  case RivetSlot:drawRivetTool(model,{0,0,0},{1,0,0},finish);break;
  case BombSlot:drawBombBody(model,{0,0,0},finish);break;
  case ArcSlot:drawArcTool(model,{0,0,0},{1,0,0},finish);break;
 }
 vec3 lo(1e6f),hi(-1e6f);
 for(auto& v:model){lo=glm::min(lo,v.p);hi=glm::max(hi,v.p);}
 const float swing=accessibilityMode?0:ally?-consequences.flash*5:u.burst>0?-u.burst*5:std::min(.75f,u.wind*2);
 auto pose=glm::rotate(mat4(1),swing+.28f,glm::normalize(eye-center));
 const vec3 grip=center+side*.63f+vec3(0,.67f+swing*.32f,0);
 for(auto v:model){
  v.p=grip+vec3(pose*glm::vec4(v.p-(lo+hi)*.5f,0))*(1.12f/std::max(.01f,glm::length(hi-lo)));
  m.push_back(v);
 }
 if(ally){
  const auto& a=consequences;
  if(a.flash>0){
   const vec3 tip(a.hit.x,.51f,a.hit.y);
   if(recordingCircle())ring(m,tip-vec3(0,.45f,0),.63f-a.flash*2,.22f*a.flash,0,2*Pi,1,6);
   else tube(m,grip,tip,a.flash*.22f,.002f,5,1,6);
  }
  return;
 }
 if(u.wind<=0&&u.burst<=0)return;
 const int ink=u.wind>0?6:7;
 if(recordingCircle()){
  ring(m,{u.ax,.05f,u.az},recordingRadius(),.083f,0,2*Pi,1,ink);
  ring(m,{u.ax,.05f,u.az},recordingRadius()*(1-std::min(.97f,u.wind)),.038f,0,2*Pi,1,ink);
 }else recordingLanes(u,[&](vec2 end){
  vec2 dir=end-vec2(u.x,u.z);
  vec3 across=vec3(-dir.y,0,dir.x)*(recordingRadius()/std::max(.001f,glm::length(dir)));
  for(float sign:{-1.f,1.f}){
   const auto offset=across*sign+vec3(0,.055f,0);
   tube(m,base+offset,vec3(end.x,0,end.y)+offset,.036f,.036f,5,1,ink);
  }
  if(u.burst>0)tube(m,center+vec3(0,.65f,0),{end.x,.4f,end.y},.05f,.04f,6,1,6);
 });
}
