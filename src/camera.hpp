// North is fixed on the feed. A soft clearance envelope shortens the boom
// before a blind corner, including obstacles just to the side of the sightline.
struct CeilingRig {
 vec2 body{},from{},to{};vec3 aim{};float stride=1,gait=0;
 static float reach(){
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
  return limit;
 }
 void reset(){body=from=to={g.x,g.z+reach()};stride=1;gait=0;aim={g.x,.69f,g.z-.24f};}
 void step(float dt){
  float boom=reach();vec2 goal(g.x,g.z+boom);
  if(stride>=1&&glm::distance(goal,body)>.47f){from=body;to=goal;stride=0;}
  if(stride<1){stride=std::min(1.f,stride+dt*3.1f);body=glm::mix(from,to,smooth(0,1,stride));}
  body.x=glm::clamp(body.x,g.x-.16f,g.x+.16f);
  body.y=glm::clamp(body.y,g.z,g.z+boom);
  // A diagonal can still graze a tile at the extreme wall-hugging limit.
  if(!dungeon.clear(g.x,g.z,body.x,body.y,.28f))body.x=g.x;
  gait=stride<1?sinf(Pi*stride)*sinf(stride*Pi*4):0;
  aim=glm::mix(aim,vec3(g.x,.71f,g.z-.28f),1-expf(-dt*16.f));
  aim.x=glm::clamp(aim.x,g.x-.08f,g.x+.08f);
  aim.z=glm::clamp(aim.z,g.z-.38f,g.z-.15f);
 }
 vec3 lens()const{return {body.x,3.8f+.018f*gait,body.y};}
 mat4 matrix(float aspect)const{
  return glm::perspective(glm::radians(aspect<1?79.f:65.f),aspect,.055f,70.f)*
   glm::lookAt(lens(),aim,vec3(.007f*gait,0,-1));
 }
};
