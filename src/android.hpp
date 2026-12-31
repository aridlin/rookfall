#pragma once
#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/input.h>
#include <android/log.h>
#include <android/window.h>
#include <EGL/egl.h>
#include <aaudio/AAudio.h>
#include <atomic>
#include <ctime>
#include "file_slot.hpp"
#include "soundtrack_native.hpp"

static android_app* activity;
static void requestQuit(){ANativeActivity_finish(activity->activity);}
#include "photo_android.hpp"
static std::filesystem::path mobilePath(const char* name){return std::filesystem::path(activity->activity->internalDataPath)/name;}
static std::filesystem::path slotPath(){return mobilePath(saveProfileFilename("run.rf").c_str());}
unsigned runSeed(){return unsigned(std::chrono::steady_clock::now().time_since_epoch().count());}
void savePrefs(bool syncCloud){std::ofstream f(mobilePath("settings"));f<<accent<<' '<<sound<<' '<<best<<' '<<ditherIndex<<' '<<perf.enabled<<' '<<soundtrack<<' '<<accessibilityFlags()<<' '<<learnedCues<<' '<<darkMode<<' '<<rookStyle<<' '<<weaponStylesPacked<<' '<<mouseLook;
 for(int channel=0;channel<VolumeCount;++channel)f<<' '<<volumePercent(channel);
 f<<' '<<selectedTheme<<' '<<language<<' '<<cameraFov.offset<<' '<<lightingFlags<<' '<<int(barePiecesMode);
 if(syncCloud)nativeCloudChanged();
}
#include "cloud_native.hpp"
static AAsset* trackAssets[danceTrack+1]{};
static MusicBytes trackBytes[danceTrack+1]{};
static MusicBytes musicBytes(int track){
 if(track==brassPartyTrack)return {barkaMusic,sizeof barkaMusic};
 if(track==lineTrack){
  const auto imported=lineMusicBytes();
  if(imported.data)return imported;
 }
 return trackBytes[track];
}
static void chooseLineMusic(){
 JavaVM* vm=activity->activity->vm;JNIEnv* env=nullptr;
 bool attached=vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK;
 if(attached&&vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return;
 jobject owner=activity->activity->clazz;
 jclass klass=env->GetObjectClass(owner);
 if(klass){
  jmethodID method=env->GetMethodID(klass,"importLineMusic","()V");
  if(method)env->CallVoidMethod(owner,method);
  env->DeleteLocalRef(klass);
 }
 if(env->ExceptionCheck())env->ExceptionClear();
 if(attached)vm->DetachCurrentThread();
}
static void openTrackAssets(AAssetManager* manager){
 if(!manager)return;
 for(int i=1;i<=danceTrack;i++){
  if(i==brassPartyTrack)continue;
  const char* asset=i==danceTrack?danceMusicFile:i==kwietekTrack?kwietekMusicFile:i==shopTrack?shopMusicFile:i==lineTrack?"music-line.ogg":soundtracks[i].file;
  trackAssets[i]=AAssetManager_open(manager,asset,AASSET_MODE_BUFFER);
  if(trackAssets[i]){
   trackBytes[i]={static_cast<const unsigned char*>(AAsset_getBuffer(trackAssets[i])),
                  int(AAsset_getLength(trackAssets[i]))};
  }
 }
}
static AAudioStream* stream;
static std::chrono::steady_clock::time_point audioUntil;

static aaudio_data_callback_result_t androidAudio(AAudioStream* device,void*,void* buffer,int32_t count){
 float *out=static_cast<float*>(buffer);std::fill_n(out,2*count,0.f);
 mixGameAudio(out,count,AAudioStream_getSampleRate(device));
 blackSun::mixSpeech(out,count,AAudioStream_getSampleRate(device));
 return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void openAudio(){
 if(stream)return;
 AAudioStreamBuilder* builder=nullptr;if(AAudio_createStreamBuilder(&builder)!=AAUDIO_OK)return;
 AAudioStreamBuilder_setDirection(builder,AAUDIO_DIRECTION_OUTPUT);
 AAudioStreamBuilder_setFormat(builder,AAUDIO_FORMAT_PCM_FLOAT);AAudioStreamBuilder_setChannelCount(builder,2);
 AAudioStreamBuilder_setDataCallback(builder,androidAudio,nullptr);
 auto status=AAudioStreamBuilder_openStream(builder,&stream);AAudioStreamBuilder_delete(builder);
 if(status!=AAUDIO_OK){stream=nullptr;return;}
 if(AAudioStream_requestStart(stream)!=AAUDIO_OK){AAudioStream_close(stream);stream=nullptr;}
}
static void wakeDialogue(){
 openAudio();
 audioUntil=std::chrono::steady_clock::now()+std::chrono::milliseconds(800);
}
void audioWake(){if(sound&&screen==Screen::Play)openAudio();}
static void setSoundtrack(int track,bool playing){
 requestMusic(track,playing);
 if(playing)openAudio();
}
static void outputClip(int id,float gain){
 openAudio();
 if(!stream||!soundCues.push(id,gain))return;
 auto duration=std::chrono::milliseconds(clipMilliseconds(id)+700);
 audioUntil=std::max(audioUntil,std::chrono::steady_clock::now()+duration);
}
static void suspendAudio(){
 if(stream){AAudioStream_requestStop(stream);AAudioStream_close(stream);stream=nullptr;}
 soundCues.clear();for(auto &v:voices)v={};
 audioUntil={};
}
static int waitForAudioTail(){
 if(!stream)return -1;
 if(sound&&(soundtrackPlaying()||screen==Screen::Play||screen==Screen::Selfie||screen==Screen::Puzzle))return -1;
 auto remaining=audioUntil-std::chrono::steady_clock::now();
 if(remaining>decltype(remaining){0})return std::chrono::ceil<std::chrono::milliseconds>(remaining).count();
 suspendAudio();
 return -1;
}
static EGLDisplay display=EGL_NO_DISPLAY;
static EGLSurface surface=EGL_NO_SURFACE;static EGLContext context=EGL_NO_CONTEXT;
static bool focusedActivity=false;static int fingerId=-1;
static void releaseWindow(){
 if(display!=EGL_NO_DISPLAY){
  eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
  if(surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);
  if(context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);
  eglTerminate(display);
 }
 display=EGL_NO_DISPLAY;surface=EGL_NO_SURFACE;context=EGL_NO_CONTEXT;
}
static bool attachWindow(){
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(!eglInitialize(display,nullptr,nullptr))return false;
 EGLConfig cfg;EGLint count,visual;
 EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
 if(!eglChooseConfig(display,attrs,&cfg,1,&count)||count<1)return false;
 eglGetConfigAttrib(display,cfg,EGL_NATIVE_VISUAL_ID,&visual);ANativeWindow_setBuffersGeometry(activity->window,0,0,visual);
 EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ctx);
 surface=eglCreateWindowSurface(display,cfg,activity->window,nullptr);
 if(context==EGL_NO_CONTEXT||surface==EGL_NO_SURFACE||!eglMakeCurrent(display,surface,surface,context))return false;
 // The passage grid survives Home, but its wall and floor buffers
 // belong to the previous EGL context. Rebuild them on the next frame.
 blackSun::passage::baked=false;
 initGame();eglSwapInterval(display,1);return true;
}
static void mobilePause(){
 if(blackSunActive)blackSun::pointerInput(3,{});
 balance::focus(false);
 fingerId=-1;cancelSandboxChord();if(onlineMatch())roomFocusLost();else{clearInput();pauseRun();}refreshSoundtrack(false);checkpoint();if(serviceTime()>=nextCloudUpload)flushCloudQueue();suspendAudio();
}
static float systemBottom(){
 JavaVM* vm=activity->activity->vm;JNIEnv* env=nullptr;
 bool attached=vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK;
 if(attached&&vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return 0;
 env->PushLocalFrame(12);
 auto call=[&](jobject obj,const char* method,const char* signature)->jobject{
  if(!obj||env->ExceptionCheck())return nullptr;
  auto id=env->GetMethodID(env->GetObjectClass(obj),method,signature);
  return id?env->CallObjectMethod(obj,id):nullptr;
 };
 jobject window=call(activity->activity->clazz,"getWindow","()Landroid/view/Window;");
 jobject decor=call(window,"getDecorView","()Landroid/view/View;");
 jobject insets=call(decor,"getRootWindowInsets","()Landroid/view/WindowInsets;");
 int result=0;
 if(insets){auto id=env->GetMethodID(env->GetObjectClass(insets),"getStableInsetBottom","()I");
  if(id)result=env->CallIntMethod(insets,id);}
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);if(attached)vm->DetachCurrentThread();return result;
}
static void command(android_app*,int32_t cmd){
 switch(cmd){
 case APP_CMD_INIT_WINDOW:
  if(activity->window&&!attachWindow()){__android_log_print(ANDROID_LOG_ERROR,"Rookfall","EGL initialization failed: %x",eglGetError());releaseWindow();ANativeActivity_finish(activity->activity);}break;
 case APP_CMD_GAINED_FOCUS:balance::focus(true);focusedActivity=renderRequested=true;bottomInsetPx=systemBottom();loadLineMusic(mobilePath(lineMusicFile));refreshSoundtrack();break;
 case APP_CMD_CONTENT_RECT_CHANGED:renderRequested=true;bottomInsetPx=systemBottom();break;
 case APP_CMD_LOST_FOCUS:case APP_CMD_PAUSE:focusedActivity=false;mobilePause();break;
 case APP_CMD_TERM_WINDOW:mobilePause();releaseWindow();break;
 case APP_CMD_SAVE_STATE:checkpoint();break;
 }
}
static int androidPadIds[]={-1,-1};
static unsigned androidPadKeys[2]{},androidPadHats[2]{};
static vec2 androidPadSticks[2]{};
static int androidPadSlot(int id){
 for(int i=0;i<2;++i)if(androidPadIds[i]==id)return i;
 for(int i=0;i<2;++i)if(androidPadIds[i]<0){androidPadIds[i]=id;return i;}
 return -1;
}
static int32_t androidInput(android_app*,AInputEvent* e){
 int source=AInputEvent_getSource(e);
 if((source&AINPUT_SOURCE_GAMEPAD)==AINPUT_SOURCE_GAMEPAD||
    (source&AINPUT_SOURCE_JOYSTICK)==AINPUT_SOURCE_JOYSTICK){
  int slot=androidPadSlot(AInputEvent_getDeviceId(e));
  if(slot<0)return 0;
  if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_MOTION){
   float x=AMotionEvent_getAxisValue(e,AMOTION_EVENT_AXIS_X,0),y=AMotionEvent_getAxisValue(e,AMOTION_EVENT_AXIS_Y,0);
   float hatX=AMotionEvent_getAxisValue(e,AMOTION_EVENT_AXIS_HAT_X,0),hatY=AMotionEvent_getAxisValue(e,AMOTION_EVENT_AXIS_HAT_Y,0);
   androidPadSticks[slot]={x,y};
   androidPadHats[slot]=(hatX<-.5f?1u:0)|(hatX>.5f?2u:0)|(hatY<-.5f?4u:0)|(hatY>.5f?8u:0);
  }else if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY){
   constexpr int actions[]={AKEYCODE_DPAD_LEFT,AKEYCODE_DPAD_RIGHT,AKEYCODE_DPAD_UP,AKEYCODE_DPAD_DOWN,
    AKEYCODE_BUTTON_A,AKEYCODE_BUTTON_B,AKEYCODE_BUTTON_X,AKEYCODE_BUTTON_Y,AKEYCODE_BUTTON_START,AKEYCODE_BUTTON_SELECT};
   auto* found=std::find(std::begin(actions),std::end(actions),AKeyEvent_getKeyCode(e));
   if(found==std::end(actions))return 0;
   unsigned bit=1u<<(found-actions);
   if(AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN)androidPadKeys[slot]|=bit;
   else androidPadKeys[slot]&=~bit;
  }
  updatePad(slot,androidPadHats[slot]|androidPadKeys[slot],androidPadSticks[slot],localPadInput);
  return 1;
 }
 if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY&&AKeyEvent_getKeyCode(e)==AKEYCODE_BACK){
  if(AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_UP){if(blackSunActive)blackSun::advance(true);else if(debugConsoleOpen)sandboxChordKey(27,true,false);else if(screen==Screen::Title)requestQuit();else platformGameKey(5,true,false);}
  return 1;
 }
 if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY){
  int key=AKeyEvent_getKeyCode(e);
  if(blackSunActive){
   int dir=key==AKEYCODE_W||key==AKEYCODE_DPAD_UP?2:key==AKEYCODE_S||key==AKEYCODE_DPAD_DOWN?3:
           key==AKEYCODE_A||key==AKEYCODE_DPAD_LEFT?0:key==AKEYCODE_D||key==AKEYCODE_DPAD_RIGHT?1:-1;
   if(dir>=0)platformGameKey(dir,AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN,AKeyEvent_getRepeatCount(e)!=0);
   if(AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN&&AKeyEvent_getRepeatCount(e)==0){
    if(key==AKEYCODE_ESCAPE)blackSun::advance(true);
    else if(key==AKEYCODE_ENTER||key==AKEYCODE_SPACE||key==AKEYCODE_NUMPAD_ENTER)blackSun::advance(false);
   }
   return 1;
  }
  if(screen==Screen::Rooms&&enteringCode&&AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN&&AKeyEvent_getRepeatCount(e)==0){
   if(key>=AKEYCODE_0&&key<=AKEYCODE_9){invoke(10+key-AKEYCODE_0);return 1;}
   if(key>=AKEYCODE_NUMPAD_0&&key<=AKEYCODE_NUMPAD_9){invoke(10+key-AKEYCODE_NUMPAD_0);return 1;}
   if(key==AKEYCODE_DEL){invoke(20);return 1;}
   if(key==AKEYCODE_ENTER||key==AKEYCODE_NUMPAD_ENTER){invoke(21);return 1;}
  }
  char chord=key==AKEYCODE_GRAVE?'`':key>=AKEYCODE_A&&key<=AKEYCODE_Z?char('a'+key-AKEYCODE_A):
   key==AKEYCODE_ENTER||key==AKEYCODE_NUMPAD_ENTER?'\r':key==AKEYCODE_DEL?'\b':key==AKEYCODE_TAB?'\t':key==AKEYCODE_ESCAPE?27:key==AKEYCODE_SPACE?' ':key>=AKEYCODE_0&&key<=AKEYCODE_9?char('0'+key-AKEYCODE_0):0;
  if(sandboxChordKey(chord,AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN,AKeyEvent_getRepeatCount(e)!=0))return 1;
  if(screen==Screen::DungeonMap||key==AKEYCODE_M){
   int action=key==AKEYCODE_M?mapKey:key==AKEYCODE_SPACE||key==AKEYCODE_ENTER?4:
    key==AKEYCODE_ESCAPE?5:key==AKEYCODE_Q?18:key==AKEYCODE_W||key==AKEYCODE_DPAD_UP?2:
    key==AKEYCODE_S||key==AKEYCODE_DPAD_DOWN?3:key==AKEYCODE_A||key==AKEYCODE_DPAD_LEFT?0:
    key==AKEYCODE_D||key==AKEYCODE_DPAD_RIGHT?1:-1;
   if(action>=0){platformGameKey(action,AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN,AKeyEvent_getRepeatCount(e)!=0);return 1;}
  }
  if((key==AKEYCODE_Q||key==AKEYCODE_T)&&screen==Screen::Play){
   platformGameKey(key==AKEYCODE_T?tauntKey:18,AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN,AKeyEvent_getRepeatCount(e)!=0);
   return 1;
  }
  return 0;
 }
 if(AInputEvent_getType(e)!=AINPUT_EVENT_TYPE_MOTION)return 0;
 int action=AMotionEvent_getAction(e),type=action&AMOTION_EVENT_ACTION_MASK;
 if(type==AMOTION_EVENT_ACTION_CANCEL){fingerId=-1;platformPointer(3,0,0,true);return 1;}
 size_t idx=(action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
 if(type==AMOTION_EVENT_ACTION_MOVE){for(idx=0;idx<AMotionEvent_getPointerCount(e);idx++)if(AMotionEvent_getPointerId(e,idx)==fingerId)break;}
 if(idx>=AMotionEvent_getPointerCount(e))return 1;
 int id=AMotionEvent_getPointerId(e,idx),phase=1;
 if(type==AMOTION_EVENT_ACTION_DOWN||type==AMOTION_EVENT_ACTION_POINTER_DOWN){if(fingerId>=0){if(auto fingers=AMotionEvent_getPointerCount(e);fingers>=2&&fingers<=4)platformPointer(int(fingers)+2,AMotionEvent_getX(e,idx)/fw,AMotionEvent_getY(e,idx)/fh,true);return 1;}fingerId=id;phase=0;}
 else if(type==AMOTION_EVENT_ACTION_UP||type==AMOTION_EVENT_ACTION_POINTER_UP)phase=2;
 if(id!=fingerId)return 1;
 platformPointer(phase,AMotionEvent_getX(e,idx)/fw,AMotionEvent_getY(e,idx)/fh,true);if(phase==2)fingerId=-1;return 1;
}
extern "C" bool storyFlight(android_app*,bool,bool);
void android_main(android_app* app){
 activity=app;app->onAppCmd=command;app->onInputEvent=androidInput;
 openTrackAssets(app->activity->assetManager);
 ANativeActivity_setWindowFlags(app->activity,AWINDOW_FLAG_FULLSCREEN,0);
 show(Screen::Title,1);touch=true;
 std::ifstream prefs(mobilePath("settings"));int a,b,hi,d;
 if(prefs>>a>>b>>hi>>d){accent=std::clamp(a,0,accentCount-1);sound=b;best=hi;ditherIndex=std::clamp(d,0,5);int graph=0;if(prefs>>graph)perf.enabled=graph!=0;int m=1;if(prefs>>m)soundtrack=loadSoundtrack(m);int access=0;if(prefs>>access)loadAccessibilityFlags(access);unsigned lessons=0;if(prefs>>lessons)learnedCues=lessons&lessonMask;
  int dark=0,rook=0,mouse=0;unsigned weaponLook=0;
  if(prefs>>dark)darkMode=dark!=0;
  if(prefs>>rook>>weaponLook)loadCosmetics(rook,weaponLook);
  if(prefs>>mouse)mouseLook=mouse!=0;
  for(int channel=0,level=0;channel<VolumeCount&&prefs>>level;++channel)loadVolume(channel,level);
  int theme=ClassicTheme;
  if(prefs>>theme)loadTheme(theme);
  int lang=0;if(prefs>>lang)language=std::clamp(lang,0,3);
  int fov=0;if(prefs>>fov)cameraFov.set(fov);
  int lights;if(prefs>>lights)loadLighting(lights);
  int bare;barePiecesMode=(prefs>>bare)&&bare==1;
 }
 loadSaveProfile();loadSlot();balance::consent=readBalanceConsent();restoreNativeBalance();loadCloudLink();
 if(needsNativeSetup(mobilePath("settings")))startSetup();
 using Clock=std::chrono::steady_clock;auto last=Clock::now();
 int wait=0;
 while(!app->destroyRequested){
  android_poll_source* event=nullptr;
  int timeout=focusedActivity&&surface!=EGL_NO_SURFACE?wait:-1;
  auto preceding=screen;
  int ident=ALooper_pollOnce(timeout,nullptr,nullptr,(void**)&event);
  if(ident>=0&&event)event->process(app,event);
  if(app->destroyRequested||!focusedActivity||surface==EGL_NO_SURFACE){last=Clock::now();continue;}
  EGLint w,h;eglQuerySurface(display,surface,EGL_WIDTH,&w);eglQuerySurface(display,surface,EGL_HEIGHT,&h);resizeGame(w,h);
  auto now=Clock::now();
  float elapsed=timeout!=0&&preceding!=screen?0:std::chrono::duration<float>(now-last).count();
  pumpNativeServices(elapsed);

  bool presented=runFrame(elapsed);last=now;
  if(storyLaunch){
   bool accepted=storyFlight(app,blackSunActive,storyPreview);
   if(accepted){
    checkpoint(true);
    if(sandboxRun)leaveSandbox();
    show(Screen::Title,1);
   }else saveError=true;
   blackSun::reset();
  }
  wait=eventWait(presented);
  if((nativeCloudPolling()||socialNativeIdlePoll())&&(wait<0||wait>1000))wait=1000;
  if(nativeServicesActive()&&(wait<0||wait>35))wait=35;
  int audioWait=waitForAudioTail();
  if(audioWait>=0&&(wait<0||audioWait<wait))wait=audioWait;
  if(presented&&!eglSwapBuffers(display,surface)){mobilePause();releaseWindow();}
 }
 balance::close(coopActive?"leave":"suspend");balance::pump();
 mobilePause();releaseWindow();
 musicStream.reset();
 for(int i=1;i<=danceTrack;i++){
  if(trackAssets[i])AAsset_close(trackAssets[i]);
  trackAssets[i]=nullptr;trackBytes[i]={};
 }
 nativeServicesShutdown();
}
