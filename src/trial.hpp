#pragma once

enum class TrialPhase : uint32_t { Ready, Running, Won, Expired };
struct TrialState {
 TrialPhase phase=TrialPhase::Ready;
 float time=0;
 int captures=0;
};
static TrialState trial;
static vec2 trialCenter;
static constexpr float legacyTrialDuration=24.f,trialReach=1.55f;
static float trialDuration(){return court.floor<5?14.f:16.f;}
static int trialTarget(){return (court.floor<5?10:12)+std::min(4,runDifficulty/2);}
static void placeTrial(){
 if(dungeon.authored){
  auto cell=dungeon.roomWith(Dungeon::Role::Trial).center;
  trialCenter={Dungeon::center(cell.x),Dungeon::center(cell.z)};return;
 }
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
static constexpr float trialWaves[]={9.f,5.f};
static bool guestTrial=false;
static bool beginTrial(){
 if(g.mode!=1||g.hp<=1||!nearTrial())return false;
 --g.hp;balance::received(6,1);guestTrial=guestFighterActive;
 trial={TrialPhase::Running,trialDuration(),court.captures};
 queueEnemyWave(4);
 return true;
}
static void stepTrial(float dt){
 if(trial.phase!=TrialPhase::Running)return;
 if(court.captures-trial.captures>=trialTarget()){
  trial.phase=TrialPhase::Won;
  Run& player=coopActive&&guestTrial?guestRook:g;
  player.xp+=player.goal;balance::gainedXp(int(player.goal));
  return;
 }
 const float before=trial.time;
 trial.time=std::max(0.f,before-dt);
 if(trial.time==0.f){trial.phase=TrialPhase::Expired;return;}
 if(!court.defeated)for(float remaining:trialWaves)if(before>remaining&&trial.time<=remaining){
  queueEnemyWave(2);
 }
}
