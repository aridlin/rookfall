#define ROOK_BENCH
#include "src/app.cpp"
#include <EGL/egl.h>
#include <EGL/eglext.h>
// Exercise a fixed crowded room, volleys and a fresh hit-stop together.
static void stageCrowd(){
 g.x=g.z=0;g.inv=1.f;g.xp=0;g.weapon=Cards;g.serial=1;
 court.floor=6;court.summoned=true;court.kingHealth=88;court.timer=.5f;court.warning=0;
 for(int i=0;i<N;i++){
  float angle=i*2.39996323f,radius=1.05f+.059f*i;
  auto& unit=units[i];unit={};unit.x=radius*cosf(angle);unit.z=radius*sinf(angle);
  unit.kind=i==kingSlot?4:i%4;unit.hp=i==kingSlot?88:9;unit.dust=.52f;
 }
 for(int i=0;i<P;i++){
  float angle=i*2.39996323f;
  shots[i]={0,0,6*cosf(angle),6*sinf(angle),1.2f,2,2,0};
 }
 flashAge=0;latched=false;rig.reset();
#ifndef ROOK_BENCH_LEGACY
 hammerContact[0]={{g.x,.68f,g.z+1.6f},{0,1},0,++nextHammerContact,false,true};
#else
 hammerImpact=true;
#endif
}

// A cycle measures a simultaneous crowd capture and a later isolated boss
// defeat. The pose and damage calls are identical across the two revisions.
constexpr int captureCycle=96,crowdCaptureTick=8,bossCaptureTick=34;
static void stageCaptures(int cycle){
 start(Hammer,707);
 const auto center=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(center.x);g.z=Dungeon::center(center.z);
 g.inv=2;g.goal=1.e6f;g.phase=5;g.serial=0;cool[Hammer]=100;
 spawn=100;resetEnemyDoors();resetHit();flashAge=10;
#ifdef ROOK_BENCH_LEGACY
 hammerImpact=false;
#endif
 // Rotate through the four fighting monarchs. The Arbiter has a puzzle exit.
 constexpr int phases[]={0,-1,-3,-4};
 auto& king=units[kingSlot];king={};king.kind=4;king.phase=phases[cycle%4];
 king.x=g.x+.63f;king.z=g.z-1.92f;king.hp=king.maxHp=92;
 court.floor=1-int(king.phase);court.summoned=true;court.kingHealth=92;
 court.issued=court.quota();court.arrival=0;court.timer=100;
 for(int slot=0;slot<kingSlot;++slot){
  auto& unit=units[slot];unit={};unit.kind=slot%4;unit.hp=unit.maxHp=12;
  const float angle=slot*2.39996323f,radius=.75f+slot*.048f;
  unit.x=g.x+radius*std::cos(angle);unit.z=g.z+radius*std::sin(angle);
  unit.stun=1;unit.wait=2;
 }
 units[0].x=g.x;units[0].z=g.z+1.12f;
 dungeon.updateFlow(g.x,g.z);rig.reset();show(Screen::Play);
}
static void forceCaptures(int phase){
 if(phase!=crowdCaptureTick&&phase!=bossCaptureTick)return;
 if(phase==crowdCaptureTick){
  for(int slot=1;slot<kingSlot;++slot){
   auto& unit=units[slot];
   const vec2 gap(unit.x-g.x,unit.z-g.z);
   const vec2 direction=gap/std::max(.01f,glm::length(gap));
   damage(unit,1000,direction.x,direction.y,4.f,1.f);
  }
 }
 // The final ordinary piece and the boss die on an actual hammer contact.
 // This measures both the simulation's lethal path and its presentation.
 auto& target=units[phase==crowdCaptureTick?0:kingSlot];
 target.hp=1;target.y=0;
 const vec2 gap(target.x-g.x,target.z-g.z),aim=gap/std::max(.01f,glm::length(gap));
 attack(Hammer,aim.x,aim.y);g.phase=.22f;
}

// Separate stress case: four commissioned weapons, a bank, an Arc lock and a
// triggered bomb in the same fixed-size crowd. Keep the legacy stress fixture
// for comparing identical workloads across revisions.
#ifndef ROOK_BENCH_LEGACY
static void equipStressArsenal(){
 g.levels[Cards]=5;g.levels[Hammer]=5;
 ranks[ArcLance]=4;ranks[Bomb]=3;ranks[GrandArsenal]=1;
 ranks[Overclock]=1;ranks[PileDriver]=1;ranks[ArcBridge]=1;
 ranks[SplitDeck]=2;ranks[Piercing]=2;ranks[BellowsBomb]=1;
 for(int slot:{int(Hammer),int(Cards),int(ArcSlot),int(BombSlot)})mastery.preset(slot);
 for(auto& unit:units)unit.maxHp=unit.hp;
 for(auto& cooldown:cool)cooldown=0;
 bomb={};
 throwBomb({1,0});
}
#endif

int main(int argc,char** argv){
 if(argc<2){fprintf(stderr,"Usage: %s DRM_DEVICE_OR_SURFACELESS [TRACE.csv] [graph] [stress|arsenal|deaths] [short]\n",argv[0]);return 1;}
 bool graph=false,stress=false,arsenal=false,deaths=false,shortRun=false;
 for(int i=3;i<argc;i++){
  auto option=std::string(argv[i]);
  if(option=="graph"||option=="overlay")graph=true;
  else if(option=="stress")stress=true;
  else if(option=="short")shortRun=true;
  else if(option=="deaths")stress=deaths=true;
#ifndef ROOK_BENCH_LEGACY
  else if(option=="arsenal"){stress=true;arsenal=true;}
#endif
  else{fprintf(stderr,"Unknown option %s\n",argv[i]);return 1;}
 }
 const int width=stress?1920:1280,height=stress?1080:720;
 auto platform=(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
 if(!platform)return 1;
 EGLDisplay d=EGL_NO_DISPLAY;
 if(std::strcmp(argv[1],"surfaceless")==0){
  d=platform(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
 }else{
  auto enumerate=(PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
  auto info=(PFNEGLQUERYDEVICESTRINGEXTPROC)eglGetProcAddress("eglQueryDeviceStringEXT");
  EGLDeviceEXT devices[16];
  int count=0;
  if(!enumerate||!info||!enumerate(16,devices,&count))return 1;
  for(int i=0;i<count;i++){
   const char* path=info(devices[i],EGL_DRM_DEVICE_FILE_EXT);
   if(path&&std::strcmp(path,argv[1])==0){
    d=platform(EGL_PLATFORM_DEVICE_EXT,devices[i],nullptr);
    break;
   }
  }
 }
 if(d==EGL_NO_DISPLAY||!eglInitialize(d,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return 2;
 EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_DEPTH_SIZE,24,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig cfg;EGLint configCount=0;if(!eglChooseConfig(d,attrs,&cfg,1,&configCount)||!configCount)return 3;
 EGLint surf[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE},ctxAttr[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 auto surface=eglCreatePbufferSurface(d,cfg,surf);auto ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxAttr);
 if(!eglMakeCurrent(d,surface,surface,ctx))return 4;
 const char* gpu=(const char*)glGetString(GL_RENDERER);printf("%s\n",gpu);
 resizeGame(width,height);initGame();start(0,707);rig.reset();show(Screen::Play);sound=false;
 std::ofstream trace;if(argc>2&&std::strcmp(argv[2],"-")!=0){trace.open(argv[2]);if(!trace)return 5;trace<<"frame,sim_ms,submit_ms,wait_ms,complete_ms,king,damage,draws,triangles,playing,impact\n";}
 perf.enabled=graph;
 std::vector<double> times,cpu;
 int impacts=0,upgrades=0,highestTriangles=0,playFrames=0,crowdDeaths=0,royalDeaths=0;
 for(int i=0;i<(shortRun?600:stress?1800:2520);i++){
  if(screen==Screen::Evolution)selectForm(1);
  if(screen==Screen::Upgrade){
   int choice=0;for(int id:{Cards,Hammer,Chair}){auto it=std::find(offers,offers+3,id);if(it!=offers+3){choice=it-offers;break;}}
   pick(choice);++upgrades;show(Screen::Play);
  }
  // A repeated invoke resets the iris before it can commit the next floor.
  if(irisDuration==0){
   if(screen==Screen::Promotion)invoke(0);
   if(screen==Screen::Counter)invoke(6);
  }
  if(screen==Screen::Over||screen==Screen::Victory||screen==Screen::Puzzle){
   irisDuration=0;irisMidpoint=nullptr;
   start(0,707);rig.reset();show(Screen::Play);
  }
  std::fill(keys,keys+4,false);
  if(deaths){
   if(i%captureCycle==0)stageCaptures(i/captureCycle);
  }else if(stress){
   if(i%45==0){
    stageCrowd();
#ifndef ROOK_BENCH_LEGACY
    if(arsenal)equipStressArsenal();
#endif
   }
  }else{
   const Drop* goal=nullptr;float closest=1e6f;
   for(const auto& d:drops){
    if((d.type==Loot::Repair&&g.hp==court.maxHP())||!dungeon.clear(g.x,g.z,d.x,d.z,.12f))continue;
    float cost=std::hypot(d.x-g.x,d.z-g.z)-(d.type==Loot::Crown?100:d.type==Loot::Seal?20:0);
    if(cost<closest){closest=cost;goal=&d;}
   }
   if(goal&&(!court.summoned||court.defeated||g.hp<=2)){
    float dx=goal->x-g.x,dz=goal->z-g.z;keys[0]=dx<-.27f;keys[1]=dx>.27f;keys[2]=dz<-.27f;keys[3]=dz>.27f;
   }
  }
  const int phase=i%captureCycle;
  const int killsBefore=int(g.kills);
  auto t=std::chrono::steady_clock::now();
  if(deaths)forceCaptures(phase);
  tickFrame(1.f/60);auto updated=std::chrono::steady_clock::now();
  render();auto submitted=std::chrono::steady_clock::now();glFinish();auto done=std::chrono::steady_clock::now();
  if(deaths&&i>=120){
   const int captured=int(g.kills)-killsBefore;
   if(phase==crowdCaptureTick)crowdDeaths+=captured;
   if(phase==bossCaptureTick)royalDeaths+=captured;
  }
  auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
  perf.add({1000.f/60,float(ms(t,updated)),float(ms(updated,submitted)),perf.calls,perf.triangles});
#ifdef ROOK_BENCH_LEGACY
  const bool hitFrame=hasHammerImpact()&&impactAge()<.082f;
#else
  const bool hitFrame=hasHammerImpact();
#endif
  if(i>=120&&trace)trace<<i-120<<','<<ms(t,updated)<<','<<ms(updated,submitted)<<','<<ms(submitted,done)<<','<<ms(t,done)<<','<<(court.summoned&&!court.defeated)<<','<<court.hits<<','<<perf.calls<<','<<perf.triangles<<','<<(screen==Screen::Play&&irisDuration==0)<<','<<hitFrame<<'\n';
  if(i>=120){
   playFrames+=screen==Screen::Play&&irisDuration==0;
   times.push_back(ms(t,done));
   cpu.push_back(ms(t,submitted));
   impacts+=hitFrame;
   highestTriangles=std::max(highestTriangles,perf.triangles);
  }
 }
 auto report=[](const char* title,std::vector<double>& values){
  std::sort(values.begin(),values.end());
  printf("%s median %.3f ms / p95 %.3f ms / p99 %.3f ms\n",title,
   values[values.size()/2],values[values.size()*95/100],values[values.size()*99/100]);
 };
 printf("%zu frames / %d x %d / %s / %d peak triangles / %d impact frames / %d upgrades\n",
  times.size(),width,height,graph?"graph on":"graph off",highestTriangles,impacts,upgrades);
 printf("%d timed gameplay frames outside iris transitions\n",playFrames);
 if(arsenal)puts("Four-weapon Grand Arsenal stress fixture");
 if(deaths){
  printf("Timed lethal events: %d ordinary, %d bosses\n",crowdDeaths,royalDeaths);
  if(shortRun&&(crowdDeaths!=5*kingSlot||royalDeaths!=5))return 7;
 }
 report("CPU simulation and submission",cpu);
 report("CPU + GPU completion",times);
 if(glGetError()!=0)return 5;
 // Isolate the hidden-rook pass on a forced overlap and compare actual rasterized pixels.
 auto checkOutline=[&](bool overlap){
  start(0,707);for(auto &u:units)u={};
  if(overlap){auto &u=units[0];u.hp=2;u.kind=3;u.z=.58f;u.y=.66f;}
  rig.reset();show(Screen::Play);flashAge=10;render(); 
  mat4 vp=rig.matrix(float(fw)/fh);vec3 eye=rig.lens();
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(uEye,1,glm::value_ptr(eye));
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
  drawMesh(0,mapMesh);drawMesh(1,actorsMesh);drawMesh(4,actorSprites);
  std::vector<unsigned char> before(fw*fh*4),after(before.size());
  glReadPixels(0,0,fw,fh,GL_RGBA,GL_UNSIGNED_BYTE,before.data());
  glDepthFunc(GL_GREATER);glDepthMask(GL_FALSE);drawMesh(1,rookOutline);
  glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
  glReadPixels(0,0,fw,fh,GL_RGBA,GL_UNSIGNED_BYTE,after.data());
  int changed=0;for(size_t i=0;i<before.size();i+=4)changed+=memcmp(before.data()+i,after.data()+i,3)!=0;
  return changed;
 };
 int alone=checkOutline(false),crowded=checkOutline(true);
 printf("Visible rook overlay pixels %d, occluded rook overlay pixels %d\n",alone,crowded);
 if(alone>5||crowded<10)return 6;
}
