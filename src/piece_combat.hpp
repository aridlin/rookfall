#pragma once

static bool pieceTarget(const Unit& u){
 return u.hp>0&&(u.kind!=4||(u.wait<=0&&(!court.hollowKnight()||u.y<=.45f)));
}
static void pieceHit(Unit& u,vec2 dir,int power,float push,bool light=false){
 whiteCastlePending=false;
 if(castleCanCheck&&u.kind!=4){
  finishCheck(&u,dir,u.wind>0||u.burst>0,{},power,push);
 }else{
  damage(u,power,dir.x,dir.y,push,.78f,!light,light);
  if(light&&u.hp>0)emitBurst(BurstKind::Steel,u.x,.58f+u.y,u.z,dir);
 }
}

static void cutBlink(vec2 start){
 // If Illegal Move crossed a wall, breachImpact has already resolved it.
 if(castleChain.crossed)return;
 const vec2 path=pieceMove.to-start;
 const float length2=glm::dot(path,path);
 if(length2<.001f)return;
 const vec2 dir=path/std::sqrt(length2);
 for(auto& u:units){
  if(!pieceTarget(u))continue;
  const vec2 at(u.x,u.z);
  const float t=glm::dot(at-start,path)/length2;
  if(t<0)continue;
  const vec2 nearest=start+std::min(t,1.f)*path;
  if(glm::distance(at,nearest)>(pieceMove.rewind?.78f:.60f)||
     !dungeon.clear(nearest.x,nearest.y,u.x,u.z,.04f))continue;
  // A light outbound cut leaves the enemy in place for the stronger return.
  pieceHit(u,dir,pieceMove.rewind?4:1,pieceMove.rewind?5.4f:.8f);
  emitBurst(BurstKind::PassSlash,u.x,.55f+u.y,u.z,dir);
 }
}

static void releaseParry(){
 auto& skill=pieceMove;
 const bool counter=skill.blocked;
 skill.impact={g.x,g.z};skill.pulse=.36f;
 skill.pulseRadius=(counter?2.85f:1.42f)*(hasRelic(LongStep)?1.33f:1.f);
 emitBurst(counter?BurstKind::Royal:BurstKind::Ram,g.x,.36f,g.z,castleDirection);
 for(auto& u:units){
  if(!pieceTarget(u))continue;
  const vec2 offset=vec2(u.x,u.z)-skill.impact;
  const float distance=glm::length(offset);
  if(distance>skill.pulseRadius||!dungeon.clear(g.x,g.z,u.x,u.z,.06f))continue;
  const vec2 push=distance>.001f?offset/distance:castleDirection;
  pieceHit(u,push,counter?5:2,counter?8.8f:4.f);
 }
}

static void strikeOrbit(){
 auto& skill=pieceMove;
 const vec2 center(g.x,g.z);
 const float reach=hasRelic(LongStep)?1.33f:1.f;
 const bool recall=skill.returning();
 for(int i=0;i<PieceMove::followers;++i){
  const vec2 point=skill.follower(center,i,reach);
  if(!dungeon.clear(g.x,g.z,point.x,point.y,.08f))continue;
  for(int j=0;j<N;++j){
   auto& u=units[j];
   const uint64_t bit=uint64_t(1)<<j;
   if((skill.hit&bit)||!pieceTarget(u))continue;
   const vec2 delta=vec2(u.x,u.z)-point;
   if(glm::dot(delta,delta)>(recall?.72f*.72f:.57f*.57f)||
      !dungeon.clear(point.x,point.y,u.x,u.z,.04f))continue;
   skill.hit|=bit;
   const vec2 out=glm::normalize(point-center);
   pieceHit(u,out,recall?3:1,recall?7.f:1.f,!recall);
  }
 }
}
