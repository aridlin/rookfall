#pragma once

static bool pieceTarget(const Unit& u){
 return u.hp>0&&(u.kind!=4||(u.wait<=0&&(!court.hollowKnight()||u.y<=.45f)));
}
// Clip the actual attack once. Its ink uses these exact same segments.
// Never carry the second leg of a knight strike around a blocked corner.
static void fireCrownRush(){
 auto& r=pieceMove.rush;
 if(!r.pending)return;
 r.pending=false;r.lock=3.f;r.flare=CrownRush::duration;r.count=0;
 const vec2 center(g.x,g.z);
 auto clear=[](vec2 a,vec2 b){
  return !crossesShutter(a.x,a.y,b.x,b.y)&&dungeon.clear(a.x,a.y,b.x,b.y,.05f);
 };
 auto stroke=[&](vec2 a,vec2 end){
  float t=1;
  if(!clear(a,end)){
   float low=0,high=1;
   for(int i=0;i<7;i++){
    const float mid=(low+high)*.5f;
    if(clear(a,glm::mix(a,end,mid)))low=mid;else high=mid;
   }
   t=low;
  }
  if(t>.02f)r.strokes[r.count++]={a,glm::mix(a,end,t)};
  return t==1;
 };
 const PieceRole role=activeRole();
 if(role==PieceRole::Fishguy){
  // The return wave fans out along the opening, diagonals and finish.
  for(float angle:{1.35f,Pi*.25f,0.f,-Pi*.25f,-1.35f})
   stroke(center,center+PieceMove::scoopRay(castleDirection,angle)*3.65f);
 }else if(role==PieceRole::Pawn){
  const vec2 side(-castleDirection.y,castleDirection.x);
  for(int s:{-1,1})stroke(center,center+3.15f*(castleDirection+side*float(s)));
 }else for(int i=0;i<8;i++){
  const vec2 dir(cosf(Pi*i/4),sinf(Pi*i/4));
  if(role==PieceRole::Knight){
   if(i%2)continue;
   const vec2 turn=center+dir*2.7f,side(-dir.y,dir.x);
   if(stroke(center,turn))for(int s:{-1,1})stroke(turn,turn+side*(1.35f*s));
  }else if(role==PieceRole::Queen||((i%2==1)==(role==PieceRole::Bishop)))
   stroke(center,center+dir*(role==PieceRole::Queen?3.2f:5.2f));
 }
 emitBurst(BurstKind::Royal,g.x,.36f,g.z);
 for(auto& u:units){
  if(!pieceTarget(u))continue;
  const vec2 at(u.x,u.z);
  for(int j=0;j<r.count;j++){
   const auto& line=r.strokes[j];
   const vec2 axis=line.b-line.a;
   const float t=std::clamp(glm::dot(at-line.a,axis)/glm::dot(axis,axis),0.f,1.f);
   const vec2 nearest=line.a+t*axis;
   if(glm::distance(nearest,at)>.46f||!clear(nearest,at))continue;
   const vec2 dir=glm::normalize(axis);
   damage(u,role==PieceRole::Pawn?4:2,dir.x,dir.y,3.8f,.55f,false,false,7,false);
   break; // One hit even at intersections. No weapon credit or extra check.
  }
 }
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

// Cover the entire angle swept during this simulation step. A wide step
// cannot tunnel past an enemy and a long overlap cannot hit it twice.
static void strikeScoop(float previousDash){
 const float from=PieceMove::scoopPhase(previousDash),to=PieceMove::scoopPhase(castleTime);
 if(to<PieceMove::scoopStart||from>PieceMove::scoopEnd)return;
 const vec2 center(g.x,g.z),side(-castleDirection.y,castleDirection.x);
 const float radius=PieceMove::scoopRadius(hasRelic(LongStep)?1.33f:1.f);
 const float low=PieceMove::scoopAngle(to)-.21f,high=PieceMove::scoopAngle(from)+.21f;
 for(int j=0;j<N;++j){
  auto& u=units[j];
  const uint64_t bit=uint64_t(1)<<j;
  if((pieceMove.hit&bit)||!pieceTarget(u))continue;
  const vec2 gap=vec2(u.x,u.z)-center;
  const float distance=glm::length(gap);
  if(distance>radius)continue;
  const float angle=distance>.001f?atan2f(glm::dot(gap,side),glm::dot(gap,castleDirection)):0.f;
  if(angle<low||angle>high||crossesShutter(g.x,g.z,u.x,u.z)||!dungeon.clear(g.x,g.z,u.x,u.z,.05f))continue;
  pieceMove.hit|=bit;
  const bool counter=pieceMove.blocked;
  const vec2 dir=glm::normalize(gap+castleDirection*.38f);
  pieceHit(u,dir,counter?4:2,counter?9.f:5.4f);
  emitBurst(counter?BurstKind::Royal:BurstKind::PassSlash,u.x,u.y+.58f,u.z,dir);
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
