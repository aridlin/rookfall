// Store the adjustment locally so rotating a phone keeps its extra vertical coverage.
struct CameraFov {
 static constexpr int minimum=-15,maximum=25;
 int offset=0;
 void set(int value){offset=std::clamp(value,minimum,maximum);}
 static int standard(float aspect){return aspect<1?79:65;}
 int degrees(float aspect)const{return standard(aspect)+offset;}
};
static CameraFov cameraFov;

static vec2 cameraRook(){
 if(networkCoop&&roomPartnerVisualReady)return roomPartnerVisual;
 return coopActive&&onlineSeat==1?partnerPosition():vec2(g.x,g.z);
}
// North is fixed on the feed. A soft clearance envelope shortens the boom
// before a blind corner, including obstacles just to the side of the sightline.
struct CeilingRig {
 static constexpr float maxSpeed=7.25f,acceleration=24.f,braking=29.f,radius=.29f;
 static constexpr float legSpacing=2.2f;
 vec2 body{},velocity{},lookPull{};
 vec3 aim{};
 vec2 reachOrigin{};
 float legDistance=0,legPresence=0,gait=0;
 unsigned reachGeneration=0;
 float reachLength=0;
 float reach(){
  const vec2 origin=cameraRook();
  if(reachGeneration==dungeon.generation&&origin==reachOrigin)return reachLength;
  auto c=Dungeon::cell(origin.x,origin.y);float limit=4.15f;
  constexpr float half=Dungeon::tile*.5f;
  for(int z=c.z-4;z<=c.z+5;z++)for(int x=c.x-4;x<=c.x+4;x++){
   if(dungeon.open(x,z))continue;
   float dz=Dungeon::center(z)-origin.y;
   float ahead=std::max(0.f,dz-half-.30f);
   float behind=std::max(0.f,-dz-half-.30f);
   float lateral=std::max(0.f,std::abs(Dungeon::center(x)-origin.x)-half-.50f);
   limit=std::min(limit,ahead+1.65f*std::max(behind,lateral));
  }
  reachGeneration=dungeon.generation;reachOrigin=origin;reachLength=limit;
  return limit;
 }
 static bool clear(vec2 from,vec2 to){
  return dungeon.clear(from.x,from.y,to.x,to.y,radius);
 }
 vec2 perch(vec2 rook,float boom)const{
  vec2 behind=rook+vec2(0,boom);
  return clear(rook,behind)?behind:rook;
 }
 vec2 route(vec2 from)const{
  if(coopActive&&onlineSeat==1)return Dungeon::next(from.x,from.y,guestFlow.distance);
  return dungeon.next(from.x,from.y);
 }
 vec2 crawlTarget(vec2 rook,vec2 desired)const{
  if(clear(body,desired))return desired;
  if(clear(body,rook))return rook;
  // Follow the same floor flow field as the pieces. Ceiling barriers share
  // its walls, so a clear doorway is also a crawlable ceiling passage.
  vec2 waypoint=route(body);
  if(!clear(body,waypoint)){
   auto cell=Dungeon::cell(body.x,body.y);
   return {Dungeon::center(cell.x),Dungeon::center(cell.z)};
  }
  for(int i=0;i<3;++i){
   vec2 next=route(waypoint);
   if(next==waypoint||!clear(body,next))break;
   waypoint=next;
  }
  return waypoint;
 }
 void reset(){
  const vec2 rook=networkCoop&&onlineSeat==1?partnerPosition():vec2(g.x,g.z);
  body=perch(rook,reach());velocity=lookPull={};
  legDistance=legPresence=gait=0;
  aim={rook.x,.69f,rook.y-.24f};
 }
 void step(float dt,bool steady=false){
  const vec2 rook=cameraRook();
  if((coopActive&&onlineSeat==1?guestBuild.castleTime:castleTime)>0&&(coopActive&&onlineSeat==1?guestBuild.castleChain:castleChain).crossed&&!clear(body,rook))reset();
  float boom=reach();
  const vec2 target=crawlTarget(rook,perch(rook,boom)),to=target-body;
  float distance=glm::length(to);
  // Ease down near the perch instead of stepping past it at full speed.
  float speed=std::min(maxSpeed,distance*6.8f);
  vec2 desiredVelocity=distance>.025f?to*(speed/distance):vec2(0);
  vec2 change=desiredVelocity-velocity;
  float changeLength=glm::length(change);
  float limit=(glm::dot(change,velocity)<0?braking:acceleration)*dt;
  if(changeLength>limit)change*=limit/changeLength;
  velocity+=change;
  float pace=glm::length(velocity);
  if(pace>maxSpeed)velocity*=maxSpeed/pace;
  vec2 old=body,end=body+velocity*dt;
  if(clear(body,end))body=end;
  else{
   vec2 across(end.x,body.y);
   if(clear(body,across))body=across;else velocity.x=0;
   vec2 along(body.x,end.y);
   if(clear(body,along))body=along;else velocity.y=0;
  }
  float travel=glm::distance(old,body);
  legDistance+=travel;
  float moving=std::min(travel/(2.2f*dt),1.f);
  legPresence=glm::mix(legPresence,moving,1.f-expf(-dt*12.f));
  gait=steady?0:legPresence*sinf(legDistance*6.f);
  bool room=boom>1.65f&&dungeon.fits(rook.x,rook.y,.62f);
  vec2 rookVelocity=networkCoop&&roomPartnerVisualReady?roomLocalVelocity:coopActive&&onlineSeat==1?guestBuild.walkVelocity:walkVelocity;
  const vec2 anticipation=room&&!steady?glm::clamp(rookVelocity*.065f,vec2(-.24f),vec2(.24f)):vec2(0);
  aim=glm::mix(aim,vec3(rook.x+anticipation.x,.71f,rook.y-.28f+anticipation.y),1-expf(-dt*(room?9.f:15.f)));
  aim.x=glm::clamp(aim.x,rook.x-(room?.46f:.12f),rook.x+(room?.46f:.12f));
  aim.z=glm::clamp(aim.z,rook.y-(room?.66f:.40f),rook.y+(room?.17f:-.13f));
 }
 unsigned footfalls()const{return unsigned((legDistance+.44f)/legSpacing);}
 float drop()const{
  if(!activeEvent(Disturbance::Fallen))return 0;
  // Lift back up near walls so the close camera never buries the rook.
  float ramp=std::min({1.f,(night.age-3.f)*1.6f,33.f-night.age});
  return ramp*std::clamp((glm::distance(cameraRook(),body)-1.2f)*.65f,0.f,1.f);
 }
 vec3 lens()const{return {body.x,3.8f+.008f*gait-drop()*2.94f,body.y};}
 static float fieldOfView(float aspect){return glm::radians(float(cameraFov.degrees(aspect)));}
 vec3 lookTarget(float aspect,vec2 pull)const{
  vec3 eye=lens(),target=aim;
  // At tight horizontal angles the usual look-ahead can push the rook's
  // crown past the edge while rounding a corner. Ease back toward its centre.
  if(aspect<1){
   const float halfWidth=aspect*tanf(fieldOfView(aspect)*.5f);
   const vec2 rook=cameraRook();
   target=glm::mix(aim,vec3(rook.x,1.04f,rook.y),clamp((.38f-halfWidth)*11.f,0,1));
  }
  if(pull!=vec2(0)){
   vec3 forward=glm::normalize(target-eye);
   vec3 right=glm::normalize(glm::cross(forward,vec3(0,0,-1)));
   vec3 up=glm::cross(right,forward);
   float viewHeight=glm::length(target-eye)*tanf(fieldOfView(aspect)*.5f);
   target+=(right*(pull.x*aspect)-up*pull.y)*viewHeight;
  }
  return target;
 }
 mat4 cameraMatrix(float aspect,vec2 pull)const{
  const vec3 eye=lens(),up(0,0,-1),target=lookTarget(aspect,pull);
  const auto& boss=units[kingSlot];
  if((debt.active||field.plate)&&boss.wait<=0&&(boss.hp>0||boss.dead>0)){
   const vec2 rook=cameraRook();
   const vec3 rookCenter(rook.x,.71f,rook.y),bossCenter(boss.x,1.05f,boss.z);
   const vec3 forward=normalize(normalize(rookCenter-eye)+normalize(bossCenter-eye));
   const vec3 pan=pull==vec2(0)?vec3(0):target-lookTarget(aspect,{});
   const vec3 focus=eye+forward*glm::distance(eye,rookCenter)+pan*.64f;
   const mat4 view=glm::lookAt(eye,focus,up);
   float halfAngle=fieldOfView(aspect)*.5f;
   for(vec3 point:{rookCenter,bossCenter}){
    for(float y:{.1f,point==rookCenter?1.32f:2.f}){
     const glm::vec4 p=view*glm::vec4(point.x,y,point.z,1);
     halfAngle=std::max(halfAngle,atan2f(std::max(std::abs(p.x)/aspect,std::abs(p.y))+.34f,-p.z*.84f));
    }
   }
   if(halfAngle<=std::max(glm::radians(47.f),fieldOfView(aspect)*.5f))
    return glm::perspective(2*halfAngle,aspect,.055f,70.f)*view;
  }
  if(aspect<1.1f&&(delivering()||(field.delivery==Delivery::Intercepted&&field.notice>2.65f))){
   // Widen the existing ceiling lens as the wagon crosses the entrance.
   // Preserve the north-up controls and the player's look direction.
   float gap=glm::distance(cameraRook(),convoyRoad().at(field.travelled));
   float proximity=clamp((8-gap)*.25f,0,1)*clamp((1.1f-aspect)*1.8f,0,1);
   if(!delivering())proximity*=clamp((field.notice-2.65f)/.55f,0,1);
   if(proximity>0){
    const float widened=std::min(glm::radians(110.f),fieldOfView(aspect)+glm::radians(22.f)*proximity);
    return glm::perspective(widened,aspect,.055f,70.f)*glm::lookAt(eye,target,up);
   }
  }
  if(drop()>0){
   const vec2 p=cameraRook();
   const vec3 focus=glm::mix(target,vec3(p.x,.78f,p.y),drop());
   return glm::perspective(fieldOfView(aspect),aspect,.055f,70.f)*glm::lookAt(eye,focus,glm::mix(up,vec3(0,1,0),drop()));
  }
  return glm::perspective(fieldOfView(aspect),aspect,.055f,70.f)*glm::lookAt(eye,target,up);
 }
 bool rookInFrame(float aspect,vec2 pull,float inset)const{
  const auto vp=cameraMatrix(aspect,pull);
  auto fits=[&](vec2 center){
   for(float y:{.16f,1.22f}){
    auto point=vp*glm::vec4(center.x,y,center.y,1);
    if(point.w<=0||std::abs(point.x)>inset*point.w||std::abs(point.y)>inset*point.w)return false;
   }
   return true;
  };
  return fits(cameraRook());
 }
 void pullLook(float dt,float aspect,vec2 requested){
  if(requested==vec2(0)&&lookPull==vec2(0))return;
  vec2 target=requested*1.04f;
  if(!rookInFrame(aspect,target,.88f))target={};
  lookPull=glm::mix(lookPull,target,1.f-expf(-dt*(target==vec2(0)?13.f:8.f)));
  if(!rookInFrame(aspect,lookPull,.99f)||glm::dot(lookPull,lookPull)<.00001f)lookPull={};
 }
 mat4 matrix(float aspect)const{return cameraMatrix(aspect,lookPull);}
};
