#pragma once

enum class TrialPhase : uint32_t { Ready, Running, Won, Expired };
struct TrialState {
 TrialPhase phase=TrialPhase::Ready;
 float time=0;
 int captures=0;
};
static TrialState trial;
static vec2 trialCenter;
static constexpr float trialDuration=24.f,trialReach=1.55f;

static int trialTarget(){return court.floor<5?6:8;}
static void placeTrial(){
 int first=int((court.seed>>17)&3u);
 for(int offset=0;offset<4;++offset){
  auto cell=dungeon.rooms[1+2*((first+offset)%4)].center;
  vec2 spot(Dungeon::center(cell.x),Dungeon::center(cell.z));
  if(spot!=mintCenter){trialCenter=spot;break;}
 }
}
static bool nearTrial(){
 return court.floor>=2&&!court.summoned&&trial.phase==TrialPhase::Ready&&
        glm::distance(trialCenter,vec2(g.x,g.z))<=trialReach;
}
static bool beginTrial(){
 if(g.mode!=1||g.hp<=1||!nearTrial())return false;
 --g.hp;
 trial={TrialPhase::Running,trialDuration,court.captures};
 for(int i=0;i<3;i++)addUnit();
 return true;
}
static void stepTrial(float dt){
 if(trial.phase!=TrialPhase::Running)return;
 if(court.captures-trial.captures>=trialTarget()){
  trial.phase=TrialPhase::Won;
  g.xp+=g.goal;
 }else if((trial.time=std::max(0.f,trial.time-dt))==0.f)trial.phase=TrialPhase::Expired;
}
