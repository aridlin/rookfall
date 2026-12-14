#pragma once
// Included inside architecture. Patch only the affected surface in the
// resident mesh. Neither the collision grid nor the span bounds change.
static void breakSurface(Moving& part){
 Mesh patch;
 if(part.kind==Motion::Window){
  for(auto uv:{vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1)}){
   Vertex v(part.center+part.axis*((uv.x*2-1)*part.size)+vec3(0,uv.y*2.51f,0),{part.size,66});
   v.setSpriteCorner(uv);
   patch.push_back(v);
  }
 }else if(part.kind==Motion::Pier){
  // Crumple the two rings nearest the strike, preserving the cap joints.
  const bool steel=industrial(district);
  const auto& circle=unitCircle(8);
  auto at=[&](int i,int row){
   const float y[]={.51f,.79f,1.54f,2.77f};
   vec3 axis(circle[i%8].x,0,circle[i%8].y);
   const float crush=(row==1||row==2)?std::max(0.f,glm::dot(axis,part.damageAxis)):0;
   float r=.54f-(steel?0.f:.10f)*(y[row]-.51f)/2.26f;
   return part.center+axis*(r-.26f*crush)+vec3(0,y[row]+crush*(hash(i%8+row*13)-.5f)*.39f,0);
  };
  for(int row=0;row<3;row++)for(int j=0;j<8;j++){
   const float dot=glm::dot(part.damageAxis,vec3(circle[j].x,0,circle[j].y));
   const float tone=dot>.3f?(row==1?.18f:row==2?.43f:.93f):steel?.50f:.85f;
   quad(patch,at(j,row),at(j,row+1),at(j+1,row+1),at(j+1,row),tone*circle[j].shade,8);
  }
 }else return;
 glBindBuffer(GL_ARRAY_BUFFER,buffers[architectureBuffer]);
 glBufferSubData(GL_ARRAY_BUFFER,part.first*sizeof(Vertex),patch.size()*sizeof(Vertex),patch.data());
}
static bool glassSound=false;
static void breakNear(vec2 at,float radius,float age){
 for(auto& part:mechanisms){
  if(part.broken||part.kind==Motion::Heat||part.kind==Motion::Clock||part.kind==Motion::Scope)continue;
  const bool pier=part.kind==Motion::Pier;
  vec2 normal(-part.axis.z,part.axis.x),center(part.center.x,part.center.z);
  vec2 delta=at-center;
  if(glm::dot(delta,delta)>(radius+1)*(radius+1))continue;
  if(!pier&&glm::dot(delta,normal)<0)continue;
  if(pier)normal=delta/std::max(.01f,glm::length(delta));
  // Test from the room side of the recess, never through an intervening wall.
  const float offset=pier?Dungeon::tile*.55f/std::max(.7f,std::max(fabsf(normal.x),fabsf(normal.y))):part.kind==Motion::Window?.54f:.12f;
  vec2 hit=center+normal*offset;
  if(glm::distance(hit,at)>radius||!dungeon.clear(at.x,at.y,hit.x,hit.y,.028f))continue;
  part.damageAxis={normal.x,0,normal.y};
  part.broken=true;part.brokenAt=g.clock-age;
  if(part.kind==Motion::Window&&age<.13f&&glm::distance(hit,cameraRook())<7.5f)glassSound=true;
  breakSurface(part);
 }
}
static void updateBreaks(){
 glassSound=false;
 // Restore old bomb damage without playing its break animation again.
 const unsigned count=std::min<unsigned>(nextBlow-processedBlows,floorBlows.size());
 for(unsigned i=count;i>0;--i){
  auto& blow=floorBlows[(nextBlow-i)%floorBlows.size()];
  if(blow.generation==dungeon.generation&&blow.reach>=1)breakNear(blow.at,blow.reach,blow.age);
 }
 processedBlows=nextBlow;
 if(loadScars){
  for(auto mark:battleDamage.marks)if(mark)breakNear(blastCenter(mark),bombReach(),2);
  loadScars=false;
 }
}
// Tumbling triangular chips, two short bounces, then rest on a broad face.
// Evaluate the arc directly so pausing or changing cameras never respawns it.
static void chip(Mesh& m,vec3 source,vec3 travel,float age,float size,int seed,bool glass){
 const float lift=.31f+.46f*hash(seed+9);
 const float rise=sqrtf(lift/8.f),flight=rise+sqrtf((std::max(.0f,source.y)+lift)/8.f);
 const float t=std::min(age,flight);
 float y=source.y+8.f*t*(2*rise-t);
 const float bounce=std::clamp(age-flight,0.f,.215f);
 const float skip=std::clamp(age-flight-.215f,0.f,.095f);
 y+=8*(bounce*(.215f-bounce)+skip*(.095f-skip));
 const float slide=t/flight+.82f*bounce+.31f*skip;
 const float spin=hash(seed+5)*2*Pi+slide*7;
 const float flip=(1-smooth(flight-.02f,flight+.21f,age))*sin(age*14+seed);
 const vec3 p=vec3(source.x,.021f+size*.22f+std::max(0.f,y),source.z)+travel*slide;
 const vec3 axis(cosf(spin),0,sinf(spin));
 const vec3 cross(-axis.z*cosf(flip),sinf(flip),axis.x*cosf(flip));
 vec3 a=p-axis*size,b=p+axis*.68f*size,c=p+cross*size*(glass?.54f:.87f);
 vec3 peak=p+vec3(0,size*(glass?.23f:.71f),0);
 tri(m,a,b,peak,.21f,8);tri(m,a,peak,c,.72f,8);tri(m,c,peak,b,.36f,glass&&seed%6==0?6:8);
 if(age<flight)tri(m,{a.x,.016f,a.z},{b.x,.016f,b.z},{c.x,.016f,c.z},.23f,10);
}
static void wreckage(Mesh& m,const Moving& part,vec3 n){
 const bool pane=part.kind==Motion::Window,pier=part.kind==Motion::Pier;
 const float age=accessibilityMode?2.f:std::max(0.f,g.clock-part.brokenAt);
 if(pier)n=part.damageAxis;
 const vec3 right(n.z,0,-n.x);
 const int seed=int(2000*part.phase+part.center.x*73+part.center.z*203);
 const float edge=pier?.72f:pane?.50f:.14f;
 const vec3 origin=part.center+n*edge;
 for(int i=0;i<(pane?15:8);i++){
  const int k=seed+47*i;
  const vec3 v=n*(.19f+.87f*hash(k))+right*((hash(k+2)-.5f)*1.31f);
  vec3 start=origin+right*((hash(k+1)-.5f)*.51f);
  start.y=(pane?1.64f:pier?.63f:1.28f)+hash(k+4)*.68f;
  chip(m,start,v,age,.065f+hash(k+3)*.10f,k,pane);
 }
}
static void drawScars(Mesh& m,const ViewVolume& view){
 for(unsigned i=0;i<floorBlows.size();++i){
  const auto& blow=floorBlows[i];
  if(!blow.reach||blow.generation!=dungeon.generation)continue;
  const vec3 at(blow.at.x,.015f,blow.at.y);
  if(!view.containsSphere(at,2.4f))continue;
  const float age=accessibilityMode?2.f:blow.age;
  const float power=std::min(1.34f,blow.reach*.64f);
  const int seed=int(i)*148;
  const auto& arc=unitCircle(7);
  for(int j=0;j<7;j++){
   int k=seed+j*17;
   vec3 dir(arc[j].x,0,arc[j].y),side(dir.z,0,-dir.x);
   const float d=power*(.35f+.56f*hash(k+2));
   vec3 root=at+dir*.06f;
   vec3 elbow=at+(dir*.47f+side*(hash(k+6)-.5f)*.34f)*d;
   vec3 tip=at+dir*d;
   if(!blow.blast){
    const float w=.044f*power;
    quad(m,root,root+side*w,elbow+side*w*.67f,elbow,.26f,8);
    tri(m,elbow,elbow+side*w*.67f,tip,.29f,8);
    if(j%2==0)tri(m,elbow,elbow+dir*w,elbow+(dir+side)*d*.24f,.43f,8);
   }
   if(j%2&&!blow.blast)continue;
   chip(m,at,dir*d,age,(.043f+.072f*hash(k+1))*power,k,false);
  }
 }
}
