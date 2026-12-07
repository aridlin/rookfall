// Scripted A/B capture. Compile this same source with -I pointing at each
// checkout. Video is RGBA bottom-up on stdout, audio is stereo float32.
#define ROOK_BENCH
#include "src/app.cpp"
#include <EGL/egl.h>
#include <EGL/eglext.h>

static bool captureContext(int width,int height){
 auto getDisplay=reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
 if(!getDisplay)return false;
 auto display=getDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
 if(!eglInitialize(display,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return false;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,
  EGL_DEPTH_SIZE,24,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig config;EGLint count=0;
 if(!eglChooseConfig(display,attr,&config,1,&count)||count!=1)return false;
 const EGLint size[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
 const EGLint version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 auto surface=eglCreatePbufferSurface(display,config,size);
 auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,version);
 return surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context);
}

static void stageRoom(int weapon){
 coopActive=networkCoop=false;
 spoolUnlocked=true;
 start(weapon,717);spawn=30;
 for(auto& unit:units)unit={};
 resetEnemyDoors();
 const auto center=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(center.x);g.z=Dungeon::center(center.z);
 g.inv=2;g.heading=Pi;g.dirZ=-1;
 dungeon.updateFlow(g.x,g.z);rig.reset();resetHit();
 runIris=false;flashAge=10;bossIntro=0;
 pickedPulse=castleReadyPulse=hpPulse=xpPulse=sealPulse=0;
 show(Screen::Play);
}

int main(int argc,char** argv){
 if(argc<2||argc>3){fprintf(stderr,"Usage: capture AUDIO.f32 [portrait]\n");return 1;}
 bool portrait=argc==3;
 int width=portrait?360:640,height=portrait?640:360;
 if(!captureContext(width,height))return 2;
 FILE* audio=std::fopen(argv[1],"wb");
 if(!audio)return 3;
 // Drive the desktop mixer in lockstep with the staged frames.
 device=1;audioRunning=true;soundtrack=0;sound=true;
 resizeGame(width,height);initGame();accessibilityMode=portrait;
 std::vector<uint8_t> pixels(width*height*4);
 constexpr int fps=30,framesPerScene=54;
 std::array<float,2*(audioSampleRate/fps+1)> samples{};
 // Walk/reverse/Castle, pause navigation, draft, all tools, royal promotion,
 // and the campaign's final crown. Same seed and staging in both revisions.
 for(int scene=0;scene<13;++scene){
  int weapon=scene>=3&&scene<=9?scene-3:Hammer;
  stageRoom(weapon);
  if(scene==2){
   g.level=4;g.goal=9;g.xp=g.goal;g.mode=2;
   offers[0]=Aftershock;offers[1]=CrownBreaker;offers[2]=Chair;
   show(Screen::Upgrade);
  }else if(scene>=3&&scene<=9){
   g.goal=1000; // Keep fight footage free of staged level-ups.
   constexpr Upgrade choices[]={PileDriver,Counterweight,SplitDeck,RatchetReturn,PneumaticBolt,ArcFocus,Bomb};
   if(weapon!=BombSlot)ranks[choices[weapon]]=1;
   if(weapon<3)g.levels[weapon]=3;
   // The right wall of the seeded arena lets a bank and a staple resolve on
   // camera. Across the other takes, leave clear space around each silhouette.
   if(weapon==RivetSlot||weapon==Cards){g.x+=3.35f;rig.reset();dungeon.updateFlow(g.x,g.z);}
   auto place=[&](int slot,int kind,float x,float z,int hp){
    trailerPlaceUnit(slot,kind,{g.x+x,g.z+z},hp);
   };
   if(weapon==Hammer){
    place(0,0,1.20f,-.50f,2);place(1,2,2.25f,-.90f,12);place(2,1,-1.9f,-1.3f,9);
   }else if(weapon==Chair){
    place(0,0,1.60f,-.20f,9);place(1,1,1.75f,-1.45f,9);
    place(2,2,1.85f,1.2f,11);place(3,3,-2.3f,-1.3f,9);
   }else if(weapon==Cards){
    ranks[Piercing]=1;
    place(0,0,1.50f,-.16f,10);place(1,2,1.78f,-1.65f,10);place(2,1,-1.65f,-1.5f,10);
   }else if(weapon==SpoolSlot){
    ranks[LongString]=1;
    place(0,0,1.35f,-.44f,9);place(1,2,2.95f,-.98f,11);place(2,1,2.20f,-1.45f,9);
   }else if(weapon==RivetSlot){
    place(0,2,2.2f,-.16f,15);place(1,1,-2.10f,-1.35f,12);
   }else if(weapon==ArcSlot){
    place(0,1,2.05f,-.68f,16);units[0].phase=-1;units[0].wait=.56f;
    place(1,0,-1.6f,-.76f,8);place(2,2,2.80f,-1.40f,10);
   }else{
    // Stable v18 ID. The v17 comparison has the same throw and no Bellows.
    constexpr int bellowsId=35;
    if constexpr(UpgradeCount>bellowsId)ranks[bellowsId]=1;
    place(0,0,.92f,-1.30f,6);place(1,3,2.08f,-.24f,6);
    place(2,2,2.82f,-1.48f,11);place(3,1,.62f,.72f,8);
   }
  }else if(scene==10||scene==11){
   if(scene==11)court.floor=runFinalFloor;
   trailerPlaceKing({g.x+.22f,g.z-.22f});
   std::fill(std::begin(cool),std::end(cool),5.f);
   units[kingSlot].hp=1;
  }else if(scene==12){
   g.level=2;g.goal=5;g.xp=4;leaveDrop(Loot::Shard,g.x,g.z,1);
  }
  for(int frame=0;frame<framesPerScene;++frame){
   if(scene==0){
    keys[1]=frame<16;keys[0]=frame>=16&&frame<29;
    if(frame==38)castle({0,-1});
   }else if(scene==1){
    if(frame==5)pauseRun();
    if(frame==18||frame==28){inputKey(3,true,false);inputKey(3,false,false);}
    if(frame==42){inputKey(5,true,false);inputKey(5,false,false);}
   }else if(scene==2&&frame==35)invoke(1);
   else if(scene==9&&frame==5)throwBomb({0,-1});
   else if(scene>=10&&frame==8&&units[kingSlot].hp>0)damage(units[kingSlot],100,0,-1,4,0);
   if(!runFrame(1.f/fps))render();
   glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   if(glGetError()!=GL_NO_ERROR||fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 4;
   int count=(frame+1)*audioSampleRate/fps-frame*audioSampleRate/fps;
   mixAudio(nullptr,reinterpret_cast<Uint8*>(samples.data()),count*2*sizeof(float));
   if(fwrite(samples.data(),sizeof(float),2*count,audio)!=size_t(2*count))return 5;
  }
  if((scene==10&&screen!=Screen::Promotion)||(scene==11&&screen!=Screen::Victory))return 6;
 }
 return std::fclose(audio)!=0;
}
