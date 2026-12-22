#pragma once

namespace spillway {
static void drawBank(Mesh& mesh,const Bank& b){
 const float w=b.width*.5f;
 auto point=[&](float x,float z,float lift=0.f){
  return vec3(b.center+x,b.height(b.center+x,z)+lift,-z);
 };
 auto strip=[&](float x,float x2,float z,float z2,float lift,float value,int ink){
  quad(mesh,point(x,z,lift),point(x2,z,lift),point(x2,z2,lift),point(x,z2,lift),value,ink);
 };
 for(int half=0;half<2;half++){
  const float a=half?b.lip():b.start,end=half?b.end:b.lip();
  if(end<=a)continue;
  for(int i=0;i<8;i++){
   const float x=-w+i*w*.25f;
   strip(x,x+w*.25f,a,end,0,.83f+.043f*(i%2)-.033f*std::abs(i-4),8);
   strip(x,x+.022f,a,end,.016f,.43f,8);
  }
  for(int sign:{-1,1}){
   const float x=w*sign;
   strip(x,x-sign*.28f,a,end,.032f,1,sign*b.slope>0?6:7);
   strip(x-sign*.41f,x-sign*.48f,a,end,.032f,1,7);
   quad(mesh,point(x,a),point(x,end),point(x,end,-.64f),point(x,a,-.64f),.31f,8);
   for(float z=a;z<end-.3f;z+=1.55f)
    strip(x-sign*.07f,x-sign*.23f,z,z+.26f,.05f,1,5);
  }
 }
 quad(mesh,point(-w,b.start),point(w,b.start),point(w,b.start,-.64f),point(-w,b.start,-.64f),.26f,8);
 if(b.slope!=0){
  // The stripes run up the bank, giving a slope and a scale cue in flight.
  float sign=b.slope<0?-1.f:1.f;
  for(float z=b.start+2;z<b.lip()-1;z+=4.2f){
   for(int i:{-1,1}){
    float x=(i*2.52f-.35f)*sign;
    for(int dir:{-1,1}){
     auto p=point(x+.78f*sign,z,.04f),q=point(x,z+dir*.84f,.04f);
     vec3 dx(-.31f*sign,-.31f*sign*b.slope,0);
     quad(mesh,p,q,q+dx,p+dx,1,6);
    }
   }
   strip(-w+.56f,w-.56f,z+1.62f,z+1.65f,.03f,.25f,8);
  }
  for(int i=0;i<12;++i){
   float x=-w+.54f+i*(b.width-1.08f)/12.f;
   strip(x,x+(b.width-1.08f)/12.f,b.end-.6f,b.end,.05f,1,i%2?7:6);
  }
 }else{
  for(int i=0;i<20;++i)for(int j=0;j<3;++j)
   strip(-7+i*.7f,-7+(i+1)*.7f,193+j*.7f,193+(j+1)*.7f,.06f,1,(i+j)%2?7:5);
  for(int sign:{-1,1})box(mesh,point(sign*6.8f,194,3.8f),{.47f,7.6f,.46f},1,6);
  box(mesh,point(0,194,7.55f),{14,.49f,.5f},1,6);
 }
}
static void course(Mesh& m,vec3 eye){
 // A suspended aqueduct above the city. Stagger the towers so that distant
 // spans are still visible between the trusses when looking downhill.
 const auto& circle=unitCircle(36);
 const vec3 sun(25,eye.y-10,eye.z-86);
 for(int i=0;i<36;++i){
  auto pt=[&](int j){return sun+vec3(circle[j].x,circle[j].y,0)*7.5f;};
  tri(m,sun,pt(i),pt(i+1),1,6);
 }
 for(int j=0;j<2;++j)for(int i=0;i<34;++i){
  float s=8.f*i;
  if(s< -eye.z-3||s> -eye.z+100)continue;
  float x=(j?1:-1)*(17+20*hash(i+219*j));
  vec3 top(x,8-.245f*s-26*hash(i+41*j),-s);
  box(m,top-vec3(0,23,0),{7,46,6},.77f,8);
  box(m,top,{7.4f,.42f,6.4f},.28f,8);
  for(int k=0;k<6;++k)box(m,top-vec3(0,1.8f+k*2.1f,0),{7.04f,.46f,6.08f},.4f,8);
  if(i%3==0)tube(m,top,top+vec3(0,5,0),.24f,.08f,6,1,6);
 }
 for(int i=0;i<=finish;++i){
  const auto& b=banks[i];
  if(b.end< -eye.z||b.start> -eye.z+94.f)continue;
  drawBank(m,b);
  const float s=b.start+3;
  const vec3 base(0,b.height(b.center,s)-7,-s);
  for(int side:{-1,1}){
   const vec3 pillar=base+vec3(side*10,0,0);
   box(m,pillar-vec3(0,12,0),{1.28f,48,1.35f},.54f,8);
   box(m,pillar+vec3(0,6,.68f),{.36f,11,.05f},1,6);
   box(m,pillar+vec3(0,12,0),{1.54f,.66f,1.54f},1,7);
   tube(m,pillar,base+vec3(side*3,-4,0),.32f,.32f,6,.66f,8);
  }
  box(m,base,{21,1.28f,1.42f},.42f,8);
  box(m,base+vec3(0,.22f,.73f),{20,.32f,.035f},1,6);
  tube(m,base,vec3(b.center,b.height(b.center,s)-.10f,-s),.42f,.42f,8,.61f,8);
 }
}
static void scene(const Run& race){
 const vec3 foot(race.pos.x,race.pos.y,-race.pos.z);
 float aspect=float(fw)/fh;
 float zoom=std::clamp(1.35f/aspect,1.f,1.7f);
 const vec3 eye=foot+vec3(0,3.75f,6.9f)*zoom;
 const vec3 target=foot+vec3(.19f*race.velocity.x,-.74f,-6.2f);
 const auto vp=glm::perspective(glm::radians(61.f+cameraFov.offset),aspect,.12f,151.f)*glm::lookAt(eye,target,vec3(0,1,0));
 spriteRight=glm::normalize(vec3(vp[0][0],vp[1][0],vp[2][0]));
 Mesh& m=actorsMesh;m.clear();actorSprites.clear();
 course(m,eye);
 if(race.bank>=0){
  const auto& b=banks[race.bank];
  auto& steps=unitCircle(18);
  for(int i=0;i<18;++i){
   auto p=[&](int j){float x=race.pos.x+.47f*steps[j].x,s=race.pos.z+.48f*steps[j].y;
    return vec3(x,b.height(x,s)+.09f,-s);};
   tri(m,foot+vec3(0,.09f,0),p(i),p(i+1),.54f,69);
  }
  if(race.started&&!race.won&&!accessibilityMode)for(int i=0;i<11;++i){
   float t=std::fmod(race.clock*3.2f+hash(i+500),1.f);
   float x=race.pos.x+(hash(i+200)-.5f)*t,s=race.pos.z-t*3.2f;
   vec3 at(x,b.height(x,s)+.12f+.78f*t*(1-t),-s);
   tri(m,at,at+vec3(.055f,0,0),at+vec3(0,.11f,.43f)*(1-t),1,i%3?6:7);
  }
 }
 const vec3 body=foot+vec3(0,race.bank==finish?.04f:.22f,0);
 piece(actorSprites,body,eye,Pi-.72f-race.velocity.x*.045f,roleData(PieceRole::Knight).actor,
       PieceSize::Rook,accessibilityMode?0:.32f*race.tilt,runRookMaterial(equippedRook()));
 if(!race.won){
  // The lens-side offset keeps even the low arc clear of the uphill plane.
  KnightHop trick;trick.spin=race.spin;trick.settle=.18f;
  drawFlourish(m,body+vec3(0,.38f+.45f*race.tilt,.35f),eye,trick);
 }
 glEnable(GL_DEPTH_TEST);
 if(equippedTheme()!=ClassicTheme)setThemeEye(eye);
 useFlatInk(vp);drawMesh(1,m);
 glUseProgram(prog);glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));
 glUniform3fv(uEye,1,glm::value_ptr(eye));drawMesh(4,actorSprites);
 glDisable(GL_DEPTH_TEST);
 char text[64];
 rect(9,8,105,24,black);rect(9,8,3,24,red);
 label(16,12,"SPILLWAY",.96f,paper);
 snprintf(text,sizeof text,"%02d / 06    %05.2f S",std::min(finish,race.checkpoint+1),race.clock);
 fitLabel(16,23,93,text,.72f,paper);
 if(!race.won)button(0,uw-55,8,44,"EXIT");
 const float w=uw-18;
 rect(9,38,w,2,black);
 rect(9,38,w*std::min(1.f,race.pos.z/194.f),2,red);
 for(const auto& b:banks)rect(9+w*b.start/194.f,36,1.5f,6,black);
 if(race.flash>0&&!accessibilityMode){
  const float x=9+w*banks[race.checkpoint].start/194.f;
  const float h=6+race.flash*20;
  rect(x-1,38-h*.5f,3,h,red);
 }
 if(race.won){
  rect(uw*.5f-82,uh*.45f-20,164,45,black);
  fitLabel(uw*.5f-73,uh*.45f-13,race.reward?96:146,"CHANNEL CLEAR",1.58f,paper);
  if(race.reward){
   snprintf(text,sizeof text,"+%d ZŁ",race.reward);
   rect(uw*.5f+28,uh*.45f-16,50,16,red);
   fitLabel(uw*.5f+32,uh*.45f-13,42,text,1.10f,paper);
  }
  snprintf(text,sizeof text,"%.2f S    /    %d %s",race.clock,race.falls,race.falls==1?"FALL":"FALLS");
  fitLabel(uw*.5f-73,uh*.45f+6,146,text,.97f,paper);
  button(1,uw*.5f-82,uh*.45f+31,77,"RETRY");
  button(0,uw*.5f+3,uh*.45f+31,77,"RETURN",true);
 }else{
  const int next=race.guide();
  if(race.showHints()){
   const bool left=banks[next].slope<0;
   const char* dir=touch?(left?"HOLD LEFT":"HOLD RIGHT"):(left?"A   /   LEFT":"D   /   RIGHT");
   rect(uw*.5f-46,uh-38,92,16,black);
   rect(uw*.5f+(left?-46:42),uh-38,4,16,red);
   fitLabel(uw*.5f-36,uh-34,72,dir,.92f,paper);
  }
  snprintf(text,sizeof text,"%02d M/S",int(glm::length(race.velocity)));
  rect(9,uh-24,56,15,black);fitLabel(14,uh-20,46,text,.90f,paper);
  button(1,uw-62,uh-35,51,"RETRY");
  if(!race.started&&race.showHints()){
   const char* hint=race.falls?"MISSED / RESUME FROM GATE":"LEAN INTO THE HIGH SIDE";
   rect(uw*.5f-78,uh-60,156,16,black);fitLabel(uw*.5f-72,uh-56,144,hint,.92f,paper);
  }
 }
}
}
