// Pick a clear side of the hallway, then stay on it until the boom has been
// obstructed for several steps. Sweep the boom around the rook when changing sides.
struct CeilingRig {
 vec2 body{},anchor{},lastPosition{};
 vec3 aim{};
 float yaw=0,targetYaw=0,boomLength=0,blockedFor=0,switchWait=0,legDistance=0,legPresence=0,gait=0;
 static constexpr float boomLimit=4.05f,turnRate=1.65f;
 static vec2 direction(float angle){return {sinf(angle),cosf(angle)};}
 static float clearedLength(vec2 origin,vec2 along,float limit){
  auto clear=[&](float length){
   vec2 end=origin+along*length;
   return dungeon.clear(origin.x,origin.y,end.x,end.y,.29f);
  };
  if(clear(limit))return limit;
  float lo=0.f,hi=limit;
  for(int i=0;i<6;++i){
   float mid=(lo+hi)*.5f;
   if(clear(mid))lo=mid;else hi=mid;
  }
  return lo;
 }
 static vec2 safeOffset(vec2 origin,vec2 offset){
  float length=glm::length(offset);
  if(length<.001f)return {};
  vec2 heading=offset/length;
  return heading*clearedLength(origin,heading,length);
 }
 static float chooseSide(vec2 origin,float facing){
  float bestAngle=facing,bestScore=clearedLength(origin,direction(facing),boomLimit)+.55f;
  for(float angle:{0.f,Pi*.5f,-Pi*.5f,Pi}){
   float range=clearedLength(origin,direction(angle),boomLimit);
   if(range<2.1f)continue;
   float turn=std::abs(std::remainder(angle-facing,2*Pi));
   float score=range-.36f*turn;
   if(score>bestScore){bestAngle=angle;bestScore=score;}
  }
  return bestAngle;
 }
 void reset(){
  const vec2 rook(g.x,g.z);
  anchor=lastPosition=rook;
  blockedFor=switchWait=legDistance=legPresence=gait=0;
  targetYaw=clearedLength(rook,{0,1},2.4f)>=2.4f?0.f:chooseSide(rook,0.f);
  yaw=targetYaw;
  vec2 out=direction(yaw);
  boomLength=clearedLength(rook,out,boomLimit);
  body=rook+out*boomLength;
  aim={g.x-out.x*.23f,.69f,g.z-out.y*.23f};
 }
 void step(float dt,bool steady=false){
  const vec2 rook(g.x,g.z),delta=rook-lastPosition;
  lastPosition=rook;
  float travel=glm::length(delta);
  legDistance+=travel;
  legPresence=glm::mix(legPresence,travel>.002f?1.f:0.f,1.f-expf(-dt*12.f));
  switchWait=std::max(0.f,switchWait-dt);
  float oldTurn=std::remainder(targetYaw-yaw,2*Pi);
  bool settled=std::abs(oldTurn)<.04f;
  if(settled&&switchWait==0&&clearedLength(rook,direction(targetYaw),1.42f)<1.40f)
   blockedFor+=dt;
  else blockedFor=0;
  if(blockedFor>.32f){
   targetYaw=chooseSide(rook,targetYaw);
   blockedFor=0;switchWait=.72f;
  }
  float turn=std::remainder(targetYaw-yaw,2*Pi);
  yaw=std::remainder(yaw+std::clamp(turn,-turnRate*dt,turnRate*dt),2*Pi);
  const vec2 out=direction(yaw),forward=-out;
  float clear=clearedLength(rook,out,boomLimit),wanted=clear;
  if(travel>.009f){
   vec2 ahead=rook+delta*(.39f/travel);
   if(dungeon.fits(ahead.x,ahead.y,.40f))wanted=std::min(wanted,clearedLength(ahead,out,boomLimit)+.23f);
  }
  const float change=wanted-boomLength;
  boomLength=std::min(clear,boomLength+std::clamp(change,-6.8f*dt,3.8f*dt));
  anchor=glm::mix(anchor,rook,1.f-expf(-dt*7.7f));
  vec2 lag=anchor-rook;
  float lagLength=glm::length(lag);
  const float lagCap=clear>1.8f?.43f:.20f;
  if(lagLength>lagCap)lag*=lagCap/lagLength;
  anchor=rook+lag;
  body=rook+safeOffset(rook,out*boomLength+lag);
  vec2 target=rook+forward*.23f;
  aim=glm::mix(aim,vec3(target.x,.71f,target.y),1.f-expf(-dt*12.f));
  vec2 offset=vec2(aim.x,aim.z)-rook;
  float gap=glm::length(offset);
  if(gap>.39f){offset*=.39f/gap;aim.x=rook.x+offset.x;aim.z=rook.y+offset.y;}
  gait=steady?0.f:std::min(travel*24.f,1.f)*sinf(legDistance*6.f);
 }
 vec2 groundForward()const{return -direction(yaw);}
 vec2 screenVector(vec2 direction)const{
  vec2 forward=groundForward();
  return {glm::dot(direction,vec2(-forward.y,forward.x)),-glm::dot(direction,forward)};
 }
 vec3 lens()const{return {body.x,3.8f+.008f*gait,body.y};}
 mat4 matrix(float aspect)const{
  vec2 forward=groundForward();
  return glm::perspective(glm::radians(aspect<1?79.f:65.f),aspect,.055f,70.f)*
   glm::lookAt(lens(),aim,vec3(forward.x,0,forward.y));
 }
};
