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
 static bool clear(vec2 from,vec2 to){
  return dungeon.clear(from.x,from.y,to.x,to.y,radius);
 }
 vec2 perch(vec2 rook,float boom)const{
  vec2 behind=rook+vec2(0,boom);
  return clear(rook,behind)?behind:rook;
 }
 vec2 crawlTarget(vec2 rook,vec2 desired)const{
  if(clear(body,desired))return desired;
  if(clear(body,rook))return rook;
  // Follow the same floor flow field as the pieces. Ceiling barriers share
  // its walls, so a clear doorway is also a crawlable ceiling passage.
  vec2 waypoint=dungeon.next(body.x,body.y);
  if(!clear(body,waypoint)){
   auto cell=Dungeon::cell(body.x,body.y);
   return {Dungeon::center(cell.x),Dungeon::center(cell.z)};
  }
  for(int i=0;i<3;++i){
   vec2 next=dungeon.next(waypoint.x,waypoint.y);
   if(next==waypoint||!clear(body,next))break;
   waypoint=next;
  }
  return waypoint;
 }
 void reset(){
  const vec2 rook(g.x,g.z);
  body=perch(rook,reach());velocity=lookPull={};
  legDistance=legPresence=gait=0;
  aim={g.x,.69f,g.z-.24f};
 }
 void step(float dt,bool steady=false){
  const vec2 rook(g.x,g.z);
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
  bool room=boom>1.65f&&dungeon.fits(g.x,g.z,.62f);
  aim=glm::mix(aim,vec3(g.x,.71f,g.z-.28f),1-expf(-dt*(room?9.f:15.f)));
  aim.x=glm::clamp(aim.x,g.x-(room?.46f:.12f),g.x+(room?.46f:.12f));
  aim.z=glm::clamp(aim.z,g.z-(room?.66f:.40f),g.z+(room?.17f:-.13f));
 }
 unsigned footfalls()const{return unsigned((legDistance+.44f)/legSpacing);}
 vec3 lens()const{return {body.x,3.8f+.008f*gait,body.y};}
 static float fieldOfView(float aspect){return glm::radians(aspect<1?79.f:65.f);}
 mat4 cameraMatrix(float aspect,vec2 pull)const{
  vec3 eye=lens(),target=aim,upHint(0,0,-1);
  if(coopActive){
   vec2 offset=(partner.position-vec2(g.x,g.z))*.42f;
   target.x+=offset.x;target.z+=offset.y;
  }
  if(pull!=vec2(0)){
   vec3 forward=glm::normalize(aim-eye);
   vec3 right=glm::normalize(glm::cross(forward,upHint));
   vec3 up=glm::cross(right,forward);
   float viewHeight=glm::length(aim-eye)*tanf(fieldOfView(aspect)*.5f);
   target+=(right*(pull.x*aspect)-up*pull.y)*viewHeight;
  }
  return glm::perspective(fieldOfView(aspect),aspect,.055f,70.f)*glm::lookAt(eye,target,upHint);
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
  return fits({g.x,g.z})&&(!coopActive||fits(partner.position));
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
