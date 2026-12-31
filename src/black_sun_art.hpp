#pragma once

// Construct the portrait and its inked contours in the cover's UI batch.
// A brush is a local joint (head, elbow or wrist). Its tapered strokes share
// their boundary vertices to keep the curls closed even at high resolution.
namespace blackSun {
using cover::panel;
using cover::box;
using cover::stroke;
using cover::oval;
constexpr float rose=cover::spot;
static float ease(float a,float b,float x){
 const float o=std::clamp((x-a)/(b-a),0.f,1.f);
 return o*o*(3-2*o);
}
struct Brush {
 vec2 center,x,y;
 Brush(vec2 point,float size,float tilt):center(point),
    x(size*cosf(tilt),size*sinf(tilt)),y(-x.y,x.x){}
 vec2 at(vec2 p)const{return center+x*p.x+y*p.y;}
 void ellipse(vec2 p,float w,float h,float tone,float tilt=0)const{
  const vec2 u=(x*cosf(tilt)+y*sinf(tilt))*w;
  const vec2 v=(y*cosf(tilt)-x*sinf(tilt))*h;
  vec2 c=at(p),prev=c+u;
  const auto& arc=unitCircle(36);
  for(int i=1;i<=36;i++){
   vec2 now=c+u*arc[i].x+v*arc[i].y;
   tri(ui,vec3(c,0),vec3(prev,0),vec3(now,0),tone==rose?1:tone,tone==rose?red:15);
   prev=now;
  }
 }
 void sweep(vec2 a,vec2 b,vec2 c,vec2 d,float start,float mid,float end,float tone)const{
  vec2 lo,hi;
  for(int i=0;i<=24;i++){
   const float t=i/24.f,r=1-t;
   vec2 p=r*r*r*a+3*r*r*t*b+3*r*t*t*c+t*t*t*d;
   vec2 f=r*r*(b-a)+2*t*r*(c-b)+t*t*(d-c);
   float radius=.5f*(r*r*start+2*r*t*mid+t*t*end);
   vec2 n=vec2(-f.y,f.x)*(radius/std::max(.0001f,glm::length(f)));
   vec2 l=at(p-n),h=at(p+n);
   if(i)panel(lo,hi,h,l,tone);
   lo=l;hi=h;
  }
 }
};
static void star(vec2 p,float n,float ink){
 panel(p+vec2(-n,0),p+vec2(0,-.20f*n),p+vec2(n,0),p+vec2(0,.20f*n),ink);
 panel(p+vec2(0,-1.55f*n),p+vec2(.26f*n,0),p+vec2(0,1.55f*n),p+vec2(-.26f*n,0),ink);
}
static void centered(float x,float y,const char* text,float size,float width,int ink){
 float scale=std::min(size,width/std::max(1.f,literalWidth(text,1)));
 literalLabel(x-.5f*literalWidth(text,scale),y,text,scale,ink);
}
static void face(Brush h,float now){
 const bool wink=page<=1||page==9||page==11;
 const bool listen=page>0&&lines[page].who[0]!='A';
 const bool surprised=page==6||page==7||page==10;
 const float blink=ease(.10f,0,std::abs(fmodf(now+.7f,3.8f)-2.5f));
 // Bob cut, side locks and underpainting.
 h.ellipse({-2,2},63,56,0);
 h.ellipse({-2,1},61,55,rose);
 for(float s:{-1.f,1.f}){
  h.ellipse({s*44,37},21,15,rose,-s*.44f);
  h.sweep({s*57,27},{s*73,12},{s*66,55},{s*43,49},0,6,0,0);
 }
 h.ellipse({3,3},53,48,0);
 h.ellipse({4,3},51,46,2);
 for(float s:{-1.f,1.f}){
  float x=s*22+5;
  float blinkAmount=(s>0&&wink&&age<1.38f)?1:blink;
  float look=listen?2*sinf(now*2.7f):0;
  if(blinkAmount<.9f){
   h.ellipse({x+look,4},(surprised?10.3f:13.6f),18*(1-blinkAmount),0,.19f);
   h.sweep({x+s*6,-5},{x+s*15,1},{x+s*19,-7},{x+s*18,-10},4,4,0,0);
   h.sweep({x+s*7,-7},{x+s*15,-4},{x+s*19,-12},{x+s*17,-15},3,4,0,0);
  }else h.sweep({x-14,6},{x-8,12},{x+10,14},{x+15,2},0,5,0,0);
  for(int j=0;j<3;j++)
   h.sweep({x+s*(5+j*3),21.f-j},{x+s*(7+j*3),23.f-j},{x+s*(8+j*3),24.f-j},{x+s*(9+j*3),24.f-j},1,1.2f,0,rose);
 }
 const float speech=listen?0:std::max(0.f,sinf(age*16.f))*(1-ease(1.7f,2.4f,age));
 if(surprised)h.ellipse({6,31},3,3.1f+speech,0);
 else{
  h.sweep({-7,29},{2,34},{14,34},{19,28},.4f,2+speech*7,.4f,0);
  h.sweep({19,26},{18,29},{18,29},{21,30},.1f,1.5f,0,0);
 }
 for(float s:{-1.f,1.f}){
  const float k=s*1.5f*sinf(now*4);
  h.sweep({s*36,-39},{s*61,-23},{s*55,66},{s*(33+k),29},7,33,.2f,0);
  h.sweep({s*38,-39},{s*60,-22},{s*55,64},{s*(33+k),29},6,30,0,rose);
  h.sweep({s*56,0},{s*61,29},{s*50,49},{s*42,42},0,3,0,2);
 }
 h.sweep({-32,-27},{-59,17},{-25,35},{-29,13},16,12,0,0);
 h.sweep({-33,-29},{-59,17},{-26,32},{-29,13},15,10,0,rose);
 // A single, broad comma across the forehead, then its return curl.
 h.sweep({-42,-34},{22,-95},{89,-9},{-26,-5},5,68,17,0);
 h.sweep({-42,-35},{22,-96},{89,-11},{-26,-7},5,68,17,rose);
 h.sweep({-26,-6},{-52,-13},{-24,-36},{-5,-40},19,22,3,rose);
 h.ellipse({-26,-8},10,9,rose);
 h.ellipse({-39,-36},6,4,rose,-.65f);
 h.sweep({-24,-17},{-20,-25},{-11,-30},{-5,-40},0,4,.2f,0);
 h.sweep({-32,-45},{-6,-65},{21,-63},{31,-49},.2f,6,.2f,2);
 h.sweep({-42,-12},{-48,-23},{-33,-35},{-16,-39},0,3,0,2);
 h.sweep({23,-50},{56,-70},{62,-39},{51,-43},7,4,0,rose);
}
static void glove(Brush g,float s){
 g.ellipse({0,-7},14,16,0);
 g.ellipse({0,-7},13,15,rose);
 for(int i=-1;i<=1;i++){
  const float a=i*.34f;
  g.ellipse({11.f*i,-20.f-3*(i==0)},5.6f,12,0,a);
  g.ellipse({11.f*i,-19.f-3*(i==0)},5.1f,12,rose,a);
 }
 g.ellipse({0,-8},12,12,rose);
 g.ellipse({-13*s,-6},9.5f,6.8f,0,s*.53f);
 g.ellipse({-13*s,-6},8.9f,6.1f,rose,s*.53f);
 g.ellipse({0,6},13,4,0);
 g.ellipse({0,6},12,3,rose);
 g.ellipse({-4,5},4,.72f,2);
}
static void portrait(float now,float size,vec2 base){
 const bool wave=page<2||page==9||page==11;
 const bool tense=page==6||page==7||page==10;
 const float breath=accessibilityMode?0.f:sinf(now*3);
 const float roll=accessibilityMode?0.f:(wave?-.12f:tense?.13f:-.038f)+.04f*sinf(now*2);
 Brush body(base,size,0);
 body.ellipse({0,62},9,28,2);
 body.ellipse({0,62},8,28,0);
 for(float s:{-1.f,1.f}){
  const bool raised=wave&&s>0;
  const bool thinking=(page==3||page==4||page==7||page==8)&&s<0;
  float swing=raised&&!accessibilityMode?sinf(now*10):0;
  vec2 elbow={s*(raised?74.f:48.f),raised?82.f:109.f};
  vec2 hand=raised?vec2(88+6*swing,36+breath*2):thinking?vec2(-23,65):vec2(s*65,146);
  vec2 shoulder={s*18,78+breath};
  for(int i=0;i<2;i++){
   float w=(i?13:15)*size;
   stroke(body.at(shoulder),body.at(elbow),w,i?0:2);
   stroke(body.at(elbow),body.at(hand),w,i?0:2);
   body.ellipse(elbow,w*.5f/size,w*.5f/size,i?0:2);
   body.ellipse(shoulder,w*.5f/size,w*.5f/size,i?0:2);
  }
  if(raised||thinking)glove(Brush(body.at(hand),size,raised?.29f+.32f*swing:.66f),s);
 }
 body.ellipse({0,94+breath},28,29,2);
 body.ellipse({0,95+breath},27,29,0);
 body.sweep({-21,75},{-5,67},{5,67},{21,75},1,4,1,rose);
 face(Brush(body.at({breath*1.5f,breath*2}),size,roll),now);
}
static void hallway(){
 const float x=uw*.5f,y=uh*.41f;
 const float stride=age*9;
 const float fade=ease(walk-.45f,walk-2.2f,age);
 const float scroll=accessibilityMode?0:fmodf(age*.84f,6);
 auto project=[&](float lane,float up,float z){return vec2(x+lane*uh/z,y+up*uh/z);};
 // Far to near perspective bands. Every third bay has a stone rib and light.
 for(int i=29;i>=1;i--){
  float z=i-scroll+1;
  if(z<.52f)continue;
  float v=fade*ease(25,1,z);
  if(v<.002f)continue;
  for(int j=-3;j<3;j++){
   float l=j*.48f,r=l+.48f;
   panel(project(l,1,z),project(r,1,z),project(r,1,z+1),project(l,1,z+1),v*((i+j)%2?1.52f:.18f));
  }
  for(float s:{-1.f,1.f}){
   auto p=[&](float step,float h,float depth){return project(s*(1.44f+step),h,depth);};
   panel(p(0,1,z),p(0,-1.45f,z),p(0,-1.45f,z+1),p(0,1,z+1),v*.18f);
   for(float h:{-.98f,-.5f,0.f,.5f,.91f})
    panel(p(0,h,z),p(0,h+.022f,z),p(0,h+.022f,z+1),p(0,h,z+1),v*.85f);
   if(i%3==0){
    panel(p(-.23f,1,z),p(0,1,z),p(0,-1.5f,z),p(-.23f,-1.5f,z),v*.63f);
    panel(p(-.23f,1,z),p(-.19f,1,z),p(-.19f,-1.5f,z),p(-.23f,-1.5f,z),v*1.72f);
    panel(p(-.23f,-.94f,z),p(-.23f,-1.5f,z),p(-1.44f,-1.5f,z),p(-.8f,-1.5f,z),v*.94f);
    if(fade>.22f&&i<14)star(p(-.14f,-.18f,z),uh*.08f/z,rose);
   }
  }
 }
 if(age<2.8f){
  box(x-48,y-uh*.28f-4,96,23,0);
  centered(x,y-uh*.28f,"FLOOR 30",1.82f,uw*.7f,paper);
 }
 float u=ease(.1f,walk-1,age);
 float scale=uh*.0044f*(1-.91f*u);
 float visibility=ease(walk-.8f,walk-2,age);
 if(visibility<=0)return;
 vec2 foot(x+sinf(stride)*2*scale,y+uh*(.49f-.46f*u));
 oval(foot,{25*scale,5*scale},0);
 for(float s:{-1.f,1.f}){
  float step=s*sinf(stride);
  oval(foot+vec2(s*8.f,-4-std::max(0.f,step)*8.f)*scale,{6*scale,4*scale},visibility);
 }
 auto p=[&](float a,float b){return foot+vec2(a,b-2*std::abs(cosf(stride)))*scale;};
 panel(p(-19,-8),p(19,-8),p(13,-38),p(-13,-38),0);
 panel(p(-21,-37),p(21,-37),p(22,-52),p(-22,-52),0);
 for(float i:{-16.f,0.f,16.f})panel(p(i-5,-50),p(i+5,-50),p(i+5,-59),p(i-5,-59),0);
 panel(p(-16,-9),p(16,-9),p(11,-38),p(-11,-38),1.85f*visibility);
 for(float b:{-10.f,-14.f,-41.f})
  panel(p(-20,b),p(20,b),p(20,b-3),p(-20,b-3),1.95f*visibility);
 panel(p(-19,-38),p(19,-38),p(20,-51),p(-20,-51),1.95f*visibility);
 for(float i:{-16.f,0.f,16.f})panel(p(i-4,-50),p(i+4,-50),p(i+4,-58),p(i-4,-58),2*visibility);
 panel(p(-12,-34),p(12,-34),p(12,-37),p(-12,-37),visibility>.3f?rose:0);
}
static void scene(){
 if(page<0){hallway();return;}
 // Freeze the final hold for an exact match to the monitor in the next scene.
 float now=0;
 for(int k=0;k<page;++k)now+=lines[k].seconds;
 now+=page==count-1?std::min(.9f,age):age;
 const float x=uw*.5f,y=uh*.5f-45;
 float size=std::min(uw/231,1.065f);
 float pop=page==0&&!accessibilityMode?1+.07f*sinf(age*16)*expf(-age*6):1;
 for(int i=0;i<42;i++){
  float u=fmodf(i*.618034f,1),v=fmodf(i*.351271f,1);
  if(std::abs(u-.5f)*uw<88&&v<.80f)continue;
  float n=i%4==0?4.f:1.55f;
  star({u*uw,v*uh*.69f+7},n*(accessibilityMode?1:1+.16f*sinf(now*3+i)),i%3?2:rose);
 }
 // Reverse shot on Sova's interruptions. His rook faces out of the screen.
 if(page>0&&lines[page].who[0]!='A'){
  const float u=size*(accessibilityMode?1:1+.035f*std::sin(age*4)*std::exp(-age*3));
  auto p=[&](float a,float b){return vec2(x,y)+vec2(a,b)*u;};
  panel(p(-40,-39),p(40,-39),p(26,-15),p(-26,-15),2);
  panel(p(-26,-16),p(26,-16),p(33,38),p(-33,38),2);
  for(int s=-1;s<=1;s++)box(p(31*s-9,-57).x,p(0,-57).y,18*u,19*u,2);
  box(p(-40,-44).x,p(0,-44).y,80*u,8*u,2);
  box(p(-40,33).x,p(0,33).y,80*u,10*u,2);
  box(p(-46,46).x,p(0,46).y,92*u,9*u,2);
  box(p(-24,-4).x,p(0,-4).y,48*u,12*u,0);
  for(float s:{-1.f,1.f})box(p(12*s-2,-2).x,p(0,-2).y,4*u,8*u,rose);
 }else portrait(now,size*pop,{x,y});
 const float top=uh*.718f;
 box(0,top,uw,uh-top,0);
 const Beat& line=lines[page];
 if(page==0){
  centered(x,top+9,line.first,7.35f,uw*.84f,paper);
  return;
 }
 bool human=line.who[0]!='A';
 float margin=std::max(9.f,x-205);
 box(margin,top,uw-2*margin,1.25f,2);
 box(x-41,top-6,82,14,human?2:rose);
 centered(x,top-3,line.who,1.05f,77,black);
 float textY=top+(line.second[0]?17:28);
 centered(x,textY,line.first,1.7f,uw-2*margin,paper);
 if(line.second[0])centered(x,textY+22,line.second,1.7f,uw-2*margin,page==12?red:paper);
}
static void paint(){
 glViewport(0,0,fw,fh);glDisable(GL_DEPTH_TEST);
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 buttons.clear();clearUi();usePalette();
 useFlatInk(glm::ortho(0.f,uw,uh,0.f));
 glUniform1i(mapDark,0);
 glUniform3f(mapAccent,.985f,.20f,.475f);
 box(0,0,uw,uh,0);
 scene();
 drawIndexedUi(2,uploadUi(2));
 glUseProgram(prog);
}
} // namespace blackSun
