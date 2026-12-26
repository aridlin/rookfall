#pragma once
// Derive assignments from stable simulation slots so clients and restored
// runs make the same decisions without saving another set of timers.
static vec2 formationTarget(int slot,vec2 player,vec2 velocity,vec2 fallback,float distance){
 const Unit& self=units[slot];
 if((court.floor<3&&runPreset==RunPreset::Classic)||self.wind>0||self.burst>0||distance<=1.55f||distance>6.5f||self.kind==1)return fallback;
 const vec2 here(self.x,self.z);
 auto clearTo=[&](vec2 p){return dungeon.clear(here.x,here.y,p.x,p.y,.29f);};
 if(self.kind==2){
  // Screen one exposed bishop between charges. Only the closest rook
  // takes the assignment. Leave a gap to let the player check either piece.
  if(self.wait<.35f)return fallback;
  float best=3.25f*3.25f;
  vec2 bishop{};
  for(const auto& ally:units)if(ally.kind==1&&ally.hp>0){
   vec2 at(ally.x,ally.z),delta=at-here;
   float gap=glm::dot(delta,delta);
   if(gap<best&&clearTo(at)){best=gap;bishop=at;}
  }
  if(best>=3.25f*3.25f)return fallback;
  for(int j=0;j<N;++j)if(j!=slot&&units[j].kind==2&&units[j].hp>0&&units[j].stun<=0&&units[j].wait>=.35f){
   vec2 delta=bishop-vec2(units[j].x,units[j].z);
   float gap=glm::dot(delta,delta);
   if((gap<best||(gap==best&&j<slot))&&dungeon.clear(units[j].x,units[j].z,bishop.x,bishop.y,.29f))return fallback;
  }
  vec2 toPlayer=player-bishop;
  if(glm::length(toPlayer)<2.f)return fallback;
  vec2 guard=bishop+glm::normalize(toPlayer)*1.17f;
  if(!clearTo(guard))return fallback;
  return glm::length(guard-here)<.13f?here:guard;
 }
 int rank=0,count=0;
 for(int j=0;j<N;++j){
  const auto& ally=units[j];
  if(ally.hp<=0||j==slot||(self.kind==0&&ally.kind!=0)||ally.kind>2)continue;
  vec2 delta=vec2(ally.x,ally.z)-here;
  if(glm::dot(delta,delta)>12.25f||!clearTo({ally.x,ally.z}))continue;
  if(j<slot)++rank;
  ++count;
 }
 if(!count)return fallback;
 vec2 forward=(player-here)/distance,side(-forward.y,forward.x);
 if(self.kind==3){
  // Break away from the pack during recovery. The leap itself still
  // locks onto the visible target at the start of the normal tell.
  if(self.wait<.25f||distance<2.3f)return fallback;
  float sign=slot%2?1.f:-1.f;
  if(glm::dot(side,velocity)<-.4f)sign=-1;
  if(glm::dot(side,velocity)>.4f)sign=1;
  vec2 flank=player-forward*1.6f+side*(sign*2.35f);
  return clearTo(flank)?flank:fallback;
 }
 // Pairs split left and right. Larger packs send the center pawn in
 // first, with two wings closing in once the player is in reach.
 float lane=count==1?(rank?1.f:-1.f):float(rank%3-1);
 vec2 aim=player+velocity*.21f+side*(lane*std::clamp(distance-1.55f,0.f,1.f));
 return clearTo(aim)?aim:fallback;
}
