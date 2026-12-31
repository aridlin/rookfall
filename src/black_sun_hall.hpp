#pragma once
// This floor lives outside the run. Only lend the renderer and ceiling rig
// the passage grid while they are working, including during console previews.
namespace passage {
static Dungeon grid;
static CeilingRig boom;
static decltype(g) hero;
static vec2 pace;
static bool baked=false,departed=false;
static constexpr float start=5.4f,threshold=-9.45f;
static constexpr vec3 partner{1.10f,0,-12.45f};
struct Scope {
 void exchange(){
  // The browser uses a small stack. Exchange the fields in place, not via
  // a temporary Dungeon containing every collision cell and flood queue.
  using std::swap;
  swap(dungeon.authored,grid.authored);swap(dungeon.district,grid.district);
  swap(dungeon.roomAt,grid.roomAt);swap(dungeon.encounterAt,grid.encounterAt);
  swap(dungeon.floor,grid.floor);swap(dungeon.blocked,grid.blocked);
  swap(dungeon.distance,grid.distance);swap(dungeon.rooms,grid.rooms);
  swap(dungeon.queue,grid.queue);swap(dungeon.reachable,grid.reachable);
  swap(dungeon.source,grid.source);swap(dungeon.links,grid.links);
  swap(dungeon.generation,grid.generation);swap(dungeon.randomState,grid.randomState);
  swap(g,hero);swap(walkVelocity,pace);
 }
 Scope(){exchange();}
 ~Scope(){exchange();}
};
static void carve(int left,int right,int north,int south){
 for(int z=north;z<=south;z++)for(int x=left;x<=right;x++)grid.carve(x+24,z+24);
}
static void bake(){
 // Use the ordinary floor lighting, wall runs and portal visibility graph.
 // There are no reinforcement doors on this grid. Preserve every queued
 // wave from the dungeon we might return to.
 auto doors=std::move(enemyDoors);
 enemyDoors.clear();
 const auto gen=enemyDoorGeneration;
 enemyDoorGeneration=dungeon.generation;
 floorLight::bake(FloorTheme::CrownVault);
 architecture::build(FloorTheme::CrownVault);
 architecture::upload();
 enemyDoors=std::move(doors);enemyDoorGeneration=gen;
 mapMesh.clear();
 constexpr float tile=Dungeon::tile;
 for(int z=1;z<Dungeon::side-1;++z)for(int x=1;x<Dungeon::side-1;++x){
  if(!dungeon.open(x,z))continue;
  const float a=Dungeon::center(x)-tile*.5f,b=Dungeon::center(z)-tile*.5f;
  floorSections::panel(mapMesh,a,a+tile,b,b+tile,0,1,12);
 }
 quad(mapMesh,{-12,4.2f,-20},{12,4.2f,-20},{12,4.2f,14},{-12,4.2f,14},.42f,65);
 glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);
 glBufferData(GL_ARRAY_BUFFER,mapMesh.size()*sizeof(Vertex),mapMesh.data(),GL_STATIC_DRAW);
 drawnGeneration=dungeon.generation;worldUploadNeeded=true;baked=true;
}
static void landing(Mesh& m){
 // The lit lift remains available even after walking partway into the tunnel.
 for(float side:{-1.f,1.f}){
  ::box(m,{4.48f,1.34f,start+side*.48f},{.12f,2.68f,.95f},1,15);
  ::box(m,{4.35f,1.3f,start+side*.48f},{.04f,.085f,.94f},1,6);
  ::box(m,{4.36f,1.41f,start+side*1.04f},{.34f,2.82f,.16f},1,7);
  ::box(m,{3.68f,.015f,start+side*.93f},{1.78f,.026f,.075f},1,6);
 }
 ::box(m,{4.35f,2.79f,start},{.35f,.2f,2.28f},1,7);
 ::box(m,{4.15f,2.79f,start},{.075f,.058f,1.5f},1,6);
 for(int i=0;i<3;i++){
  float x=2.63f+.34f*i;
  for(float s:{-1.f,1.f})
   quad(m,{x,.031f,start+s*.34f},{x+.12f,.031f,start+s*.34f},
          {x+.33f,.031f,start},{x+.21f,.031f,start},1,red);
 }
}
static CounterRoomCamera view(bool talking){
 float aspect=float(fw)/fh;
 vec3 eye=boom.lens(),target=boom.lookTarget(aspect,boom.lookPull);
 float fov=CeilingRig::fieldOfView(aspect);
 if(!talking){
  // Let the player see the unlit passage over the piece from spawn.
  // Lift back to the standard ceiling rig near a wall or a blind corner.
  float low=smooth(2.f,3.8f,glm::distance(boom.body,vec2(g.x,g.z)));
  eye.y=glm::mix(eye.y,2.21f,low);
  target.y=glm::mix(target.y,1.45f,low);
 }
 if(talking){
  float distance=std::max(3.65f,3.8f/aspect);
  eye={0,1.94f,-12.2f+distance};
  target={0,1.43f,-12.2f};
  fov=glm::radians(49.f);
 }
 const auto toward=glm::normalize(eye-target);
 const auto right=glm::normalize(glm::cross(vec3(0,0,-1),toward));
 const auto up=glm::cross(toward,right);
 return {eye,right,up,toward,glm::perspective(fov,aspect,.055f,70.f)*glm::lookAt(eye,target,up)};
}
static bool gamepad(){
#if defined(__EMSCRIPTEN__) && defined(EM_ASM_INT)
 return EM_ASM_INT({return !!(navigator.getGamepads && Array.from(navigator.getGamepads()).some(function(p){return p && p.mapping==="standard";}));})!=0;
#elif defined(SDL_MAJOR_VERSION) && !defined(__ANDROID__)
 for(int i=0;i<SDL_NumJoysticks();++i)if(SDL_IsGameController(i))return true;
#endif
 return padTravel[0]!=vec2(0);
}
static void hint(){
 float w=std::min(uw-10,286.f),top=uh-25;
 const char* text=gamepad()?"LEFT STICK   UP TO ENTER   /   RIGHT TO EXIT":touch?"DRAG UP TO ENTER   /   RIGHT TO EXIT":"W  ENTER TUNNEL      D  EXIT";
 float k=std::min(1.37f,(w-12)/std::max(1.f,literalWidth(text,1)));
 rect((uw-w)*.5f,top,w,20,black);
 literalLabel((uw-literalWidth(text,k))*.5f,top+5,text,k,paper);
}
} // namespace passage
static void passageBegin(){
 using namespace passage;
 grid.source=-1;grid.floor.fill(0);
 grid.generation=dungeon.generation^0x40000000u;
 grid.authored=true;grid.roomAt.fill(-1);
 for(auto& room:grid.rooms)room={{24,28},2,2,Dungeon::Role::Entrance};
 carve(-3,3,3,8);carve(-1,1,-7,2);carve(-4,4,-12,-7);
 grid.rebuildClearance();grid.updateFlow(0,start);
 hero=g;hero.x=0;hero.z=start;hero.heading=Pi;hero.hp=g.hp>0?g.hp:float(court.maxHP());
 hero.phase=3;hero.serial=0;hero.dirX=0;hero.dirZ=-1;
 pace={};boom={};baked=departed=false;
 Scope use;boom.reset();
}
static float passageStep(float dt,vec2 movement){
 using namespace passage;
 Scope use;
 auto slide=[](float& x,float& z,float dx,float dz,float r){
  if(dungeon.fits(x+dx,z,r))x+=dx;
  if(dungeon.fits(x,z+dz,r))z+=dz;
 };
 for(float left=std::min(dt,.1f);left>.00001f;){
  float frame=std::min(left,1.f/60.f);left-=frame;
  walkRook(g.x,g.z,walkVelocity,movement,ranks[Boots],frame,slide,rolePace(activeRole(),movement));
  if(glm::dot(walkVelocity,walkVelocity)>.001f){
   g.heading=atan2f(walkVelocity.x,walkVelocity.y);
   g.dirX=sinf(g.heading);g.dirZ=cosf(g.heading);
  }
  g.clock+=frame;
  dungeon.updateFlow(g.x,g.z);
  boom.step(frame,accessibilityMode);
 }
 if(glm::distance(vec2(g.x,g.z),vec2(0,start))>.28f)departed=true;
 return std::clamp((start-g.z)/(start-threshold),0.f,1.f);
}
static bool normalExit(){
 return passage::hero.x>3.64f&&fabsf(passage::hero.z-passage::start)<.88f;
}
static void passageEnd(){
 if(passage::baked){drawnGeneration=~dungeon.generation;worldUploadNeeded=true;}
 passage::baked=false;
}
static void passagePaint(){
 using namespace passage;
 Scope use;
 const bool talking=page>=0;
 float reveal=talking?(page==0?smooth(.0f,.59f,age):1.f):0.f;
 glViewport(0,0,fw,fh);glClearColor(0,0,0,1);
 glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 buttons.clear();clearUi();usePalette();
 if(!baked)bake();
 const auto camera=view(talking);
 const auto& vp=camera.vp;const auto eye=camera.eye;
 spriteRight=camera.right;
 setThemeEye(eye);
 glEnable(GL_DEPTH_TEST);
 drawDungeonMap(vp,eye,true);
 Mesh solids,sprites;
 if(talking){
  g.x=-1.1f;g.z=-12.1f;g.heading=1.36f;walkVelocity={};
  g.dirX=sinf(g.heading);g.dirZ=cosf(g.heading);
  contact(solids,partner+vec3(0,.01f,0),.48f);
 }else landing(solids);
 vec3 foot={g.x,0,g.z};
 auto pose=combatMotion::fighter(false,walkVelocity);
 contact(solids,foot+vec3(0,.01f,0),.54f);
 combatMotion::shadow(solids,foot,1.42f,.44f,pose);
 const int look=equippedRook(),actor=playerActor(displayedRole(),rookActor(look));
 const int frame=actor==visitor::fish&&glm::dot(walkVelocity,walkVelocity)>.08f?visitor::stride(g.clock*12.f):0;
 piece(sprites,foot+pose.shift,eye,g.heading+pose.turn,actor,PieceSize::Rook,pose.lean,
       runRookMaterial(look),fractureStage(g.hp,float(court.maxHP())),pose.press,1,frame);
 if(!talking){
  activeCards.fill(0);
  drawRunWeapons(solids,foot+pose.shift*.56f,eye,ViewVolume(vp),false);
 }
 useFlatInk(vp);drawMesh(1,solids);
 if(!talking)drawCards(true);
 glUseProgram(prog);
 glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));
 glUniform3fv(uEye,1,glm::value_ptr(eye));
 drawMesh(4,sprites);
 if(!talking){
  // Ordered ink curtains in world space. Passing them shades the piece
  // with the paving. Turning back restores light along the very same path.
  solids.clear();
  for(int i=0;i<=28;++i){
   float z=3.25f-.42f*i;
   quad(solids,{-2.19f,0,z},{2.19f,0,z},{2.19f,4.2f,z},{-2.19f,4.2f,z},
        .09f+.91f*smooth(0.f,22.f,float(i)),10);
  }
  useFlatInk(vp);glUniform1i(mapDark,0);drawMesh(1,solids);
 }
 glDisable(GL_DEPTH_TEST);
 useFlatInk(glm::ortho(0.f,uw,uh,0.f));glUniform1i(mapDark,0);
 if(talking)encounter(camera,foot,partner,reveal);
 else if(!departed)hint();
 float fade=talking?1-reveal:smooth(5.5f,-threshold,-g.z);
 if(fade>0)inkMask(0,0,uw,uh,fade,10);
 drawIndexedUi(2,uploadUi(2));clearUi();glUniform1i(mapDark,darkMode);glUseProgram(prog);
}
