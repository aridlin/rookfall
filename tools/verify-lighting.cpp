// Build as tools/verify-hammer.cpp. Render real GLES frames in an isolated profile.
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <cassert>

static constexpr int width=640,height=360;
using Frame=std::vector<uint32_t>;
static Frame frame(int lights){
 lightingFlags=lights;
 worldUploadNeeded=true;render();
 GLint target=-1;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&target);
 assert(!target);
 Frame pixels(fw*fh);
 glReadPixels(0,0,fw,fh,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 assert(glGetError()==GL_NO_ERROR);
 return pixels;
}

static int changed(const Frame& a,const Frame& b){
 int n=0;
 for(size_t p=0;p<a.size();p++)n+=a[p]!=b[p];
 return n;
}
static void controls(){
 const auto tmp=std::filesystem::temp_directory_path()/("rookfall-light-"+std::to_string(SDL_GetPerformanceCounter()));
 if(!std::filesystem::create_directory(tmp)||SDL_setenv("XDG_DATA_HOME",tmp.string().c_str(),1)!=0)std::abort();
 if(std::filesystem::path(prefs())!=tmp/"aridlin/rookfall/settings")std::abort();
 for(vec2 size:{vec2(1280,720),vec2(390,844),vec2(720,405)}){
  resizeGame(size.x,size.y);
  for(language=0;language<4;language++){
   settingsTab=0;show(Screen::Settings);screenAge=1;
   auto key=[](int k){inputKey(k,true,false);inputKey(k,false,false);};
   clearUi();buttons.clear();panel();
   auto mode=std::find_if(buttons.begin(),buttons.end(),[](Button b){return b.id==barePiecesSetting;});
   assert(mode!=buttons.end()&&mode->x>=0&&mode->x+mode->w<=uw&&mode->y>=0&&mode->y+mode->h<=uh);
   const float x=(mode->x+mode->w/2)/uw,y=(mode->y+mode->h/2)/uh;
   key(2);assert(focused==settingsBack);key(2);assert(focused==barePiecesSetting);
   assert(!barePiecesMode);key(4);assert(barePiecesMode);
   pointer(0,x,y,true);pointer(2,x,y,true);assert(!barePiecesMode);
   lightingFlags=AllLighting;
   invoke(lightingSetting);
   clearUi();buttons.clear();panel();
   assert(int(buttons.size())==settingsChoices(lightingSetting));
   int i=0;
   for(auto b:buttons){
    assert(b.x>=0&&b.x+b.w<=uw&&b.y>=0&&b.y+b.h<=uh);
    assert(b.id==settingsItem+i);
    pointer(0,(b.x+8)/uw,(b.y+9)/uh,true);
    pointer(2,(b.x+8)/uw,(b.y+9)/uh,true);
    if(++i<settingsChoices(lightingSetting)){
     assert(settingsList==lightingSetting);
     assert(lightingFlags==AllLighting-((1<<i)-1));
    }
   }
   assert(!lightingFlags&&settingsList==-1&&focused==lightingSetting);
   key(4);
   for(int i=0;i<settingsChoices(lightingSetting)-1;i++){
    key(4);assert(lightingFlags==(2<<i)-1);key(3);
   }
   key(5);assert(settingsList==-1&&focused==lightingSetting);
  }
 }
 language=0;loadLighting(-1);loadLighting(AllLighting+1);assert(lightingFlags==AllLighting);
 std::filesystem::remove(tmp/"aridlin/rookfall/settings");
 std::filesystem::remove(tmp/"aridlin/rookfall");
 std::filesystem::remove(tmp/"aridlin");
 std::filesystem::remove(tmp);
}
// With no enemies on screen the only change should be the rook's briefs.
// Each equipped finish must still be distinguishable from Obsidian.
static void checkRookSkins(){
 const auto awards=profile.awards;
 profile.awards=~0u;
 Frame obsidian;
 for(rookStyle=0;rookStyle<rookStyleCount;++rookStyle){
  assert(equippedRook()==rookStyle);
  const Frame plain=frame(0);
  const int calls=perf.calls;
  barePiecesMode=true;
  const Frame briefs=frame(0);
  assert(perf.calls==calls&&changed(plain,briefs)>20);
  if(!rookStyle)obsidian=briefs;
  else assert(changed(obsidian,briefs)>50);
  barePiecesMode=false;
  assert(frame(0)==plain);
 }
 rookStyle=0;profile.awards=awards;
}
int main(){
 if(!captureContext(width,height))return 2;
 initGame();sound=false;
 controls();
 resizeGame(width,height);ditherIndex=0;
 start(Hammer,717);spawn=30;court.arrival=0;g.inv=0;g.heading=Pi;g.dirZ=-1;
 runIris=false;flashAge=10;bossIntro=0;screenAge=1.8f;
 for(auto& u:units)u={};
 resetEnemyDoors();resetHit();show(Screen::Play);
 g.clock=2;g.phase=5;g.x=mintCenter.x;g.z=mintCenter.y;
 dungeon.updateFlow(g.x,g.z);rig.reset();
 for(selectedTheme=0;selectedTheme<ThemeCount;selectedTheme++)checkRookSkins();
 selectedTheme=ClassicTheme;
 trailerPlaceUnit(0,1,{g.x-1.54f,g.z-.49f},9);
 trailerPlaceUnit(1,0,{g.x+1.f,g.z-1.58f},8);
 const Frame original=frame(0);
 assert(!ambient.scene);
 const int calls=perf.calls;
 for(int bit:{Occlusion,Normals,Roughness,Specular,Parallax}){
  Frame lit=frame(bit);
  int count=changed(original,lit);
  printf("flag %d changed %d pixels\n",bit,count);
  assert(count>8);
  assert(perf.calls==calls+(bit==Occlusion?2:0));
 }
 assert(ambient.complete&&frame(0)==original);
 assert(frame(MintEcho)==original);

 mint.strokes=2;mint.charge=mintHold-.01f;
 stepMint(.02f);
 assert(mint.cleared&&mint.brass==mintPayout);
 stepMint(.27f);
 auto paid=frame(0),wave=frame(MintEcho);
 assert(changed(paid,wave)>100);
 stepMint(.12f);
 assert(changed(frame(MintEcho),wave)>100);
 accessibilityMode=true;assert(frame(0)==frame(MintEcho));
 accessibilityMode=false;
 stepMint(.55f);assert(frame(0)==frame(MintEcho));

 profile.awards=~0u;
 for(selectedTheme=0;selectedTheme<ThemeCount;selectedTheme++){
  assert(selectedTheme==equippedTheme());
  darkMode=selectedTheme%2;
  for(auto view:{Screen::Play,Screen::Counter,Screen::Selfie}){
   if(view==Screen::Selfie)openSelfie();else show(view);
   screenAge=2;
   assert(changed(frame(0),frame(AllLighting))>100);
  }
 }
 selectedTheme=ClassicTheme;
 show(Screen::Play);resizeGame(271,359);
 assert(changed(frame(0),frame(AllLighting))>100);
 assert(ambient.width==fw&&ambient.height==fh);
 puts("Lighting input, toggles, payout, reduced effects, themes, scenes and resize passed.");
}
