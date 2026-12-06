#pragma once

static void brassParty(){
 const float t=brassPartyAge;
 const float x=uw*.5f,y=uh*.52f,s=std::min(uw,uh)/235.f;
 rect(0,0,uw,uh,blackout);
 const int shift=int(t*5)%6;
 for(int i=0;i<6;++i){
  float base=i*Pi/3+t*.52f;
  auto edge=[&](float a){return vec3(x+cosf(a)*uw*1.3f,y+sinf(a)*uh*1.3f,0);};
  tri(ui,{x,y,0},edge(base),edge(base+.32f),.31f,24+(i+shift)%6);
 }
 for(int i=0;i<54;++i){
  float px=std::fmod(i*57.17f+cosf(t*1.8f+i)*12+uw,uw);
  float py=std::fmod(i*79.77f+t*(29+i%7*8),uh);
  rect(px,py,2.1f,3.8f,24+i%6);
 }

 // An animated, paper-cut caricature with a cassock, skullcap and glasses.
 float beat=t*7.9f;
 vec2 center(x+sin(beat*.5f)*14*s,y-std::abs(sin(beat))*9*s);
 float tilt=.11f*sinf(beat*.5f);
 auto point=[&](float a,float b){
  return vec3(center.x+s*(a*cosf(tilt)-b*sinf(tilt)),center.y+s*(a*sinf(tilt)+b*cosf(tilt)),0);
 };
 auto cut=[&](float a,float b,float c,float d,float e,float f,int ink){
  tri(ui,point(a,b),point(c,d),point(e,f),1,ink);
 };
 auto panel=[&](float a,float b,float w,float h,int ink){
  quad(ui,point(a,b),point(a+w,b),point(a+w,b+h),point(a,b+h),1,ink);
 };
 for(float side:{-1.f,1.f}){
  float hand=-13+side*22*sinf(beat);
  cut(side*3,-15,side*46,hand,side*26,11,black);
  cut(side*7,-11,side*43,hand+1,side*26,7,paper);
  panel(side*44-4,hand-3,8,7,paper);
  float stride=side*6*cosf(beat);
  panel(side*13+stride-7,47,14,7,paper);
 }
 cut(-13,-17,-25,49,26,49,black);
 cut(-11,-15,-21,45,21,45,paper);
 cut(-11,-15,21,45,13,-15,paper);
 panel(-19,18,40,4,27);
 panel(-.7f,-10,1.4f,27,black);
 panel(-4,-2,8,1.5f,black);panel(-.8f,-5,1.6f,11,black);
 panel(-14,-46,28,30,paper);
 panel(-11,-50,21,6,paper);
 panel(-12,-37,24,2.5f,black);
 panel(-8,-34,3,3,black);panel(5,-34,3,3,black);
 panel(-1,-33,2,6,black);panel(-5,-23,10,1.6f,black);

 rect(x-52,y+72*s,104,23,black);
 label(x-44,y+78*s,"2137 BRASS",1.58f,paper);
}
