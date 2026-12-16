#pragma once

// A pair is only protected when the pawn is physically between the two pieces.
// Rebuild links from positions each tick, including after loading a checkpoint.
struct GuardLink {
 int partner=0;
 vec2 target{};
 bool formed=false;
};
static std::array<GuardLink,N> screens{};
static bool tacticsActive(){
 return fieldEnabled()&&!activeEvent(Disturbance::Mutiny);
}
static vec2 pieceAt(const Unit& u){return {u.x,u.z};}
static void planScreens(){
 screens={};
 if(!tacticsActive())return;
 const vec2 player(g.x,g.z);
 for(int i=0;i<kingSlot;i++){
  const auto& b=units[i];
  if(b.kind!=1||b.hp<=0||b.phase>=0||b.stun>0||isEcho(i))continue;
  vec2 axis=player-pieceAt(b);
  float distance=glm::length(axis);
  if(distance<1.78f||distance>pinRange(b)||!dungeon.clear(b.x,b.z,g.x,g.z,.18f))continue;
  axis/=distance;
  vec2 spot=pieceAt(b)+axis*1.03f;
  int pick=-1;
  float best=2.85f;
  for(int j=0;j<kingSlot;j++){
   const auto& p=units[j];
   if(p.kind||p.hp<=0||p.stun>0||p.y>.08f||screens[j].partner||isEcho(j))continue;
   float gap=glm::distance(pieceAt(p),spot);
   if(gap<best&&glm::distance(player,pieceAt(p))>.74f&&dungeon.clear(p.x,p.z,spot.x,spot.y,.28f)){
    best=gap;pick=j;
   }
  }
  if(pick<0)continue;
  const bool formed=best<.48f;
  screens[pick]={i+1,spot,formed};
  screens[i]={pick+1,pieceAt(b),formed};
 }
}
// Incoming fire from the guarded side strikes the pawn. A shot from the
// flank, a sweep, splash damage or a castle still reaches the bishop.
static Unit& interception(Unit& target,int source,float dx,float dz){
 if(target.kind!=1||target.hp<=0||(source!=Cards&&source!=RivetSlot&&source!=ArcSlot)||!tacticsActive())return target;
 for(int i=0;i<kingSlot;i++)if(&units[i]==&target&&screens[i].formed){
  auto& pawn=units[screens[i].partner-1];
  vec2 line=pieceAt(target)-pieceAt(pawn);
  if(pawn.hp>0&&pawn.stun<=0&&target.stun<=0&&glm::dot(line,vec2(dx,dz))>.86f*glm::length(line))
   return pawn;
 }
 return target;
}
static void breakScreen(Unit& pawn){
 if(pawn.kind||!tacticsActive()||(pawn.hp>0&&pawn.stun<=0))return;
 for(int i=0;i<kingSlot;i++)if(&units[i]==&pawn&&screens[i].formed){
  int j=screens[i].partner-1;
  auto& bishop=units[j];
  screens[i]=screens[j]={};
  if(bishop.hp<=0||bishop.stun>0)return;
  bishop.wind=bishop.burst=bishop.vx=bishop.vz=0;
  bishop.wait=.72f;bishop.stun=.82f;bishop.dust=.48f;
  emitBurst(BurstKind::Fold,bishop.x,.08f,bishop.z,pieceAt(pawn)-pieceAt(bishop));
  emitBurst(BurstKind::Check,bishop.x,.75f,bishop.z,pieceAt(bishop)-pieceAt(pawn));
  return;
 }
}

// Aim ahead only during positioning. Once the tell starts the marked
// endpoint never tracks a dodge. Seek a legal chess move before committing.
struct Approach {vec2 target,aim;bool ready=true;};
static Approach approach(int i,vec2 player,vec2 velocity,vec2 fallback,float distance){
 auto& u=units[i];
 vec2 here=pieceAt(u),delta=player-here;
 auto basic=[&](){return Approach{formationTarget(i,player,velocity,fallback,distance),delta};};
 if(!tacticsActive()||u.wind>0||u.burst>0||distance>6.5f)return basic();
 if(screens[i].partner){
  vec2 spot=screens[i].target;
  return {glm::distance(spot,here)<.07f?here:spot,delta};
 }
 if(u.kind!=2&&u.kind!=3)return basic();
 if(distance<1.05f)return {player,delta,false};
 vec2 lead=velocity*.24f;
 if(glm::length(lead)>.84f)lead=glm::normalize(lead)*.84f;
 vec2 goal=player+lead;
 if(!dungeon.clear(u.x,u.z,goal.x,goal.y,.28f))goal=player;
 vec2 aim=goal-here;
 const float reach=chargeRange(u);
 vec2 heading=enemyChargeDirection(int(u.kind),aim);
 auto clearTo=[&](vec2 p){return dungeon.clear(u.x,u.z,p.x,p.y,.3f);};
 if(u.kind==2){
  float along=glm::dot(aim,heading);
  vec2 lane=goal-heading*std::min(along,reach-.26f);
  if(clearTo(lane)&&clearTo(lane+heading*reach))
   return {lane,aim,glm::distance(lane,here)<.44f};
 }else{
  // Probe neighbouring L moves on the two wings. A slight handedness
  // bias lets paired knights split without switching sides every tick.
  float best=4.f;vec2 flank{};
  for(int side:{-1,1})for(int turn:{-1,1})for(int half:{0,1}){
   vec2 offset=vec2(side*(half?1:2),turn*(half?2:1))*(reach*.447214f);
   vec2 square=goal-offset;
   float cost=glm::distance(square,here);
   if((offset.x*delta.y-offset.y*delta.x)*(i%2?1:-1)<0)cost+=u.wait>.48f?1.65f:.43f;
   if(cost<best&&clearTo(square)&&dungeon.clear(square.x,square.y,goal.x,goal.y,.3f)){
    best=cost;flank=square;
   }
  }
  if(best<4.f)return {flank,aim,glm::distance(aim,heading*reach)<.57f};
 }
 // In a narrow corridor keep advancing if an attack would go through a wall.
 return {fallback,delta,false};
}
