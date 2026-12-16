// Build like verify-hammer on Linux. Keep slider writes out of real player preferences.
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static Button slider(int id){
 clearUi();buttons.clear();panel();
 for(auto a:buttons){
  assert(a.x>=0&&a.y>=0&&a.x+a.w<=uw+.001f&&a.y+a.h<=uh+.001f);
  for(auto b:buttons)if(a.id!=b.id)
   assert(a.x+a.w<=b.x+.001f||b.x+b.w<=a.x+.001f||a.y+a.h<=b.y+.001f||b.y+b.h<=a.y+.001f);
 }
 const auto found=std::find_if(buttons.begin(),buttons.end(),[&](Button b){return b.id==id;});
 assert(found!=buttons.end());return *found;
}

int main(){
 assert(cameraFov.degrees(16.f/9)==65&&cameraFov.degrees(.5f)==79);
 const auto tmp=std::filesystem::temp_directory_path()/("rookfall-fov-"+std::to_string(SDL_GetPerformanceCounter()));
 if(!std::filesystem::create_directory(tmp)||SDL_setenv("XDG_DATA_HOME",tmp.string().c_str(),1)!=0)return 2;
 if(std::filesystem::path(prefs())!=tmp/"aridlin/rookfall/settings")return 2;
 sound=false;
 start(Hammer,117);rig.reset();counterRig.reset();
 for(auto size:{vec2(1280,720),vec2(390,844),vec2(640,640)}){
  resizeGame(size.x,size.y);
  const float aspect=float(fw)/fh;
  for(language=0;language<4;language++){
   const int lang=language;
   settingsTab=0;show(Screen::Settings);screenAge=1;
   auto row=slider(fovSetting);
   const float y=(row.y+16)/uh;
   pointer(0,(row.x+sliderMargin)/uw,y,true);
   assert(cameraFov.offset==CameraFov::minimum);
   pointer(1,(row.x+row.w)/uw,y,true);
   pointer(2,(row.x+row.w)/uw,y,true);
   assert(cameraFov.offset==CameraFov::maximum&&!sliderChanged);
   assert(focused==fovSetting&&language==lang);
   inputKey(0,true,false);inputKey(0,false,false);
   assert(cameraFov.offset==CameraFov::maximum-1&&settingsTab==0);
   inputKey(4,true,false);inputKey(4,false,false);
   assert(language==lang&&cameraFov.offset==0);
   invoke(settingsTabButton+1);
   slider(volumeSetting);loadVolume(MasterVolume,100);
   focused=volumeSetting;inputKey(0,true,false);
   assert(volumePercent(MasterVolume)==95&&cameraFov.offset==0);
  }
  language=0;
  const auto at=counterDisplayPosition(2);
  counterRig.body=at+vec2(0,3.22f);
  counterRig.aim={at.x,.65f,at.y-.06f};
  float previous=0;
  for(int off:{CameraFov::minimum,0,CameraFov::maximum}){
   cameraFov.set(off);
   auto camera=counterRoomView(aspect);
   auto sign=counterSign(camera,{at.x,1.26f,at.y},154,64);
   const vec2 a=sign.project(0,0),b=sign.project(154,64);
   assert(a.x>=0&&a.y>=0&&b.x<=uw&&b.y<=uh);
   if(previous)assert(std::abs(previous-(b.x-a.x))<.01f);
   previous=b.x-a.x;
  }
  cameraFov.set(0);
  const auto baseRoom=counterRoomView(aspect).vp;
  const auto baseGame=rig.matrix(aspect);
  cameraFov.set(999);
  assert(cameraFov.offset==CameraFov::maximum);
  assert(counterRoomView(aspect).vp[0][0]<baseRoom[0][0]&&rig.matrix(aspect)[0][0]<baseGame[0][0]);
  cameraFov.set(-999);
  assert(cameraFov.offset==CameraFov::minimum&&rig.rookInFrame(aspect,{},.99f));
  assert(counterRoomView(aspect).vp[0][0]>baseRoom[0][0]&&rig.matrix(aspect)[0][0]>baseGame[0][0]);
  cameraFov.set(0);
 }
 std::filesystem::remove(tmp/"aridlin/rookfall/settings");
 std::filesystem::remove(tmp/"aridlin/rookfall");
 std::filesystem::remove(tmp/"aridlin");
 std::filesystem::remove(tmp);
 puts("FOV bounds, shop signs, camera projections, settings layout, pointer, keys and volume independence passed.");
}
