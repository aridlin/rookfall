#pragma once
// Included in architecture. Keep the world-space effects in the actor batch.
// The Bayer mask writes only occupied dots, so no transparent sorting pass.
static void veil(Mesh& m,vec3 a,vec3 b,vec3 c,vec3 d,float density,int material){
 auto put=[&](vec3 p,float x,float y){
  Vertex v(p,{density,float(material)});
  v.setSpriteCorner({x,y});m.push_back(v);
 };
 put(a,0,0);put(b,1,0);put(c,1,1);put(a,0,0);put(c,1,1);put(d,0,1);
}
static void daylight(const Bay& b,const Moving& part,float clock){
 if(part.size<.25f)return;
 const bool chapel=district==FloorTheme::Chapel;
 const float depth=part.daylightReach;
 const float width=std::min(part.size,.99f),shift=(.77f*b.right.x+.51f*b.right.z)*depth/(chapel?4.7f:4.15f);
 const int count=part.size>.75f?3:2;
 // The shaft lands in a second image of the casement on the floor.
 // Both are tied to the same mullions, even in a short section of wall.
 for(int i=0;i<count;++i){
  float x=part.size*((2.f*i+1)/count-1),a=.87f*width/count;
  if(fabsf(x)<.51f){
   if(part.broken)continue;
   if(chapel){
    const float h=part.size*.91f/count;
    quad(b.m,b.p(x-h,.83f,.04f),b.p(x,.58f,.04f),b.p(x+h,.83f,.04f),b.p(x,1.08f,.04f),.36f,i%3==0?6:8);
   }
  }
  if(depth<=0)continue;
  vec3 from=b.p(x,1.93f,.08f),to=b.p(x+shift,-.979f,depth);
  vec3 across=b.right*a;
  veil(b.m,from-across,from+across,to+across,to-across,chapel?.39f:.32f,67);
  const vec3 along=(b.normal*depth+b.right*shift)*.28f;
  // Project the shadow of each stone jamb into the brighter floor tiles.
  const vec3 border=b.right*(part.size/count);
  const vec3 jamb=b.right*(part.size/count-.047f);
  for(float sign:{-1.f,1.f}){
   vec3 e=to+border*sign,f=to+jamb*sign;
   quad(b.m,e,f,f-along*2.15f,e-along*2.15f,.29f,69);
  }
  quad(b.m,to-across-along,to+across-along,to+across-along*.92f,to-across-along*.92f,.26f,69);
  for(int j=0;j<2;j++){
   const vec3 p=to-along*float(j);
   const int tone=chapel&&(i+j)%3==1?39:67;
   veil(b.m,p-along*.92f-across,p-along*.92f+across,p+across,p-across,tone==39?.13f:.87f,tone);
  }
 }
 if(accessibilityMode||depth<=0)return;
 for(int i=0;i<8;i++){
  const float angle=part.phase+i*2.39f,drift=clock*.83f+angle;
  const float t=.48f+.41f*sinf(.42f*drift+angle);
  const vec3 p=b.p(shift*t+width*sinf(drift)*.96f,1.97f-2.83f*t+.11f*cosf(angle+drift),.14f+depth*t);
  const float r=.009f+.012f*(1+cosf(2*drift));
  tri(b.m,p-b.right*r,p+vec3(0,1.5f*r,0),p+b.right*r,1,i%3?5:7);
 }
}
static void exhaust(const Bay& b,const Moving& part,float clock,vec3 eye){
 if(accessibilityMode)return;
 const bool leak=part.broken,fan=part.kind==Motion::Fan;
 const float pulse=clock*(leak?.91f:.36f)+part.phase;
 const float age=pulse-floorf(pulse);
 if(!leak&&age>.70f)return;
 vec3 side=vec3(eye.z-b.base.z,0,b.base.x-eye.x);
 side/=std::max(.01f,glm::length(side));
 const float power=leak?1.f:.74f;
 for(int j=0;j<6;j++){
  float t=leak?age-j*.16666f:(age-j*.043f)*2.1f;
  if(leak&&t<0)t+=1;
  if(t<=0||t>=1)continue;
  const float r=power*(.10f+.61f*t);
  const vec3 center=b.p(r*sinf(9*t+2*j), (fan?-.17f:.02f)+t*t*(fan?1.31f:1.75f),
                          .06f+(fan?1.57f:1.06f)*power*t*(2-t));
  vec3 x=side*r,y(0,r*1.17f,0);
  veil(b.m,center-x-y,center+x-y,center+x+y,center-x+y,.83f*(1-t)*smooth(0,.1f,t),68);
 }
}
static void embers(const Bay& b,const Moving& part,float clock){
 if(accessibilityMode)return;
 for(int i=0;i<7;i++){
  float phase=part.phase+clock*(.51f+.033f*i)+i*.618f;
  float t=phase-floorf(phase);
  float x=part.size*.85f*sinf(phase*1.2f+i*47)+.083f*sinf(12*t+i);
  vec3 tip=b.p(x,t*(1.3f+.08f*i),.08f+.44f*t);
  vec3 base=tip-vec3(0,.126f*(1-t),0)-b.right*(.044f*cosf(12*t+i));
  vec3 side=b.right*(.022f*(1-t));
  tri(b.m,base-side,base+side,tip,1,6);
 }
}
static void air(Mesh& m,const ViewVolume& view,vec3 eye,float clock){
 if(accessibilityMode)return;
 const bool leaves=district==FloorTheme::Conservatory;
 const bool sheets=district==FloorTheme::Records;
 const bool soot=industrial(district);
 for(const auto& room:dungeon.rooms){
  vec3 core(Dungeon::center(room.center.x),1.6f,Dungeon::center(room.center.z));
  const float radius=std::max(room.rx,room.rz)*Dungeon::tile+1.f;
  if(glm::distance(eye,core)>radius+11||!view.containsSphere(core,radius*1.44f))continue;
  int seed=room.center.x*431+room.center.z*113;
  for(int i=0;i<(leaves?26:sheets?14:19);i++){
   int key=seed+i*17;
   float t=clock*(.072f+.159f*hash(key))+hash(key+3);
   t-=floorf(t);
   float swing=2*Pi*(hash(key+1)+t*(leaves?2.8f:1.27f));
   const float x=Dungeon::tile*room.rx*(2*hash(key+4)-1)+.52f*sinf(swing);
   const float z=Dungeon::tile*room.rz*(2*hash(key+6)-1)+.28f*cosf(1.7f*swing);
   vec3 p=core+vec3(x,(soot?1:-1)*(3.22f*t-1.6f),z);
   if(glm::distance(eye,p)<1.65f||!view.containsSphere(p,.18f))continue;
   float r=(leaves?.099f:sheets?.118f:.032f)*smooth(0,.12f,t)*(1-smooth(.86f,1,t));
   vec3 a=vec3(cosf(swing),.47f*sinf(2*swing),sinf(swing))*r;
   vec3 b=vec3(-sinf(swing),cosf(swing*3),cosf(swing))*(.60f*r);
   if(sheets){
    quad(m,p-a-b,p-a+b,p+b,p-b,.92f,8);
    vec3 fold=a+vec3(0,.73f*r*sinf(swing),0);
    quad(m,p-b,p+b,p+b+fold,p-b+fold,.32f,8);
   }else{
    tri(m,p-a,p+b,p+a,.24f,leaves&&i%5==1?6:8);
    if(leaves)tri(m,p-a,p-b*.7f,p+a,.62f,8);
   }
  }
 }
}
