// The same fixture compiles against the pre-change and candidate source trees.
// Video goes to stdout in bottom-up RGBA, synchronized desktop mixer output to argv[1].
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <cassert>

static constexpr int takeWidth=640,takeHeight=360;

static void stageDefeat(bool boss,bool reduced,bool survivors){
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
  place(0,0,1.10f,-.21f,survivors?100:1);
  place(1,1,1.53f,-1.17f,survivors?100:2);
  place(2,3,1.72f,.62f,survivors?100:2);
  place(3,2,2.25f,-.16f,10);
  place(4,1,-1.82f,-1.48f,10);
  place(5,0,-1.35f,.83f,6);
  place(6,2,2.46f,1.22f,12);
  auto& bishop=units[4];bishop.phase=-1;bishop.wind=.95f;
  const vec2 aim=glm::normalize(vec2(g.x-bishop.x,g.z-bishop.z));
  bishop.ax=aim.x;bishop.az=aim.y;
 }
}

#ifdef ROOK_CHECK_HAMMER_PRESENTATION
// Sample the rendered arena, excluding the HUD that stays visible during a blackout.
static bool playfieldVisible(const std::vector<uint8_t>& pixels){
 int ink=0,paper=0;
 for(int y=takeHeight/4;y<3*takeHeight/4;y+=3){
  for(int x=takeWidth/4;x<3*takeWidth/4;x+=3){
   auto p=&pixels[4*(y*takeWidth+x)];
   ink+=p[0]<50&&p[1]<50&&p[2]<50;
   paper+=p[0]>180&&p[1]>180&&p[2]>180;
  }
 }
 return ink>=50&&paper>=50;
}

// Draw a control from the same simulation instant. Temporarily suppressing
// the cue leaves the camera, combatants, weapon pose and HUD in place.
static bool presentedContact(const std::vector<uint8_t>& captured,bool local){
 const int seat=impactSeat();
 const auto contact=hammerContact[seat];
 const auto clip=rig.matrix(float(takeWidth)/takeHeight)*glm::vec4(contact.point,1);
 if(contact.sequence==0||clip.w<=0)return false;
 const int centerX=int(takeWidth*(.5f+.5f*clip.x/clip.w));
 const int centerY=int(takeHeight*(.5f+.5f*clip.y/clip.w));
 hammerContact[seat]={};
 render();
 std::vector<uint8_t> control(captured.size());
 glReadPixels(0,0,takeWidth,takeHeight,GL_RGBA,GL_UNSIGNED_BYTE,control.data());
 hammerContact[seat]=contact;
 int near=0,far=0;
 // The mark fits inside a 36-UI-unit radius at the projected piece.
 const int radius=static_cast<int>(std::ceil(36.f*takeWidth/uw));
 for(int y=0;y<takeHeight;++y){
  for(int x=0;x<takeWidth;++x){
   auto pixel=4*(y*takeWidth+x);
   if(std::memcmp(&captured[pixel],&control[pixel],3)==0)continue;
   if(std::abs(x-centerX)<=radius&&std::abs(y-centerY)<=radius)++near;
   else ++far;
  }
 }
 std::fprintf(stderr,"First Hammer presentation at (%d,%d), changed pixels near %d / far %d\n",centerX,centerY,near,far);
 return near>=20&&(local?far<20:far>1000);
}
#endif

int main(int argc,char** argv){
 const bool survivors=argc==4&&std::string(argv[3])=="survivors";
 const int takeFps=argc>=3?std::atoi(argv[2]):30;
 if(argc<2||argc>4||(argc==4&&!survivors)||takeFps<10||takeFps>240){
  std::fprintf(stderr,"Usage: capture-defeats AUDIO.f32 [FPS [survivors]] > VIDEO.rgba\n");return 1;
 }
 if(!captureContext(takeWidth,takeHeight))return 2;
 FILE* audio=std::fopen(argv[1],"wb");if(!audio)return 3;
 device=1;audioRunning=true;soundtrack=0;sound=true;
 resizeGame(takeWidth,takeHeight);initGame();
 std::vector<uint8_t> pixels(takeWidth*takeHeight*4);
 std::vector<float> samples(2*(audioSampleRate/takeFps+1));
 for(int take=0;take<(survivors?2:4);++take){
  const bool boss=!survivors&&take%2,reduced=survivors?take==1:take>=2;
  stageDefeat(boss,reduced,survivors);
  int contactFrame=-1;bool crownOnFloor=false;
  const int count=(survivors?42:boss?126:84)*takeFps/30;
  for(int frame=0;frame<count;++frame){
   if(boss&&court.defeated&&frame*30>=66*takeFps&&screen==Screen::Play){
    for(const auto& drop:drops)if(drop.type==Loot::Crown){
     vec2 offset=vec2(drop.x,drop.z)-vec2(g.x,g.z);
     stick=offset/std::max(.08f,glm::length(offset));break;
    }
   }
   if(!runFrame(1.f/takeFps))render();
   const bool landed=survivors?units[0].hp<100:g.kills>0;
   if(landed&&contactFrame<0){
    contactFrame=frame;
    const bool liveTell=units[4].hp>0&&units[4].wind>0;
    if(!survivors&&!boss&&(g.kills<2||units[3].hp<=0||!liveTell)){
     std::fprintf(stderr,"Crowd staging failed: %.0f captures / survivor %.1f / wind %.2f\n",g.kills,units[3].hp,units[4].wind);
     return 4;
    }
   }
   for(const auto& drop:drops)if(drop.type==Loot::Crown)crownOnFloor=true;
   glReadPixels(0,0,takeWidth,takeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
#ifdef ROOK_CHECK_HAMMER_PRESENTATION
   if(contactFrame>=0&&(frame-contactFrame)<.082f*takeFps&&!playfieldVisible(pixels)){
    std::fprintf(stderr,"Hammer contact hid the playfield on frame %d\n",frame);
    return 8;
   }
   if(frame==contactFrame&&!presentedContact(pixels,reduced||!survivors)){
    std::fprintf(stderr,"Expected Hammer presentation missing from frame %d\n",frame);
    return 8;
   }
#endif
   if(glGetError()!=GL_NO_ERROR||std::fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 5;
   int n=(frame+1)*audioSampleRate/takeFps-frame*audioSampleRate/takeFps;
   mixAudio(nullptr,reinterpret_cast<Uint8*>(samples.data()),n*2*sizeof(float));
   if(std::fwrite(samples.data(),sizeof(float),2*n,audio)!=size_t(2*n))return 6;
  }
  std::fprintf(stderr,"%s / %s at %d Hz: contact frame %d; captures %.0f; crown %d; promoted %d\n",
   reduced?"reduced":"standard",survivors?"survivors":boss?"boss":"crowd",takeFps,contactFrame,g.kills,crownOnFloor,screen==Screen::Promotion);
  if(contactFrame<0||(survivors&&g.kills>0)||(boss&&(!crownOnFloor||screen!=Screen::Promotion)))return 7;
 }
 return std::fclose(audio)!=0;
}
