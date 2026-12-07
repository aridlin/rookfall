// The same fixture compiles against the pre-change and candidate source trees.
// Video goes to stdout in bottom-up RGBA, synchronized desktop mixer output to argv[1].
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <cassert>

static constexpr int takeWidth=640,takeHeight=360,takeFps=30;

static void stageDefeat(bool boss,bool reduced){
 coopActive=networkCoop=false;sandboxRun=true;
 start(Hammer,717);
 resetEnemyDoors();spawn=20;
 const auto center=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(center.x);g.z=Dungeon::center(center.z);
 g.inv=1.6f;g.heading=Pi;g.dirZ=-1;
 g.level=6;g.goal=levelGoal(6);
 dungeon.updateFlow(g.x,g.z);rig.reset();resetHit();
 flashAge=10;bossIntro=0;runIris=false;
 hpPulse=xpPulse=sealPulse=castleReadyPulse=brassPulse=0;
 profile.awards=~0u;learnedCues=lessonMask;accessibilityMode=reduced;
 show(Screen::Play);
 // Leave a short lead-in before the first normal auto-attack.
 cool[Hammer]=.35f;
 auto place=[](int slot,int kind,float x,float z,int hp){
  trailerPlaceUnit(slot,kind,{g.x+x,g.z+z},hp);assert(units[slot].hp==hp);
 };
 if(boss){
  trailerPlaceKing({g.x+1.78f,g.z-.38f});
  units[kingSlot].hp=2;court.timer=2.f;
 }else{
  place(0,0,1.10f,-.21f,1);
  place(1,1,1.53f,-1.17f,2);
  place(2,3,1.72f,.62f,2);
  place(3,2,2.25f,-.16f,10);
  place(4,1,-1.82f,-1.48f,10);
  place(5,0,-1.35f,.83f,6);
  place(6,2,2.46f,1.22f,12);
  auto& bishop=units[4];bishop.phase=-1;bishop.wind=.95f;
  const vec2 aim=glm::normalize(vec2(g.x-bishop.x,g.z-bishop.z));
  bishop.ax=aim.x;bishop.az=aim.y;
 }
}

int main(int argc,char** argv){
 if(argc!=2){std::fprintf(stderr,"Usage: capture-defeats AUDIO.f32 > VIDEO.rgba\n");return 1;}
 if(!captureContext(takeWidth,takeHeight))return 2;
 FILE* audio=std::fopen(argv[1],"wb");if(!audio)return 3;
 device=1;audioRunning=true;soundtrack=0;sound=true;
 resizeGame(takeWidth,takeHeight);initGame();
 std::vector<uint8_t> pixels(takeWidth*takeHeight*4);
 std::array<float,2*(audioSampleRate/takeFps+1)> samples{};
 for(int take=0;take<4;++take){
  const bool boss=take%2,reduced=take>=2;
  stageDefeat(boss,reduced);
  int killFrame=-1;bool crownOnFloor=false,liveTellAtKill=false;
  const int count=boss?126:84;
  for(int frame=0;frame<count;++frame){
   if(boss&&court.defeated&&frame>=66&&screen==Screen::Play){
    for(const auto& drop:drops)if(drop.type==Loot::Crown){
     vec2 offset=vec2(drop.x,drop.z)-vec2(g.x,g.z);
     stick=offset/std::max(.08f,glm::length(offset));break;
    }
   }
   if(!runFrame(1.f/takeFps))render();
   if(g.kills>0&&killFrame<0){
    killFrame=frame;
#ifdef ROOK_CHECK_LETHAL_CONTACT
    if(hasHammerImpact()){
     std::fprintf(stderr,"Lethal Hammer contact replaced the live board on frame %d\n",frame);
     return 8;
    }
#endif
    liveTellAtKill=units[4].hp>0&&units[4].wind>0;
    if(!boss&&(g.kills<2||units[3].hp<=0||!liveTellAtKill)){
     std::fprintf(stderr,"Crowd staging failed: %.0f captures / survivor %.1f / wind %.2f\n",g.kills,units[3].hp,units[4].wind);
     return 4;
    }
   }
   for(const auto& drop:drops)if(drop.type==Loot::Crown)crownOnFloor=true;
   glReadPixels(0,0,takeWidth,takeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   if(glGetError()!=GL_NO_ERROR||std::fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 5;
   int n=(frame+1)*audioSampleRate/takeFps-frame*audioSampleRate/takeFps;
   mixAudio(nullptr,reinterpret_cast<Uint8*>(samples.data()),n*2*sizeof(float));
   if(std::fwrite(samples.data(),sizeof(float),2*n,audio)!=size_t(2*n))return 6;
  }
  std::fprintf(stderr,"%s / %s: first capture frame %d; captures %.0f; crown %d; promoted %d\n",
   reduced?"reduced":"standard",boss?"boss":"crowd",killFrame,g.kills,crownOnFloor,screen==Screen::Promotion);
  if(killFrame<0||(boss&&(!crownOnFloor||screen!=Screen::Promotion)))return 7;
 }
 return std::fclose(audio)!=0;
}
