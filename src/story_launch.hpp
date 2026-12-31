#pragma once
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

// Reserved by Slipstream for an explicit Main Menu request. Closing the
// window returns zero and terminates the whole application as before.
static constexpr int rookfallMenu=30;

#ifdef ROOK_BUNDLED
int slipstreamIntoWindow(SDL_Window*,int,char**);
unsigned char* slipstreamBoard(unsigned,unsigned);
static int enterFlight(bool check,bool repeat=false){
 SDL_Window *window=SDL_GL_GetCurrentWindow();
 if(!window||!SDL_GL_GetCurrentContext())return 41;
 if(blackSunActive&&fw>0&&fh>0){
  // The back buffer after a swap is undefined. Repaint the settled line
  // once and carry this exact image into the monitor on Sova's desk.
  blackSun::paint();
  glReadPixels(0,0,fw,fh,GL_RGBA,GL_UNSIGNED_BYTE,slipstreamBoard(fw,fh));
 }
 // Rookfall leaves its atlases bound between frames. Slipstream borrows
 // these texture units while drawing with the very same context.
#ifdef _WIN32
 auto glGetIntegerv=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
 if(!glGetIntegerv)return 42;
#endif
 std::array<GLint,6> textures{};
 for(unsigned i=0;i<textures.size();++i){
  glActiveTexture(GL_TEXTURE0+i);
  glGetIntegerv(GL_TEXTURE_BINDING_2D,&textures[i]);
 }
 glActiveTexture(GL_TEXTURE0);
 const auto fullscreen=SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN_DESKTOP;
 if(device){SDL_CloseAudioDevice(device);device=0;audioRunning=false;}
 soundCues.clear();
 for(auto& voice:voices)voice={};
 SDL_StopTextInput();
 SDL_FlushEvents(SDL_KEYDOWN,SDL_TEXTINPUT);
 SDL_FlushEvents(SDL_MOUSEMOTION,SDL_MOUSEWHEEL);
 char name[]="Slipstream", test[]="--verify", scene[]="black-sun", revisit[]="return-menu";
 char story[]="--story", menu[]="--menu", reveal[]="--black-sun", preview[]="--preview";
 char* args[6]={name};
 int argc=1;
 if(check){
  args[argc++]=test;
  args[argc++]=repeat?revisit:scene;
  if(repeat){args[argc++]=story;args[argc++]=menu;}
 }else{
  args[argc++]=story;
  args[argc++]=blackSunActive?reveal:menu;
  if(storyPreview)args[argc++]=preview;
 }
 int result=slipstreamIntoWindow(window,argc,args);
 if(result!=rookfallMenu)return result;
 if((SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN_DESKTOP)!=fullscreen)
  SDL_SetWindowFullscreen(window,fullscreen);
 SDL_SetRelativeMouseMode(SDL_FALSE);
 SDL_ShowCursor(SDL_ENABLE);
 SDL_FlushEvents(SDL_KEYDOWN,SDL_TEXTINPUT);
 SDL_FlushEvents(SDL_MOUSEMOTION,SDL_MOUSEWHEEL);
 SDL_FlushEvents(SDL_FINGERDOWN,SDL_FINGERMOTION);
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 glDepthFunc(GL_LESS);
 glDepthMask(GL_TRUE);
 glDisable(GL_BLEND);
 glDisable(GL_DEPTH_TEST);
 for(unsigned i=0;i<textures.size();++i){
  glActiveTexture(GL_TEXTURE0+i);
  glBindTexture(GL_TEXTURE_2D,textures[i]);
 }
 glActiveTexture(GL_TEXTURE0);
 SDL_GL_SetSwapInterval(check?0:frameSync?1:0);
 return result;
}
#else
#ifndef _WIN32
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif
// In the two-executable package, keep the parent alive while its sibling
// runs. Only an explicit Main Menu result brings back the original window.
static int enterFlight(bool check){
 SDL_Window *window=SDL_GL_GetCurrentWindow();
 if(!window)return 41;
 if(device){SDL_CloseAudioDevice(device);device=0;audioRunning=false;}
 if(!check)SDL_HideWindow(window);
 int result=-1;
#ifdef _WIN32
 std::wstring path(32768,L'\0');
 DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
 if(!n||n>=path.size())return 1;
 path.resize(n);
 path=(std::filesystem::path(path).parent_path()/L"Slipstream.exe").wstring();
 if(check)result=int(_wspawnl(_P_WAIT,path.c_str(),L"Slipstream.exe",L"--verify",L"black-sun",(wchar_t*)nullptr));
 else result=int(_wspawnl(_P_WAIT,path.c_str(),L"Slipstream.exe",L"--from-rookfall",
                      blackSunActive?L"--black-sun":L"--menu",storyPreview?L"--preview":nullptr,(wchar_t*)nullptr));
#else
 const auto path=std::filesystem::read_symlink("/proc/self/exe").parent_path()/"Slipstream";
 char name[]="Slipstream",test[]="--verify",scene[]="black-sun",story[]="--from-rookfall";
 char reveal[]="--black-sun",preview[]="--preview",menu[]="--menu";
 char* args[]={name,check?test:story,check?scene:(blackSunActive?reveal:menu),
               !check&&storyPreview?preview:nullptr,nullptr};
 pid_t pid;
 int status,err=posix_spawn(&pid,path.c_str(),nullptr,nullptr,args,environ);
 if(err)errno=err;
 else{
  pid_t done;
  do{done=waitpid(pid,&status,0);}while(done<0&&errno==EINTR);
  if(done==pid&&WIFEXITED(status))result=WEXITSTATUS(status);
 }
#endif
 if(result<0){perror("Cannot start Slipstream alongside Rookfall");return 1;}
 if(result==rookfallMenu)SDL_ShowWindow(window);
 return result;
}
#endif

static void returnFromFlight(){
 if(sandboxRun)leaveSandbox();
 show(Screen::Title,1);
 blackSun::reset();
}

static int verifyFlightReturn(SDL_Window* window){
#ifdef ROOK_BUNDLED
 auto context=SDL_GL_GetCurrentContext();
 const auto before=encodeProfile(profile,savedRun);
 for(int visit=0;visit<2;++visit){
  if(visit){
   blackSun::begin(true);
   blackSun::page=blackSun::count-1;
   storyLaunch=true;
  }
  int result=enterFlight(true,visit!=0);
  if(result!=rookfallMenu)return result?result:43;
  returnFromFlight();
  render();
  if(SDL_GL_GetCurrentWindow()!=window||SDL_GL_GetCurrentContext()!=context||
     screen!=Screen::Title||blackSunActive||storyLaunch||storyPreview||buttons.empty()||
     encodeProfile(profile,savedRun)!=before||glGetError()!=GL_NO_ERROR)return 44;
  SDL_GL_SwapWindow(window);
 }
 puts("Two Main Menu returns to Rookfall passed with original window, GL context and profile");
 return 0;
#else
 return enterFlight(true);
#endif
}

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
   if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
    const auto key=e.key.keysym.sym;
    int dir=key==SDLK_a||key==SDLK_LEFT?0:key==SDLK_d||key==SDLK_RIGHT?1:
            key==SDLK_w||key==SDLK_UP?2:key==SDLK_s||key==SDLK_DOWN?3:-1;
    if(dir>=0)inputKey(dir,e.type==SDL_KEYDOWN,e.key.repeat!=0);
   }
   if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)clearInput();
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
 if(storyLaunch)return enterFlight(false);
 SDL_Quit();return 0;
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
 tap(0,center);tap(1,center-vec2(0,38));
 for(int j=0;j<610&&blackSun::page<0;++j)tickFrame(1.f/60.f);
 tap(2,center-vec2(0,38));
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
 // Verify the ordinary exit and the ability to back up first.
 for(int i=0;i<460;++i)tickFrame(1.f/60);
 if(page!=-1||storyLaunch||storyGain!=1.f||!shot("fork.rgba"))return 81;
 inputKey(1,true,false);
 for(int i=0;i<100&&blackSunActive;++i)tickFrame(1.f/60);
 inputKey(1,false,false);
 if(blackSunActive||storyLaunch||flightUnlocked())return 82;
 command();
 inputKey(2,true,false);
 for(int i=0;i<96;++i)tickFrame(1.f/60);
 inputKey(2,false,false);
 const float dim=storyGain;
 inputKey(3,true,false);
 for(int i=0;i<55;++i)tickFrame(1.f/60);
 inputKey(3,false,false);
 if(dim>=1||storyGain<=dim)return 83;
 inputKey(5,true,false);command();
 inputKey(2,true,false);
 for(int frame=0;frame<60*90&&!storyLaunch;++frame){
  int previous=blackSun::page;
  float volume=storyGain;
  tickFrame(1.f/60);
  if(storyGain>volume)return 34;
  if(frame==135&&!shot("walk.rgba"))return 35;
  if(page<0&&storyGain<.025f&&volume>=.025f&&!shot("gone.rgba"))return 35;
  if(previous<0&&page==0)inputKey(2,false,false);
  if(page==4&&age>.49f&&age<.49f+1.f/60.f){
   const auto line=words();
   if(shown(line)==0||shown(line)>=line.size()||!shot("typing.rgba"))return 84;
   inputKey(4,true,false);inputKey(4,false,false);
   if(page!=4||shown(line)!=line.size()||!shot("filled.rgba"))return 85;
   inputKey(4,true,false);inputKey(4,false,false);
   if(page!=5||filled)return 86;
  }
  if(previous!=blackSun::page&&storyGain!=0.f)return 36;
  if(blackSun::age>=.8f&&blackSun::age<.8f+1.f/60.f){
   if(blackSun::page==0&&!shot("hello.rgba"))return 37;
   if(blackSun::page==1&&!shot("aurelia.rgba"))return 37;
   if(blackSun::page==2&&!shot("listen.rgba"))return 37;
   if(blackSun::page==6&&!shot("sova.rgba"))return 37;
   if(blackSun::page==blackSun::count-1&&!shot("code.rgba"))return 37;
  }
 }
 if(!storyLaunch||!blackSunActive||!storyPreview||!shot("last.rgba")||
    encodeProfile(profile,{})!=before||flightUnlocked())return 38;
 blackSun::reset();
 if(storyGain!=1.f||storyLaunch||blackSunActive||storyPreview)return 39;
 if(!capture){if(int code=verifyAureliaInput())return code;}
 puts("Floor 30 passed: optional exit, idle, backtracking, music fade, two-stage typing, launch and save isolation");
 return 0;
}
