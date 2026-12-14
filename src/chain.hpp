#pragma once
// Process in capture order. No nested splash searches, and no allocation
// or extra random rolls that would change the next spawn or draft.
static void captureChain(vec2 start,int source){
 if(source!=BombSlot&&source!=ArcSlot&&source!=Cards)return;
 const bool blast=ranks[MutualDestruction]&&ranks[Bomb];
 const bool shock=ranks[LiveWire]&&ranks[ArcLance];
 const bool deal=ranks[LastDeal]&&g.levels[Cards]>0;
 if(!blast&&!shock&&!deal)return;
 int& budget=chainBudget[guestFighterActive?1:0];
 std::array<vec2,6> queue{};
 queue[0]=start;
 int end=1;
 for(int i=0;i<end&&budget>0;++i){
  --budget;
  const vec2 at=queue[i];
  auto hit=[&](Unit& target,int kind){
   vec2 delta=vec2(target.x,target.z)-at;
   const vec2 push=delta/std::max(.01f,glm::length(delta));
   const bool boom=kind==BombSlot;
   damage(target,boom?2:1,push.x,push.y,boom?2.f:0.f,boom?.45f:0.f,false,!boom,kind,false);
   if(kind==ArcSlot&&target.hp<=0)performFeat(LiveChain);
   if(target.hp<=0&&target.kind!=4&&end<int(queue.size()))queue[end++]={target.x,target.z};
  };
  if(blast){
   traceChain(at,at);
   emitBurst(BurstKind::Bellows,at.x,.22f,at.y);
   for(auto& u:units){
    if(u.hp<=0)continue;
    const vec2 delta=vec2(u.x,u.z)-at;
    if(glm::dot(delta,delta)<chainRadius*chainRadius&&dungeon.clear(at.x,at.y,u.x,u.z,.045f))hit(u,BombSlot);
   }
  }
  if(shock){
   Unit* nearest=nullptr;
   float best=3.45f*3.45f;
   for(auto& u:units){
    if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
    const vec2 delta=vec2(u.x,u.z)-at;
    const float d=glm::dot(delta,delta);
    if(d>.0001f&&d<best&&dungeon.clear(at.x,at.y,u.x,u.z,.045f)){best=d;nearest=&u;}
   }
   if(nearest){
    traceChain(at,{nearest->x,nearest->z});
    emitBurst(BurstKind::ShortCircuit,nearest->x,.55f,nearest->z);
    hit(*nearest,ArcSlot);
   }
  }
  if(deal){
   vec2 forward=at-vec2(g.x,g.z);
   forward=glm::dot(forward,forward)<.001f?vec2(0,1):glm::normalize(forward);
   vec2 side(-forward.y,forward.x);
   bool sent=false;
   for(float sign:{-1.f,1.f}){
    auto* slot=std::find_if(shots,shots+P,[](const Shot& s){return s.life<=0;});
    if(slot==shots+P)break;
    const vec2 v=forward*.8f+side*(sign*.6f),edge=at+v*.22f;
    if(!dungeon.clear(at.x,at.y,edge.x,edge.y,.07f))continue;
    *slot={edge.x,edge.y,v.x*6.6f,v.y*6.6f,.68f,0,0,secondaryCard};
    sent=true;
   }
   if(sent)emitBurst(BurstKind::Fork,at.x,.62f,at.y,forward);
  }
 }
}
