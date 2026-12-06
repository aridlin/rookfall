// North is fixed on the feed. A soft clearance envelope shortens the boom
// before a blind corner, including obstacles just to the side of the sightline.
struct CeilingRig {
 vec2 body{},from{},to{};vec3 aim{};float stride=1,gait=0;
 vec2 reachOrigin{},previousRook{};
 float legDistance=0,legPresence=0;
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
 void reset(){
  body={g.x,g.z+reach()};
  if(!dungeon.clear(g.x,g.z,body.x,body.y,.29f))body.y=g.z;
  previousRook={g.x,g.z};legDistance=legPresence=0;
  from=to=body;stride=1;gait=0;aim={g.x,.69f,g.z-.24f};
 }
 void step(float dt,bool steady=false){
  const vec2 rook(g.x,g.z);
  float travel=glm::distance(rook,previousRook);
  previousRook=rook;
  legDistance+=travel;
  legPresence=glm::mix(legPresence,travel>.002f?1.f:0.f,1.f-expf(-dt*12.f));
  float boom=reach();vec2 goal(g.x,g.z+boom);
  bool room=boom>1.65f&&dungeon.fits(g.x,g.z,.62f);
  float drift=room?.78f:.18f;
  if(stride>=1&&glm::distance(goal,body)>(room?.82f:.43f)){from=body;to=goal;stride=0;}
  if(stride<1){stride=std::min(1.f,stride+dt*(room?2.45f:4.15f));body=glm::mix(from,to,smooth(0,1,stride));}
  body.x=glm::clamp(body.x,g.x-drift,g.x+drift);
  body.y=glm::clamp(body.y,g.z-(room?.32f:0.f),g.z+boom);
  // Keep the eye on the rook's side of any wall, even mid-stride.
  if(!dungeon.clear(g.x,g.z,body.x,body.y,.29f)){
   body.x=g.x;
   if(!dungeon.clear(g.x,g.z,body.x,body.y,.29f))body.y=g.z;
   from=body;stride=1;
  }
  gait=!steady&&stride<1?sinf(Pi*stride)*sinf(stride*Pi*4):0;
  aim=glm::mix(aim,vec3(g.x,.71f,g.z-.28f),1-expf(-dt*(room?5.7f:15.f)));
  aim.x=glm::clamp(aim.x,g.x-(room?.46f:.12f),g.x+(room?.46f:.12f));
  aim.z=glm::clamp(aim.z,g.z-(room?.66f:.40f),g.z+(room?.17f:-.13f));
 }
 vec3 lens()const{return {body.x,3.8f+.018f*gait,body.y};}
 mat4 matrix(float aspect)const{
  return glm::perspective(glm::radians(aspect<1?79.f:65.f),aspect,.055f,70.f)*
   glm::lookAt(lens(),aim,vec3(.007f*gait,0,-1));
 }
};
