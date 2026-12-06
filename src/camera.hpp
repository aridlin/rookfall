// The boom can fall back along the hall when its usual view is blocked.
struct CeilingRig {
 vec2 body{},from{},to{};vec3 aim{};float stride=1,gait=0;
 vec2 reachOrigin{},lastPosition{},lastMotion{0,-1},boomDirection{0,1},overheadLook{0,-1};
 unsigned reachGeneration=0;
 float reachLength=0;
 float reach(){
  vec2 origin(g.x,g.z);
  if(reachGeneration==dungeon.generation&&origin==reachOrigin)return reachLength;
  auto c=Dungeon::cell(g.x,g.z);float limit=4.15f;
  constexpr float half=Dungeon::tile*.5f;
  for(int z=c.z-4;z<=c.z+5;z++)for(int x=c.x-4;x<=c.x+4;x++){
   if(dungeon.open(x,z))continue;
   float dz=Dungeon::center(z)-g.z;
   float ahead=std::max(0.f,dz-half-.30f);
   float behind=std::max(0.f,-dz-half-.30f);
   float lateral=std::max(0.f,std::abs(Dungeon::center(x)-g.x)-half-.50f);
   limit=std::min(limit,ahead+1.65f*std::max(behind,lateral));
  }
  reachGeneration=dungeon.generation;reachOrigin=origin;reachLength=limit;
  return limit;
 }
 vec2 clearBoom(vec2 origin,vec2 offset) const{
  auto clear=[&](float fraction){
   vec2 end=origin+offset*fraction;
   return dungeon.clear(origin.x,origin.y,end.x,end.y,.29f);
  };
  if(clear(1.f))return offset;
  float lo=0.f,hi=1.f;
  for(int i=0;i<6;++i){
   float mid=(lo+hi)*.5f;
   if(clear(mid))lo=mid;else hi=mid;
  }
  return offset*lo;
 }
 vec2 preferredBoom(vec2 origin,float normal){
  const vec2 south(0,1);
  // Return to the usual angle only once it has enough space to stay there.
  if(normal>=(boomDirection==south?2.05f:2.72f)){
   boomDirection=south;return clearBoom(origin,south*normal);
  }
  vec2 best=clearBoom(origin,south*normal),direction=south;
  float bestScore=glm::length(best);
  const vec2 alternatives[]={{1,0},{-1,0},{0,-1}};
  for(vec2 candidate:alternatives){
   vec2 offset=clearBoom(origin,candidate*4.05f);
   float length=glm::length(offset);
   if(length<1.46f)continue;
   float score=length-.70f*glm::dot(lastMotion,candidate)+.52f*glm::dot(boomDirection,candidate);
   if(score>bestScore){bestScore=score;best=offset;direction=candidate;}
  }
  boomDirection=direction;
  return best;
 }
 void reset(){
  const vec2 origin(g.x,g.z);
  lastPosition=origin;lastMotion={0,-1};boomDirection={0,1};
  body=origin+preferredBoom(origin,reach());
  from=to=body;stride=1;gait=0;aim={g.x,.69f,g.z-.24f};
  overheadLook={0,-1}; rememberLook();
 }
 void step(float dt,bool steady=false){
  const vec2 origin(g.x,g.z),delta=origin-lastPosition;
  lastPosition=origin;
  if(glm::dot(delta,delta)>.0001f)lastMotion=glm::normalize(delta);
  float standard=reach();
  const vec2 boom=preferredBoom(origin,standard),goal=origin+boom;
  bool room=standard>2.65f&&dungeon.fits(g.x,g.z,.62f);
  if(stride>=1&&glm::distance(goal,body)>(room?.82f:.43f)){from=body;to=goal;stride=0;}
  if(stride<1){stride=std::min(1.f,stride+dt*(room?2.45f:4.15f));body=glm::mix(from,to,smooth(0,1,stride));}
  // Clip the current path before a wall, then let the next stride settle
  // on the available hallway sightline.
  vec2 offset=body-origin;
  float distance=glm::length(offset);
  constexpr float maxLag=4.26f;
  if(distance>maxLag)offset*=maxLag/distance;
  vec2 safe=clearBoom(origin,offset);
  body=origin+safe;
  if(safe!=offset){from=body;stride=1;}
  gait=!steady&&stride<1?sinf(Pi*stride)*sinf(stride*Pi*4):0;
  aim=glm::mix(aim,vec3(g.x,.71f,g.z-.28f),1-expf(-dt*(room?5.7f:15.f)));
  aim.x=glm::clamp(aim.x,g.x-(room?.46f:.12f),g.x+(room?.46f:.12f));
  aim.z=glm::clamp(aim.z,g.z-(room?.66f:.40f),g.z+(room?.17f:-.13f));
  rememberLook();
 }
 void rememberLook(){
  vec2 ground=vec2(aim.x,aim.z)-body;
  if(glm::dot(ground,ground)>.55f*.55f)overheadLook=glm::normalize(ground);
 }
 vec2 groundForward()const{return overheadLook;}
 vec2 screenVector(vec2 direction)const{
  return {glm::dot(direction,vec2(-overheadLook.y,overheadLook.x)),
          -glm::dot(direction,overheadLook)};
 }
 vec3 lens()const{return {body.x,3.8f+.018f*gait,body.y};}
 mat4 matrix(float aspect)const{
  return glm::perspective(glm::radians(aspect<1?79.f:65.f),aspect,.055f,70.f)*
   glm::lookAt(lens(),aim,vec3(overheadLook.x,0,overheadLook.y)+vec3(.007f*gait,0,0));
 }
};
