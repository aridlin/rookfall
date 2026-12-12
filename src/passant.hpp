#pragma once

// A crossing is a change of side along the actual swept segment. A nearby
// piece behind the dash or on the far side of a wall never gets marked.
static void markPass(vec2 start){
 const vec2 end(g.x,g.z),path=end-start;
 const float length2=glm::dot(path,path);
 if(length2<.000001f)return;
 for(int i=0;i<kingSlot;++i){
  auto& u=units[i];
  const uint64_t bit=uint64_t(1)<<i;
  if(u.hp<=0||(castleChain.passed&bit))continue;
  const vec2 at(u.x,u.z);
  const float along=glm::dot(at-start,path);
  if(along<0||along>length2)continue;
  const vec2 nearest=start+path*(along/length2);
  if(glm::distance(at,nearest)>1.30f||!dungeon.clear(nearest.x,nearest.y,u.x,u.z,.06f))continue;
  for(auto& cut:passes.cuts)if(cut.slot<0){
   cut={at,i,.22f};castleChain.passed|=bit;break;
  }
 }
}
static void stepCuts(float dt){
 for(auto& cut:passes.cuts)if(cut.slot>=0){
  auto& u=units[cut.slot];
  if(u.hp<=0||glm::distance(cut.at,vec2(u.x,u.z))>2.3f||
     !dungeon.clear(cut.at.x,cut.at.y,u.x,u.z,.03f)){cut={};continue;}
  cut.remaining-=dt;
  if(cut.remaining>0)continue;
  cut={};
  emitBurst(BurstKind::PassSlash,u.x,.65f+u.y,u.z,{1,0});
  damage(u,3,1,0,1.4f,.3f,true);
 }
}
static void breachImpact(vec2 entry){
 emitBurst(BurstKind::Dust,entry.x,.12f,entry.y,castleDirection);
 emitBurst(BurstKind::CrownBreak,g.x,.36f,g.z,castleDirection);
 for(auto& u:units){
  if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
  const vec2 offset(u.x-g.x,u.z-g.z);
  const float distance=glm::length(offset);
  if(distance>1.8f||!dungeon.clear(g.x,g.z,u.x,u.z,.08f))continue;
  const vec2 push=distance>.001f?offset/distance:castleDirection;
  damage(u,4,push.x,push.y,4,.65f,true);
  whiteCastlePending=false;
 }
}
