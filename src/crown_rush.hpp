#pragma once

// A chain is personal. Its charge waits for an accepted move, even if a
// draft interrupts combat. Only the simulation builds the short-lived path.
struct CrownRush {
 static constexpr float interval=3.25f,duration=.40f;
 struct Stroke {vec2 a,b;};
 std::array<Stroke,12> strokes{};
 int chain=0,count=0;
 float window=0,lock=0,flare=0;
 bool pending=false;
 bool ready()const{return chain==3;}
 void capture(){
  if(!pending&&!ready()&&lock<=0){++chain;window=interval;}
 }
 void commit(){
  if(ready()){chain=0;pending=true;}
 }
 void advance(float dt){
  lock=std::max(0.f,lock-dt);
  flare=std::max(0.f,flare-dt);
  if(chain&&!ready()&&(window-=dt)<=0){chain=0;window=0;}
 }
};
