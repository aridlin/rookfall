#pragma once
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

#ifdef ROOK_BUNDLED
// Both games share SDL, with a clean shutdown between contexts.
int slipstream_game_main(int,char**);
static int enterFlight(bool check){
 char name[]="Slipstream", test[]="--verify", scene[]="black-sun";
 char story[]="--story", reveal[]="--black-sun", preview[]="--preview";
 char* args[]={name,check?test:story,check?scene:(blackSunActive?reveal:nullptr),
               !check&&storyPreview?preview:nullptr,nullptr};
 return slipstream_game_main(check?3:storyPreview?4:blackSunActive?3:2,args);
}
#else
static int enterFlight(bool check){
#ifdef _WIN32
 std::wstring path(32768,L'\0');
 DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
 if(!n||n>=path.size())return 1;
 path.resize(n);
 path=(std::filesystem::path(path).parent_path()/L"Slipstream.exe").wstring();
 if(check)return int(_wspawnl(_P_WAIT,path.c_str(),L"Slipstream.exe",L"--verify",L"black-sun",(wchar_t*)nullptr));
 auto result=_wspawnl(_P_NOWAIT,path.c_str(),L"Slipstream.exe",L"--story",
                      blackSunActive?L"--black-sun":nullptr,storyPreview?L"--preview":nullptr,(wchar_t*)nullptr);
 if(result!=-1){CloseHandle(HANDLE(result));return 0;}
#else
 const auto path=std::filesystem::read_symlink("/proc/self/exe").parent_path()/"Slipstream";
 if(check)execl(path.c_str(),"Slipstream","--verify","black-sun",(char*)nullptr);
 else execl(path.c_str(),"Slipstream","--story",blackSunActive?"--black-sun":nullptr,
            storyPreview?"--preview":nullptr,(char*)nullptr);
#endif
 perror("Cannot start Slipstream alongside Rookfall");
 return 1;
}

#endif

// The package shortcut shares the console's scene without opening a save
// or starting native services. Closing its window or pressing Esc cancels.
static int previewBlackSun(SDL_Window* window){
 balance::excludedSession=true;
 initGame();
 show(Screen::Title,1);
 blackSun::begin(true);
 SDL_GL_SetSwapInterval(1);
 Uint64 last=SDL_GetPerformanceCounter();
 const double frequency=SDL_GetPerformanceFrequency();
 while(blackSunActive&&!storyLaunch){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT){SDL_Quit();return 0;}
   if(e.type==SDL_KEYDOWN&&!e.key.repeat){
    auto k=e.key.keysym.sym;
    if(k==SDLK_ESCAPE){SDL_Quit();return 0;}
    if(k==SDLK_SPACE||k==SDLK_RETURN||k==SDLK_KP_ENTER)blackSun::advance(false);
   }
   if(e.type==SDL_MOUSEBUTTONUP&&e.button.button==SDL_BUTTON_LEFT)blackSun::advance(false);
  }
  int width,height;
  SDL_GL_GetDrawableSize(window,&width,&height);
  resizeGame(width,height);
  Uint64 now=SDL_GetPerformanceCounter();
  tickFrame(float((now-last)/frequency));
  last=now;
  render();
  SDL_GL_SwapWindow(window);
  if(!SDL_GL_GetSwapInterval())SDL_Delay(8);
 }
 SDL_Quit();
 return storyLaunch?enterFlight(false):0;
}

// Exercise the on-screen keyboard without starting a persistent run.
static int verifyAureliaInput(){
 touch=true;
 render();
 const auto center=titleRookCenter;
 auto tap=[](int phase,vec2 p){pointer(phase,p.x/uw,p.y/uh,true);};
 tap(0,center);tap(6,center);
 for(vec2 d:std::array<vec2,5>{{{-19,0},{19,0},{0,-19},{0,19},{0,0}}}){
  tap(0,center);tap(2,center+d);
 }
 if(!sandboxShortcut||!debugConsoleOpen)return 71;
 tap(6,center);
 if(debugConsoleOpen)return 72;
 start(starting,123,selectedDifficulty,RunPreset::Classic);
 rig.reset();show(Screen::Play);
 if(screen!=Screen::Play)return 73;
 for(int i=0;i<80&&irisDuration>0;++i)tickFrame(1.f/60.f);
 if(irisDuration>0)return 74;
 auto type=[&](const std::string& command){
  tap(6,center);
  if(!debugConsoleOpen)return false;
  render();
  for(char key:command){
   auto button=std::find_if(buttons.begin(),buttons.end(),[key](Button btn){return btn.id==debugKeyBase+key;});
   if(button==buttons.end())return false;
   vec2 xy{button->x+button->w*.5f,button->y+button->h*.5f};
   tap(0,xy);tap(2,xy);
  }
  return !debugConsoleOpen&&blackSunActive&&storyPreview;
 };
 const auto save=captureRun();
 if(!type("aurelia\r")){puts(debugStatus);return 75;}
 for(int j=0;j<450;++j)tickFrame(1.f/60.f);
 render();
 if(!blackSunActive||blackSun::page!=0)return 76;
 inputKey(5,true,false);
 if(screen!=Screen::Play||storyPreview||blackSunActive||captureRun()!=save)return 77;
 show(Screen::Paused);
 if(!type(" floor 30 \r"))return 78;
 inputKey(5,true,false);
 if(screen!=Screen::Paused||storyPreview||blackSunActive||captureRun()!=save)return 79;
 puts("Touch unlock, dungeon AURELIA, interrupted preview, paused FLOOR 30 and run bytes passed");
 return 0;
}

// The same console, frame clocks, palette and presentation path used in play.
// Raw images are only written on the explicit --verify-aurelia diagnostics path.
static int verifyBlackSun(bool capture,int w,int h){
 using namespace blackSun;
 if(!eligible(false,false,false,true,8,8)||eligible(true,false,false,true,8,8)||
    eligible(false,true,false,true,8,8)||eligible(false,false,true,true,8,8)||
    eligible(false,false,false,true,7,8)||eligible(false,false,false,false,8,8))return 31;
 const auto before=encodeProfile(profile,{});
 auto command=[](){
  debugConsoleOpen=true;
  for(char key:std::string("aurelia\r"))sandboxChordKey(key,true,false);
 };
 command();
 if(!blackSunActive||!storyPreview||storyLaunch||flightUnlocked())return 32;
 inputKey(5,true,false);
 if(blackSunActive||storyLaunch||storyPreview)return 33;
 command();
 auto shot=[&](const char* name){
  render();
  if(glGetError()!=GL_NO_ERROR)return false;
  if(!capture)return true;
  std::vector<unsigned char> data(4*w*h);
  glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
  std::ofstream out(name,std::ios::binary);
  out.write(reinterpret_cast<const char*>(data.data()),data.size());
  return out.good()&&glGetError()==GL_NO_ERROR;
 };
 for(int frame=0;frame<60*90&&!storyLaunch;++frame){
  int previous=blackSun::page;
  float volume=storyGain;
  tickFrame(1.f/60);
  if(storyGain>volume)return 34;
  if(frame==135&&!shot("walk.rgba"))return 35;
  if(frame==400&&!shot("gone.rgba"))return 35;
  if(previous!=blackSun::page&&storyGain!=0.f)return 36;
  if(blackSun::age>=.8f&&blackSun::age<.8f+1.f/60.f){
   if(blackSun::page==0&&!shot("hello.rgba"))return 37;
   if(blackSun::page==1&&!shot("aurelia.rgba"))return 37;
   if(blackSun::page==6&&!shot("sova.rgba"))return 37;
   if(blackSun::page==blackSun::count-1&&!shot("code.rgba"))return 37;
  }
 }
 if(!storyLaunch||!blackSunActive||!storyPreview||!shot("last.rgba")||
    encodeProfile(profile,{})!=before||flightUnlocked())return 38;
 blackSun::reset();
 if(storyGain!=1.f||storyLaunch||blackSunActive||storyPreview)return 39;
 if(!capture){if(int code=verifyAureliaInput())return code;}
 puts("Floor 30 passed: solo gate, console preview and exit, music fade, silent dialogue, launch signal, unchanged profile");
 return 0;
}
