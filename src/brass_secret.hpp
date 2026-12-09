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

 // The cassock, skullcap, and portrait turn together as the arms dance.
 const float beat=t*7.9f;
 const vec2 center(x+sin(beat*.5f)*14*s,y-std::abs(sin(beat))*9*s);
 const float tilt=.11f*sinf(beat*.5f);
 const float cosine=cosf(tilt),sine=sinf(tilt);
 auto point=[&](vec2 p){return vec3(center.x+s*(p.x*cosine-p.y*sine),center.y+s*(p.x*sine+p.y*cosine),0);};
 auto shape=[&](std::initializer_list<vec2> path,int ink,float tone=1.f){
  const auto* p=path.begin();
  for(size_t i=2;i<path.size();++i)tri(ui,point(p[0]),point(p[i-1]),point(p[i]),tone,ink);
 };
 auto stroke=[&](vec2 a,vec2 b,float width,int ink){
  const vec2 normal=normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
  shape({a-normal,b-normal,b+normal,a+normal},ink);
 };
 auto panel=[&](float a,float b,float w,float h,int ink){
  shape({{a,b},{a+w,b},{a+w,b+h},{a,b+h}},ink);
 };
 for(float side:{-1.f,1.f}){
  const float hand=-13+side*22*sinf(beat);
  shape({{side*8,-11},{side*26,-9},{side*43,hand-3},{side*42,hand+6},{side*22,12}},paper);
  stroke({side*35,hand+2},{side*42,hand+5},1.f,black);
  shape({{side*41,hand-4},{side*48,hand-6},{side*51,hand-1},{side*48,hand+4},{side*42,hand+4}},paper);
  const float stride=side*6*cosf(beat);
  panel(side*13+stride-7,47,14,7,black);
  panel(side*13+stride-7,51,14,2,26);
 }
 shape({{-14,-18},{14,-18},{23,47},{13,50},{-16,50},{-25,46}},paper);
 shape({{8,-16},{14,-16},{23,45},{15,48},{8,44}},15,1.35f);
 shape({{-14,-17},{14,-17},{24,-7},{12,-4},{0,-9},{-12,-4},{-24,-7}},24);
 shape({{-7,-20},{7,-20},{11,-15},{4,-11},{-4,-11},{-11,-15}},paper);
 panel(-19,18,40,4,paper);
 stroke({-17,21},{20,21},1.f,black);
 for(int i=0;i<5;++i)panel(-.6f,11+i*6,1.2f,1.2f,black);
 stroke({-6,-12},{0,3},1.25f,black);
 stroke({6,-12},{0,3},1.25f,black);
 panel(-1,2,2,12,26);panel(-4,6,8,2,26);

 // High forehead, wisps of white hair, heavy brows, and a long nose.
 shape({{-15,-44},{-11,-51},{1,-54},{12,-49},{16,-41},{14,-29},{8,-18},{-1,-16},{-10,-20},{-15,-31}},paper);
 shape({{-15,-44},{-11,-49},{-9,-42},{-11,-34},{-15,-31}},15,1.42f);
 shape({{16,-41},{14,-29},{8,-18},{4,-18},{10,-31},{11,-39}},15,1.34f);
 shape({{-14,-37},{-18,-36},{-17,-30},{-13,-28}},paper);
 shape({{14,-37},{18,-36},{17,-30},{13,-28}},paper);
 shape({{-12,-48},{-10,-54},{-5,-58},{4,-58},{10,-54},{12,-49},{4,-47},{-7,-47}},paper);
 stroke({-11,-49},{0,-48},1.f,black);stroke({0,-48},{11,-50},1.f,black);
 stroke({-10,-36},{-5,-38},1.6f,black);stroke({-5,-38},{-2,-36},1.6f,black);
 stroke({4,-37},{9,-37},1.65f,black);
 stroke({-9,-33},{-4,-33},1.4f,black);stroke({4,-33},{8,-33},1.4f,black);
 shape({{0,-37},{2,-32},{5,-28},{2,-26},{-1,-27}},15,1.0f);
 stroke({-7,-27},{-9,-23},1.f,black);stroke({7,-27},{9,-23},1.f,black);
 stroke({-5,-22},{0,-21},1.2f,black);stroke({0,-21},{5,-23},1.2f,black);

 rect(x-52,y+72*s,104,23,black);
 label(x-44,y+78*s,"2137 BRASS",1.58f,paper);
}
