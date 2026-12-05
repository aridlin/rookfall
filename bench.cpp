#define ROOK_BENCH
#include "src/app.cpp"
#include <EGL/egl.h>
#include <EGL/eglext.h>
int main(int argc,char** argv){
 auto enumerate=(PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
 auto info=(PFNEGLQUERYDEVICESTRINGEXTPROC)eglGetProcAddress("eglQueryDeviceStringEXT");
 auto platform=(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
 EGLDeviceEXT devices[16];int count=0;if(!enumerate||!info||!platform||!enumerate(16,devices,&count))return 1;
 EGLDisplay d=EGL_NO_DISPLAY;
 for(int i=0;i<count;i++){const char* path=info(devices[i],EGL_DRM_DEVICE_FILE_EXT);if(path&&argc>1&&strcmp(path,argv[1])==0)d=platform(EGL_PLATFORM_DEVICE_EXT,devices[i],nullptr);}
 if(d==EGL_NO_DISPLAY||!eglInitialize(d,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return 2;
 EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_DEPTH_SIZE,24,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig cfg;if(!eglChooseConfig(d,attrs,&cfg,1,&count)||!count)return 3;
 EGLint surf[]={EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE},ctxAttr[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 auto surface=eglCreatePbufferSurface(d,cfg,surf);auto ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxAttr);
 if(!eglMakeCurrent(d,surface,surface,ctx))return 4;
 const char* gpu=(const char*)glGetString(GL_RENDERER);printf("%s\n",gpu);
 if(!strstr(gpu,"RTX A400/"))return 5;
 resizeGame(1280,720);initGame();start(0,707);rig.reset();show(Screen::Play);sound=false;
 std::ofstream trace;if(argc>2){trace.open(argv[2]);trace<<"frame,sim_ms,submit_ms,wait_ms,complete_ms,king,damage,draws,triangles\n";}
 perf.enabled=argc>3;std::vector<double> times;int impacts=0,upgrades=0;
 for(int i=0;i<2520;i++){
  if(screen==Screen::Upgrade){
   int choice=0;for(int id:{Cards,Hammer,Chair}){auto it=std::find(offers,offers+3,id);if(it!=offers+3){choice=it-offers;break;}}
   pick(choice);++upgrades;show(Screen::Play);
  }
  if(screen==Screen::Promotion)invoke(0);
  if(screen==Screen::Over){start(0,707);rig.reset();show(Screen::Play);}
  std::fill(keys,keys+4,false);
  const Drop* goal=nullptr;float closest=1e6f;
  for(const auto& d:drops){
   if((d.type==Loot::Repair&&g.hp==court.maxHP())||!dungeon.clear(g.x,g.z,d.x,d.z,.12f))continue;
   float cost=std::hypot(d.x-g.x,d.z-g.z)-(d.type==Loot::Crown?100:d.type==Loot::Seal?20:0);
   if(cost<closest){closest=cost;goal=&d;}
  }
  if(goal&&(!court.summoned||court.defeated||g.hp<=2)){
   float dx=goal->x-g.x,dz=goal->z-g.z;keys[0]=dx<-.27f;keys[1]=dx>.27f;keys[2]=dz<-.27f;keys[3]=dz>.27f;
  }
  auto t=std::chrono::steady_clock::now();tickFrame(1.f/60);auto updated=std::chrono::steady_clock::now();render();auto submitted=std::chrono::steady_clock::now();glFinish();auto done=std::chrono::steady_clock::now();
  auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
  perf.add({1000.f/60,float(ms(t,updated)),float(ms(updated,submitted)),perf.calls,perf.triangles});
  if(i>=120&&trace)trace<<i-120<<','<<ms(t,updated)<<','<<ms(updated,submitted)<<','<<ms(submitted,done)<<','<<ms(t,done)<<','<<(court.summoned&&!court.defeated)<<','<<court.hits<<','<<perf.calls<<','<<perf.triangles<<'\n';
  if(i>=120){times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());impacts+=flashAge<.056f;}
 }
 std::sort(times.begin(),times.end());printf("%zu frames / 1280x720 / median %.3f ms / p99 %.3f ms / %d impact frames / %d upgrades / GL error %u\n",times.size(),times[times.size()/2],times[times.size()*99/100],impacts,upgrades,glGetError());
 // Isolate the hidden-rook pass on a forced overlap and compare actual A400 pixels.
 auto checkOutline=[&](bool overlap){
  start(0,707);for(auto &u:units)u={};
  if(overlap){auto &u=units[0];u.hp=2;u.kind=3;u.z=.58f;u.y=.66f;}
  rig.reset();show(Screen::Play);flashAge=10;render(); 
  mat4 vp=rig.matrix(float(fw)/fh);vec3 eye=rig.lens();
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(uEye,1,glm::value_ptr(eye));
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
  drawMesh(0,mapMesh);drawMesh(1,actorsMesh);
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
