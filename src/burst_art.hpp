#pragma once

// Ground-plane marks stay legible in the ceiling view. No new entities are
// spawned: each mark replaces the sparks in one slot of the existing ring.
static bool drawImpactMark(Mesh& mesh,const WorldBurst& burst,float time){
 const auto kind=burst.kind;
 if(kind<BurstKind::Ram&&kind!=BurstKind::Repair&&kind!=BurstKind::Royal)return false;
 const vec2 bias=burst.bias;
 const float len2=glm::dot(bias,bias);
 const vec2 axis=len2>.0001f?bias*(1.f/std::sqrt(len2)):vec2(0,-1);
 const vec3 along(axis.x,0,axis.y),side(axis.y,0,-axis.x);
 const float beat=accessibilityMode?.55f:time*(2-time);
 const float width=accessibilityMode?.055f:.074f-.045f*time;
 const vec3 center(burst.point.x,.075f,burst.point.z);
 auto point=[&](float x,float y){return center+side*x+along*y;};
 auto line=[&](vec3 a,vec3 b,float w,int ink){
  const vec3 d=b-a;
  const float length=std::sqrt(d.x*d.x+d.z*d.z);
  if(length<.001f)return;
  const vec3 edge=vec3(d.z,0,-d.x)*(w/length);
  quad(mesh,a-edge,a+edge,b+edge,b-edge,1,ink);
 };
 const float r=.36f+.54f*beat;
 switch(kind){
 case BurstKind::Ram:
 case BurstKind::Fold:
 case BurstKind::Fork:{
  for(float sign:{-1.f,1.f}){
   if(kind==BurstKind::Ram){
    line(point(sign*.25f,-r),point(sign*.25f,.31f),width,6);
    line(point(sign*.47f,.17f),point(0,.61f),width,7);
   }else if(kind==BurstKind::Fold){
    line(point(sign*r,-.50f),point(sign*.19f,.04f),width,6);
    line(point(sign*.19f,.04f),point(sign*r,.26f),width,7);
   }else line(point(0,-.08f),point(sign*r,.78f),width,6);
  }
  if(kind==BurstKind::Fork)line(point(0,-.55f),point(0,-.08f),width,7);
  break;
 }
 case BurstKind::Staple:
  for(float sign:{-1.f,1.f})line(point(sign*.34f,.39f),point(sign*.34f,-.41f),width,7);
  line(point(-.34f,.39f),point(.34f,.39f),width*1.6f,6);
  break;
 case BurstKind::ShortCircuit:
  line(point(-r,-.32f),point(-.05f,.24f),width,6);
  line(point(-.05f,.24f),point(.02f,-.10f),width,7);
  line(point(.02f,-.10f),point(r,.38f),width,6);
  break;
 case BurstKind::Snare:
 case BurstKind::Bellows:{
  const auto& circle=unitCircle(4);
  const float outside=kind==BurstKind::Bellows?2.45f:1.04f;
  for(int i=0;i<4;i++){
   vec3 dir(circle[i].x,0,circle[i].y),across(dir.z,0,-dir.x);
   const vec3 tip=center+dir*(outside*(.85f-.56f*beat));
   line(tip,tip+dir*.32f+across*.16f,width,6);
   line(tip,tip+dir*.32f-across*.16f,width,6);
  }
  break;
 }
 case BurstKind::Guard:
 case BurstKind::Seal:{
  for(float sign:{-1.f,1.f}){
   const float span=kind==BurstKind::Guard?.68f:.33f;
   line(point(sign*span,0),point(0,r),width,6);
   line(point(sign*span,0),point(0,-r),width,7);
  }
  break;
 }
 case BurstKind::Repair:
  // Keep the pickup symbol outside the rook's base.
  for(float sign:{-1.f,1.f}){
   const float x=sign*(.62f+.14f*beat);
   line(point(x-.13f,0),point(x+.13f,0),width,6);
   line(point(x,-.14f),point(x,.14f),width,6);
  }
  break;
 case BurstKind::CrownBreak:
 case BurstKind::Royal:{
  const auto& circle=unitCircle(6);
  for(int i=0;i<6;i++){
   const vec3 d(circle[i].x,0,circle[i].y),cross(d.z,0,-d.x);
   vec3 root=center+d*(kind==BurstKind::CrownBreak?.5f+beat:r);
   tri(mesh,root+cross*.13f,root-cross*.13f,root+d*.30f+vec3(0,.14f,0),1,i%2?7:6);
  }
  break;
 }
 default:break;
 }
 return true;
}
static void drawImpactDust(Mesh& mesh,const WorldBurst& burst,float strength,float time,vec3 eye,int& budget){
 const float fade=1.f-time,spread=1.f-fade*fade*fade;
 const float peak=smooth(0.f,.23f,time)*(1.f-smooth(.22f,1.f,time));
 const float opacity=smooth(0.f,.055f,time)*(1.f-smooth(.22f,1.f,time));
 if(opacity<.055f)return;
 constexpr int sides=10;
 const auto& circle=unitCircle(sides);
 const auto& directions=unitCircle(16);
 const int puffs=2+int(strength*2);
 const vec2 root(burst.point.x,burst.point.z);
 const vec3 right=glm::normalize(vec3(spriteRight.x,0,spriteRight.z));
 for(int i=0;i<puffs&&budget>0;++i){
  const int seed=int(burst.seed%997)*293+i*19;
  const auto direction=directions[(int(burst.seed%16)+i*16/puffs)%16];
  const float size=.78f+.45f*hash(seed);
  const vec2 offset=vec2(direction.x,direction.y)*(.11f+strength*.73f*spread*size)
                    +burst.bias*(.22f*spread);
  const vec2 at=root+offset;
  if(!dungeon.clear(root.x,root.y,at.x,at.y,.045f))continue;
  const float radius=size*(.10f+strength*(.12f+.17f*spread));
  const vec3 center(at.x,.07f+radius*.4f+(.13f+.19f*strength)*peak*size,at.y);
  const vec3 up=glm::normalize(glm::cross(right,eye-center));
  std::array<vec3,sides> outline;
  for(int j=0;j<sides;++j){
   const float lobe=.78f+.29f*hash(seed+j+5);
   outline[j]=radius*lobe*(right*circle[j].x+up*(circle[j].y*(.69f-.22f*time)));
   outline[j].y=std::clamp(outline[j].y,.03f-center.y,.82f-center.y);
  }
  const float ink=opacity*(.33f+.30f*hash(seed+16));
  if(ink<.045f)continue;
  --budget;
  for(int j=0;j<sides;++j){
   const vec3 a=outline[j],b=outline[(j+1)%sides];
   const vec3 innerA=center+a*.71f,innerB=center+b*.71f;
   tri(mesh,center,innerA,innerB,ink,10);
   quad(mesh,innerA,center+a,center+b,innerB,ink*.43f,10);
  }
 }
}
static void drawWorldBursts(Mesh& mesh,const ViewVolume& view,vec3 eye){
 const auto& circle=unitCircle(14);
 // Keep simultaneous crowd hits from covering the silhouettes. Marks carry
 // gameplay information and always draw. Spend the spark budget newest first.
 int chipBudget=accessibilityMode?0:22;
 int sparkBudget=accessibilityMode?18:72;
 int dustBudget=accessibilityMode?0:16;
 for(unsigned offset=0;offset<worldBursts.size();++offset){
  const auto& burst=worldBursts[(nextWorldBurst+worldBursts.size()-1-offset)%worldBursts.size()];
  const auto& style=burstStyles[int(burst.kind)];
  const float dustLife=dustLifetime(style);
  if(burst.age>=std::max(style.lifetime,dustLife)||!view.containsSphere(burst.point,2.4f))continue;
  if(dustBudget&&burst.age<dustLife)drawImpactDust(mesh,burst,style.dust,burst.age/dustLife,eye,dustBudget);
  if(chipBudget&&burst.age<dustLife&&(burst.kind==BurstKind::Heavy||burst.kind==BurstKind::Check||burst.kind==BurstKind::Shatter)){
   int n=std::min(chipBudget,burst.kind==BurstKind::Heavy?7:4);
   chipBudget-=n;
   float t=burst.age/dustLife;
   vec3 thrust(burst.bias.x,0,burst.bias.y);
   thrust/=std::max(1.f,glm::length(thrust));
   for(int j=0;j<n;j++){
    int key=int(burst.seed%21713)*67+j;
    auto angle=circle[(j*5+burst.seed)%14];
    vec3 travel=vec3(angle.x,0,angle.y)*(.63f+.57f*hash(key))+thrust*.47f;
    float size=(.059f+.075f*hash(key+12))*(1-smooth(.62f,1,t));
    architecture::chip(mesh,burst.point,travel,t*1.04f,size,key,false);
   }
  }
  if(burst.age>=style.lifetime)continue;
  const float time=burst.age/style.lifetime,fade=1.f-time;
  const float travel=1.f-fade*fade;
  if(burst.kind==BurstKind::PassSlash){
   const auto face=pieceView(burst.point,eye);
   const vec3 center=burst.point+glm::normalize(eye-burst.point)*.46f;
   const vec3 blade=(face.right*.92f+face.up*.48f)*(accessibilityMode?.8f:.74f+.3f*travel);
   const vec3 edge=face.up*(.12f*fade);
   tri(mesh,center-blade,center+edge,center+blade,1,6);
   tri(mesh,center-blade,center-edge*.58f,center+blade,1,7);
   continue;
  }
  if(drawImpactMark(mesh,burst,time))continue;
  // Spend some of the first sparks on a directional contact mark. Shape it
  // in the view plane so even a hit straight into the camera has a profile.
  int raysAvailable=style.rays;
  if(!accessibilityMode&&sparkBudget>=6&&burst.age<.112f&&
     (burst.kind==BurstKind::Steel||burst.kind==BurstKind::Heavy||burst.kind==BurstKind::Shatter)&&
     (burst.weapon==Cards||burst.weapon==RivetSlot||burst.weapon==Chair||burst.weapon==SpoolSlot)){
   const auto face=pieceView(burst.point,eye);
   const float k=burst.age/.112f;
   const float side=glm::dot(face.right,vec3(burst.bias.x,0,burst.bias.y))<0?-1.f:1.f;
   const vec3 right=face.right*side,up=face.up,delta=eye-burst.point;
   const vec3 hit=burst.point+delta*(.49f/std::max(.6f,glm::length(delta)));
   auto cut=[&](vec3 at,vec3 blade,vec3 edge){
    blade*=1-.56f*k;edge*=(1-k)*(1-k);
    tri(mesh,at-blade,at+edge,at+blade,1,6);
    tri(mesh,at-blade,at-edge,at+blade,1,7);
   };
   if(burst.weapon==Cards){
    vec3 along=right*.49f+up*.35f,edge=up*.064f-right*.046f;
    cut(hit+along*k,along,edge);
    cut(hit+along*(k-.19f)+edge*2.f,along*.64f,edge*.51f);
   }else if(burst.weapon==RivetSlot){
    vec3 tip=hit+right*(.16f+.64f*k);
    cut(tip,right*.5f,up*.1f);cut(tip,up*.30f,right*.07f);
   }else{
    // A wide, flat clap from the chair or a small rebound from the reel.
    float spread=burst.weapon==Chair?.42f:.27f;
    for(float s:{-1.f,1.f}){
     vec3 axis=right+s*up*.67f;
     cut(hit+axis*(.12f+spread*k),axis*spread,(up-right*(.67f*s))*(spread*.23f));
    }
   }
   sparkBudget-=4;
   raysAvailable=std::max(3,style.rays-4);
  }
  const int rays=std::min(sparkBudget,accessibilityMode?std::min(raysAvailable,3):raysAvailable);
  if(rays<3)continue;
  sparkBudget-=rays;
  int phase=int(burst.seed%14);
  for(int i=0;i<rays;i++){
   const auto& angle=circle[(i*14/rays+phase)%14];
   const float size=.64f+.53f*hash(int(burst.seed%104729)*19+i);
   vec3 radial(angle.x,0,angle.y),side(-angle.y,0,angle.x);
   const float raise=(.35f+.5f*size)*travel-.72f*time*time;
   vec3 head=burst.point+((radial+vec3(burst.bias.x,0,burst.bias.y)*.25f)*(travel*style.travel*size));
   head.y=std::max(.05f,head.y+raise);
   vec3 tail=head-radial*(style.streak*size*(.35f+fade));
   tail.y=std::max(.04f,tail.y-.12f*fade);
   float width=.054f*fade+.012f;
   if(stainedTheme()&&burst.kind==BurstKind::Shatter){
    const int glass=52+int((burst.seed+2*i)%5);
    tri(mesh,head+vec3(0,.15f*fade,0),tail-side*width*1.65f,tail+side*width*1.24f,size,glass);
   }else tri(mesh,head,tail-side*width,tail+side*width,1,i%3==0?7:6);
  }
 }
}
