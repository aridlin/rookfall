#pragma once

// A jump is free. Only the opening check and the landing stun spend a charge.
// Use the same input buffer, cadence and actual distance in room prediction.
struct KnightHop {
 static constexpr float flight=.5f,early=.21f,late=.31f;
 // Per fighter, so two Knights can hit the same piece on the same beat.
 uint64_t trickHits=0;
 int activeSwing=0;
 vec3 pokeContact{};
 float pokeAge=1;
 float air=0,grace=0,travelled=0,spin=0,settle=0;
 int streak=0;
 bool queued=false,charged=false;
 bool request(){
  if(air<=0)return true;
  if(air<=early)queued=true;
  return false;
 }
 void takeOff(bool ready){
  air=flight;queued=false;charged=ready;travelled=0;grace=0;
 }
 float lift()const{
  const float t=air/flight;
  return 4.f*t*(1.f-t)*(1.12f+.042f*std::min(streak,4));
 }
 float pace()const{return 1.16f+.19f*std::min(streak,4);}
 bool sliding()const{return air>0||(streak>0&&grace>late-.12f);}
 bool step(float dt,vec2 displacement,vec2 input){
  settle=std::max(0.f,settle-dt);
  pokeAge=std::min(1.f,pokeAge+dt);
  bool landed=false;
  if(air>0){
   if(glm::dot(input,input)>.04f)travelled+=glm::length(displacement);
   air-=dt;
   if(air<.00001f){
    air=0;landed=true;
    streak=travelled>=.52f?std::min(99,streak+1):0;
    grace=late;
   }
  }else if(grace>0){
   grace=std::max(0.f,grace-dt);
   if(grace==0)streak=0;
  }
  if(streak>=3)settle=.18f;
  spin=settle>0?spin+dt:0.f;
  return landed;
 }
};
static KnightHop knightHop;
static constexpr int pokeSwing=6;
static constexpr float trickBeat=.49f,trickCycle=pokeSwing*trickBeat,pokePeak=2.58f;
// The five rolls have unequal lengths. Use the same clock as drawFlourish.
static int flourishSwing(float spin){
 const float at=std::fmod(spin,trickCycle);
 constexpr float windows[][2]={
  {.11f,.33f},{.59f,.83f},{1.13f,1.38f},{1.69f,1.91f},{1.91f,2.16f},{pokePeak-.03f,pokePeak+.09f}
 };
 static_assert(std::size(windows)==pokeSwing);
 for(int i=0;i<int(std::size(windows));++i)
  if(at>=windows[i][0]&&at<windows[i][1])return i+1;
 return 0;
}
static bool trickPunch(float time){return int(time/trickBeat)%pokeSwing==pokeSwing-1;}

// A single outgoing front. Slots in the original sweep already took their hit.
struct HammerWave {
 static constexpr float duration=.42f,reach=3.45f;
 vec2 center{};
 float age=duration;
 uint64_t touched=0;
 float radius()const{
  float t=age/duration;
  return reach*t*(1.48f-.48f*t);
 }
};
static HammerWave hammerWave;
