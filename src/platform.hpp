#include "photo_name.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
EM_JS(void, openReleaseAsset,(int platform,const char* version),{
 const names=['Rookfall-Linux-x64','Rookfall-Windows-x64.exe','Rookfall-Android.apk'];
 const link=document.createElement('a');
 link.href='https://github.com/aridlin/rookfall/releases/download/v'+
  encodeURIComponent(UTF8ToString(version))+'/'+names[platform];
 link.click();
});
static void downloadNative(int platform){openReleaseAsset(platform,ROOKFALL_VERSION);}
EM_JS(int,downloadPhoto,(const char* filename),{
 try{
  // Run synchronously inside the actual shutter input while the clean WebGL
  // drawing buffer and the browser's download gesture are both available.
  let png=document.getElementById('canvas').toDataURL('image/png');
  if(!png.startsWith('data:image/png;'))return 0;
  let a=document.createElement('a');a.href=png;a.download=UTF8ToString(filename);
  document.body.appendChild(a);a.click();a.remove();return 1;
 }catch(e){return 0;}
});
static const char* exportPhoto(){return downloadPhoto(photoFilename().c_str())?"DOWNLOAD STARTED":"SAVE FAILED";}
EM_JS(void,webWake,(),{
 try{if(!Module.audio){
  const Audio=window.AudioContext||window.webkitAudioContext;
  Module.audio=new Audio();Module.sounds=[];
  Module.audioLimiter=Module.audio.createDynamicsCompressor();
  Module.audioLimiter.threshold.value=-5;Module.audioLimiter.knee.value=6;
  Module.audioLimiter.connect(Module.audio.destination);
  Module.musicBus=Module.audio.createGain();
  Module.musicBus.connect(Module.audioLimiter);
  Module.effectsGain=Module.audio.createGain();
  Module.effectsGain.gain.value=Module.effectsLevel??1;
  Module.effectsGain.connect(Module.audioLimiter);
 }
 if(Module.audio.state!=="running"&&Module.audio.state!=="closed")Module.audio.resume().catch(()=>{});}catch(e){}
});
EM_JS(void,webClip,(int id,const float* samples,int length,int sampleRate,float gain,float pitch,int wakePending,int duck),{
 let ctx=Module.audio;if(!ctx||ctx.state==="closed"||(!wakePending&&ctx.state!=="running"))return;
 let buffer=Module.sounds[id];
 if(!buffer){buffer=ctx.createBuffer(1,length,sampleRate);buffer.copyToChannel(HEAPF32.subarray(samples>>2,(samples>>2)+length),0);Module.sounds[id]=buffer;}
 let node=ctx.createBufferSource(),volume=ctx.createGain();
 node.buffer=buffer;node.playbackRate.value=pitch;volume.gain.value=gain;
 node.connect(volume);volume.connect(Module.effectsGain);
 node.onended=()=>{node.disconnect();volume.disconnect();};
 if(duck&&Module.effectsGain.gain.value>0){
  const now=ctx.currentTime,level=Module.musicBus.gain;
  level.cancelScheduledValues(now);
  level.setTargetAtTime(.74,now,.008);
  level.setTargetAtTime(1,now+.10,.062);
 }
 node.start();
});
EM_JS(void,retryWebMusicAfterInput,(),{
 const player=Module.trackPlayer;
 if(Module.trackShouldPlay&&player?.paused)player.play().catch(()=>{});
});
void audioWake(){webWake();retryWebMusicAfterInput();}
static void outputClip(int id,float gain){webClip(id,clips[id].data(),clips[id].size(),audioSampleRate,gain,cuePitch(id),id==WhiteFreezeCue,duckMusicFor(id,gain));}
EM_JS(void,applyWebScore,(unsigned cutoff,unsigned gain,unsigned speed),{
 const p=Module.trackPlayers?.regular;
 if(!p||!p.scoreFilter)return;
 const now=Module.audio.currentTime;
 p.scoreFilter.frequency.setTargetAtTime(cutoff,now,.035);
 p.scoreLevel.gain.setTargetAtTime(gain/100,now,.035);
 if(p.playbackRate!==speed/100)p.playbackRate=speed/100;
});
static void webScoreMix(unsigned cutoff,unsigned gain,unsigned speed){applyWebScore(cutoff,gain,speed);}
EM_JS(void,webSoundtrack,(const char* filename,int playing,float volume,const unsigned char* cue,int bytes,unsigned serial,int preload),{
 const file=UTF8ToString(filename);
 Module.trackShouldPlay=!!playing;
 const lane=file==='@papaj'?'papaj':file==='@line'?'line':file==='music-shop.ogg'?'shop':file==='music-kwietek.ogg'?'kwietek':file==='music-dance.ogg'?'dance':'regular';
 const players=Module.trackPlayers||=(Object.create(null));
 if(Module.trackPlayer&&Module.trackPlayer!==players[lane])Module.trackPlayer.pause();
 if(!file){
  Module.trackPlayer?.pause();
  return;
 }
 let player=players[lane];
 if(!player&&!playing&&!preload)return;
 if(!player){
  player=players[lane]=new Audio();
  player.loop=lane!=='papaj';player.preload=preload?"auto":"none";
  if(Module.audio){
   const gain=Module.audio.createGain();
   Module.audio.createMediaElementSource(player).connect(gain);
   if(lane==='regular'){
    player.preservesPitch=false;
    player.scoreFilter=Module.audio.createBiquadFilter();
    player.scoreFilter.frequency.value=20000;
    player.scoreFilter.Q.value=-3;
    player.scoreLevel=Module.audio.createGain();
    gain.connect(player.scoreFilter).connect(player.scoreLevel).connect(Module.musicBus);
   }else gain.connect(Module.musicBus);
   player.rookfallGain=gain;
  }
 }
 player.rookfallBaseVolume=volume;
 player.rookfallVolume=volume*(Module.musicLevel??1);
 if(player.rookfallGain)player.rookfallGain.gain.value=player.rookfallVolume;
 else player.volume=player.rookfallVolume;
 Module.trackPlayer=player;
 if(lane==='papaj'&&!player.rookfallCue){
  player.rookfallCue=URL.createObjectURL(new Blob([HEAPU8.slice(cue,cue+bytes)],{type:'audio/mpeg'}));
 }
 let source=lane==='papaj'?player.rookfallCue:file;
 if(lane==='line')source=Module.lineMusicUrl||(player.canPlayType('audio/ogg; codecs="opus"')?
  'music-line.ogg?v=ascent':'music-line.mp3?v=ascent');
 if(file.endsWith('.ogg')&&!player.canPlayType('audio/ogg; codecs="opus"'))
  source=file.slice(0,-4)+'.mp3';
 if(source!==player.rookfallFile){
  player.rookfallFile=source;
  player.pause();
  if(source&&Module.bundledMusic){
   player.src=Module.bundledMusic(source);
  }else if(source){
   const base=document.querySelector('script[src$="rook-runtime.js"]').src;
   player.src=new URL(source,base).href;
  }else{player.removeAttribute("src");player.load();}
 }
 if((lane==='papaj'||lane==='kwietek')&&player.rookfallSerial!==serial){
  player.currentTime=0;
  player.rookfallSerial=serial;
 }
 if(playing&&player.paused)player.play().catch(()=>{});
 else if(!playing&&!player.paused)player.pause();
});
EM_JS(void,webVolumeLevels,(float music,float effects),{
 Module.musicLevel=music;Module.effectsLevel=effects;
 if(Module.effectsGain)Module.effectsGain.gain.value=effects;
 for(const player of Object.values(Module.trackPlayers||{})){
  player.rookfallVolume=player.rookfallBaseVolume*music;
  if(player.rookfallGain)player.rookfallGain.gain.value=player.rookfallVolume;
  else player.volume=player.rookfallVolume;
 }
});
static void applyWebVolumes(){webVolumeLevels(channelGain(MusicVolume),channelGain(EffectsVolume));}
static void setSoundtrack(int track,bool playing){
 if(playing)webWake();
 const char* file=track==brassPartyTrack?"@papaj":track==lineTrack?"@line":
                  track==shopTrack?shopMusicFile:track==kwietekTrack?kwietekMusicFile:track==danceTrack?danceMusicFile:soundtracks[track].file;
 const bool boss=track==kwietekTrack;
 webSoundtrack(file,playing,trackGain(track),barkaMusic,sizeof barkaMusic,boss?kwietekMusicSerial:brassPartySerial,boss&&sound&&soundtrack>0);
}
EM_JS(void,webLineMusic,(int choose,int limit),{
 const apply=file=>{
  if(!file||!file.size||file.size>limit)return;
  if(Module.lineMusicUrl)URL.revokeObjectURL(Module.lineMusicUrl);
  Module.lineMusicUrl=URL.createObjectURL(file);
  _gameWake();
 };
 const open=()=>new Promise((resolve,reject)=>{
  const request=indexedDB.open('rookfall-line-music',1);
  request.onupgradeneeded=()=>request.result.createObjectStore('audio');
  request.onsuccess=()=>resolve(request.result);
  request.onerror=()=>reject(request.error);
 });
 if(!choose){
  open().then(db=>{
   const read=db.transaction('audio').objectStore('audio').get('line');
   read.onsuccess=()=>{if(!Module.lineMusicUrl)apply(read.result);db.close();};
   read.onerror=()=>db.close();
  }).catch(()=>{});
  return;
 }
 const input=document.createElement('input');input.type='file';input.accept='audio/mpeg,.mp3';
 input.onchange=()=>{
  const file=input.files[0];
  if(!file||!file.size||file.size>limit)return;
  apply(file);
  open().then(db=>{
   const write=db.transaction('audio','readwrite');write.objectStore('audio').put(file,'line');
   write.oncomplete=write.onerror=()=>db.close();
  }).catch(()=>{});
 };
 input.click();
});
static bool lineMusicAvailable(){return true;}
static void chooseLineMusic(){webLineMusic(1,lineMusicLimit);}
EM_JS(int,readPref,(int n),{try{return Number(localStorage.getItem('rookfall.cpp.'+n)?? (n>=12&&n<15?100:n===1?1:n===5?-1:0))|0;}catch(e){return n>=12&&n<15?100:n===1?1:n===5?-1:0;}});
EM_JS(void,writePref,(int n,int value),{try{localStorage.setItem('rookfall.cpp.'+n,value);}catch(e){}});
EM_JS(void,cloudPreferencesChanged,(),{globalThis.rookCloud?.changed();});
void savePrefs(bool syncCloud){writePref(0,accent);writePref(1,sound);writePref(2,best);writePref(3,ditherIndex+1);writePref(4,perf.enabled);writePref(5,soundtrack);writePref(6,accessibilityFlags());writePref(7,int(learnedCues));writePref(8,darkMode);writePref(9,rookStyle);writePref(10,int(weaponStylesPacked));writePref(11,mouseLook);
 for(int channel=0;channel<VolumeCount;++channel)writePref(12+channel,volumePercent(channel));
 writePref(15,selectedTheme);writePref(16,language);writePref(17,cameraFov.offset);writePref(18,lightingFlags+1);
 writePref(19,barePiecesMode);
 if(syncCloud&&!setupReplay)cloudPreferencesChanged();}
static void loadWebPrefs(){
 accent=std::clamp(readPref(0),0,accentCount-1);sound=readPref(1)!=0;best=readPref(2);perf.enabled=readPref(4)!=0;
 soundtrack=loadSoundtrack(readPref(5));loadAccessibilityFlags(readPref(6));learnedCues=unsigned(readPref(7))&lessonMask;
 darkMode=readPref(8)!=0;loadCosmetics(readPref(9),unsigned(readPref(10)));mouseLook=readPref(11)!=0;
 const int dither=readPref(3);
 ditherIndex=dither>=1&&dither<=6?dither-1:1;
 for(int channel=0;channel<VolumeCount;++channel)loadVolume(channel,readPref(12+channel));
 loadTheme(readPref(15));language=std::clamp(readPref(16),0,3);cameraFov.set(readPref(17));
 const int lights=readPref(18);if(lights>0)loadLighting(lights-1);
 barePiecesMode=readPref(19)==1;
 applyWebVolumes();
}
EM_JS(int, pollWebCloud,(bool safe),{return Number(globalThis.rookCloud?.poll(safe)===true);});
EM_JS(int,slotLength,(),{
 try{
  let hex=localStorage.getItem(globalThis.rookCloud?.slot ?? 'rookfall.run.1')||"";
  Module.slotHex=hex;
  return (hex.length&1)||/[^0-9a-f]/i.test(hex)?0:hex.length/2;
 }catch(e){return 0;}
});
EM_JS(void,slotRead,(unsigned char* dest,int n),{
 let hex=Module.slotHex,bytes=HEAPU8.subarray(dest,dest+n);
 if(typeof bytes.setFromHex==='function'){bytes.setFromHex(hex);return;}
 const nibble=code=>code<=57?code-48:(code|32)-87;
 for(let i=0;i<n;i++)bytes[i]=(nibble(hex.charCodeAt(2*i))<<4)|nibble(hex.charCodeAt(2*i+1));
});
EM_JS(int,slotWrite,(const unsigned char* src,int n),{
 try{
  let key=globalThis.rookCloud?.slot ?? 'rookfall.run.1',before=localStorage.getItem(key)||"";
  if(before!==(Module.slotHex||""))return 0;
  let bytes=HEAPU8.subarray(src,src+n),hex;
  if(typeof bytes.toHex==='function')hex=bytes.toHex();
  else{
   let table=Module.saveHexTable;
   if(!table)table=Module.saveHexTable=Array.from({length:256},(_,i)=>i.toString(16).padStart(2,"0"));
   let encoded=new Array(n);
   for(let i=0;i<n;i++)encoded[i]=table[bytes[i]];
   hex=encoded.join("");
  }
  localStorage.setItem(key,hex);Module.slotHex=hex;globalThis.rookCloud?.changed();return 1;
 }catch(e){return 0;}
});
static Bytes readSlot(){int n=slotLength();if(n<=0||n>int(saveLimit))return {};Bytes b(n);slotRead(b.data(),n);return b;}
static bool writeSlot(const Bytes&,const Bytes& b){return slotWrite(b.data(),b.size());}
EM_JS(int,needsWebSetup,(),{
 try{
  const state=localStorage.getItem('rookfall.setup.1');
  if(state!==null)return Number(state==='pending');
  return Number(!localStorage.getItem('rookfall.run.1')&&!localStorage.getItem('rookfall.cloud.1')&&
   localStorage.getItem('rookfall.cpp.0')===null);
 }catch(e){return 0;}
});
EM_JS(void,writeWebSetup,(bool complete),{
 try{localStorage.setItem('rookfall.setup.1',complete?'done':'pending');}catch(e){}
});
static void saveSetupState(bool complete){writeWebSetup(complete);}
static void loadSaveProfile(){saveProfile=EM_ASM_INT({return globalThis.rookCloud?.profile ?? 0;});}
static bool selectSaveProfile(int index){
 return EM_ASM_INT({return Number(globalThis.rookCloud?.selectProfile($0) ?? false);},index)!=0;
}
static bool saveSetupBackup(){return EM_ASM_INT({return Number(globalThis.rookCloud?.backupSetup() ?? false);})!=0;}
EM_JS(int,webReadBalance,(),{try{return localStorage.getItem('rookfall.balance.v1')==='1';}catch(e){return 0;}});
EM_JS(int,webInitBalance,(),{
 try{
  const key='rookfall.balance.v1',saved=localStorage.getItem(key);
  if(saved!==null)return saved==='1';
  localStorage.setItem(key,'1');
  return 1;
 }catch(e){return 0;}
});
EM_JS(void,prepareWebBalanceOutbox,(),{
 const prefix='rookfall.balance.outbox.';
 const capacity=8;
 const expiration=7*24*60*60*1000;
 const read=()=>{
  const keys=Object.keys(localStorage).filter(key=>key.startsWith(prefix));
  const now=Date.now();
  const result=[];
  for(const key of keys){
   const value=localStorage.getItem(key) || "";
   const time=Number(value.slice(0,13));
   if(!time||time>now+86400000||now-time>expiration||value.length<16||value.length>32782){
    localStorage.removeItem(key);
    continue;
   }
   result.push({key,time,body:value.slice(14)});
  }
  result.sort((a,b)=>a.time-b.time || a.key.localeCompare(b.key));
  return result;
 };
 const keyOf=body=>{
  const {run,seq}=JSON.parse(body);
  return /^[a-f0-9]{32}$/.test(run)&&Number.isSafeInteger(seq)&&seq>=0 ? prefix+run+':'+seq : null;
 };
 Module.balanceOutbox={
  clear(){
   for(const key of Object.keys(localStorage))
    if(key.startsWith(prefix))localStorage.removeItem(key);
  },
  keep(body){
   if(localStorage.getItem('rookfall.balance.v1')!=='1')return;
   const key=keyOf(body);
   if(!key||localStorage.getItem(key)!==null)return;
   const entries=read();
   for(let i=0;i<entries.length-capacity+1;++i)localStorage.removeItem(entries[i].key);
   localStorage.setItem(key,Date.now()+' '+body);
  },
  remove(body){
   const key=keyOf(body);
   if(key)localStorage.removeItem(key);
  },
  restore(){
   if(localStorage.getItem('rookfall.balance.v1')!=='1')return [];
   return read().slice(-capacity).map(record=>record.body);
  },
 };
});
EM_JS(int,webSaveBalance,(int enabled),{
 try{
  localStorage.setItem('rookfall.balance.v1',enabled?'1':'0');
  if(!enabled)Module.balanceOutbox?.clear();
  return 1;
 }catch(e){return 0;}
});
EM_JS(void,webRetainBalance,(const char* payload),{
 try{Module.balanceOutbox?.keep(UTF8ToString(payload));}catch(e){}
});
EM_JS(int,webRestoreBalance,(char* output,int size),{
 try{
  if(!Module.restoringBalance)Module.restoringBalance=Module.balanceOutbox.restore();
  const next=Module.restoringBalance.shift();
  if(!next)return 0;
  stringToUTF8(next,output,size);
  return 1;
 }catch(e){return 0;}
});
static void restoreWebBalance(){
 // One outstanding batch plus seven waiting matches the persistent outbox.
 std::string body(32769,'\0');
 if(webRestoreBalance(body.data(),int(body.size())))balance::current.assign(body.c_str());
 while(balance::pending.size()<7&&webRestoreBalance(body.data(),int(body.size())))
  balance::pending.emplace_back(body.c_str());
}
static bool balanceWriteFailed=false;
static bool readBalanceConsent(){return !balance::excludedSession&&!balanceWriteFailed&&webReadBalance()!=0;}
static bool storeBalanceConsent(bool enabled){
 balanceWriteFailed=!webSaveBalance(enabled);
 return !balanceWriteFailed;
}
EM_JS(void,webBalanceNonce,(uint32_t* words),{try{crypto.getRandomValues(HEAPU32.subarray(words>>2,(words>>2)+4));}catch(e){}});
static void balanceNonce(uint32_t* words){webBalanceNonce(words);}
EM_JS(void,webBalancePlayerId,(char* output),{
 try {
  const id=globalThis.rookCloud?.balancePlayerId() || "";
  stringToUTF8(id,output,33);
 }catch(e){}
});
static std::string balancePlayerId(){
 char id[33]{};
 webBalancePlayerId(id);
 return id;
}
EM_JS(void,webBalancePost,(const char* payload),{
 try{if(localStorage.getItem('rookfall.balance.v1')!=='1'){Module.balanceStatus=-2;return;}}
 catch(e){Module.balanceStatus=-2;return;}
 const request=new AbortController();Module.balanceRequest=request;Module.balanceStatus=-1;
 const timer=setTimeout(()=>request.abort(),6000);
 const body=UTF8ToString(payload);
 fetch(new URL("telemetry-v1",document.baseURI),{method:"POST",body,credentials:"omit",
  referrerPolicy:"no-referrer",redirect:"error",cache:"no-store",keepalive:true,signal:request.signal})
 .then(response=>{
  const status=response.status;
  if((status>=200&&status<300)||(status>=400&&status<500&&status!==408&&status!==429)){
   try{Module.balanceOutbox?.remove(body);}catch(e){}
  }
  Module.balanceStatus=status;
 },()=>{Module.balanceStatus=0;})
 .finally(()=>{clearTimeout(timer);});
});
EM_JS(int,webBalancePoll,(),{return Module.balanceStatus;});
EM_JS(void,webBalanceCancel,(),{Module.balanceRequest?.abort();});
static bool sendBalanceBatch(const std::string& payload){webBalancePost(payload.c_str());return true;}
static int pollBalancePost(){return webBalancePoll();}
static void cancelBalancePost(){webBalanceCancel();}
EM_JS(unsigned,runSeed,(),{return crypto.getRandomValues(new Uint32Array(1))[0];});
static bool webContextLost=false;
static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE webContext;
static double webWidth,webHeight;
static bool loseWebContext(int,const void*,void*){
 webContextLost=true;
 if(blackSunActive)blackSun::pointerInput(3,{});
 clearInput();pauseRun();
 return true;
}
static bool restoreWebContext(int,const void*,void*){
 if(emscripten_webgl_make_context_current(webContext)!=EMSCRIPTEN_RESULT_SUCCESS)return false;
 blackSun::passage::baked=false;
 initGame();
 webContextLost=false;
 return true;
}
EM_JS(void,webCloudAction,(int action,const char* user,const char* pin),{
 globalThis.rookCloud?.action(action,UTF8ToString(user),UTF8ToString(pin));
});
extern "C" void cloudAction(int action){webCloudAction(action,cloudFields[0].c_str(),cloudFields[1].c_str());}
EM_JS(int,webSocialAccount,(char* out,int capacity),{
 const token=globalThis.rookCloud?.roomAccount()||"";
 const name=token.split(".")[0];
 stringToUTF8(name,out,capacity);
 return name.length;
});
EM_JS(int,webSocialVisible,(),{return document.hidden?0:1;});
EM_JS(void,webSocialPost,(const char* command),{
 const parts=UTF8ToString(command).split(" ");
 const token=globalThis.rookCloud?.roomAccount()||"-";
 const body=["F",parts[0],token,...parts.slice(1)].join(" ");
 Module.socialReply=null;
 fetch(new URL("cloud-slot",document.baseURI),{method:"POST",body,credentials:"omit",
   redirect:"error",cache:"no-store",signal:AbortSignal.timeout(6000)})
 .then(async response=>{
   const text=response.ok?await response.text():"";
   Module.socialReply={status:text.length>8500?502:response.status,text:text.slice(0,8500)};
 }).catch(()=>{Module.socialReply={status:0,text:""};});
});
EM_JS(int,webSocialRead,(char* out,int capacity),{
 const reply=Module.socialReply;
 if(!reply)return -1;
 Module.socialReply=null;
 stringToUTF8(reply.text,out,capacity);
 return reply.status;
});
static std::string socialAccount(){
 char name[21]{};
 webSocialAccount(name,sizeof name);
 return name;
}
static bool socialVisible(){return webSocialVisible()!=0;}
static void sendSocial(const std::string& command){webSocialPost(command.c_str());}
static void pollSocial(){
 if(!socialBusy)return;
 char body[8501]{};
 const int status=webSocialRead(body,sizeof body);
 if(status>=0)socialResult(status,body);
}

EM_JS(void,createRoom,(int mode,int code),{globalThis.rookRooms?.host(mode,code);});
EM_JS(void,joinRoom,(int code),{globalThis.rookRooms?.join(code);});
EM_JS(void,closeRoom,(),{globalThis.rookRooms?.leave();});
EM_JS(void,sendRoomInput,(int operation,int code,int value),{globalThis.rookRooms?.input(operation,code,value);});
EM_JS(void,pumpRoom,(float dt),{globalThis.rookRooms?.pump(dt);});

EM_JS(void,webReadRoomName,(int seat,char* output),{
 const name=globalThis.rookRooms?.name?.(seat)||"";
 const count=Math.min(name.length,20);
 for(let i=0;i<count;++i)HEAPU8[output+i]=name.charCodeAt(i);
 HEAPU8[output+count]=0;
});

extern "C" {
EMSCRIPTEN_KEEPALIVE int gameChord(int key,int down,int repeat){return !webContextLost&&sandboxChordKey(char(key),down,repeat);}
EMSCRIPTEN_KEEPALIVE int gamePairedControls(){return pairedControls()&&!onlineMatch();}
EMSCRIPTEN_KEEPALIVE int gameOnline(){return onlineMatch();}
EMSCRIPTEN_KEEPALIVE void gameCloudStatus(int status,int linked,int backup){
 setCloudStatus(status,linked,backup!=0);
}
EMSCRIPTEN_KEEPALIVE int gameCloudCanApply(){return !webContextLost&&cloudCanApply()?(setupStep>=0?2:1):0;}
EMSCRIPTEN_KEEPALIVE void gameCloudApplied(){
 loadSlot();loadWebPrefs();
 selectedDifficulty=std::min(selectedDifficulty,profile.highestDifficulty);
 if(starting==SpoolSlot&&!spoolUnlocked)starting=Hammer;
 resetHit();refreshSoundtrack();renderRequested=true;
}
EMSCRIPTEN_KEEPALIVE int gameRoomDigit(int value){
 if(screen!=Screen::Rooms||!enteringCode)return false;
 invoke(10+value);
 return true;
}
EMSCRIPTEN_KEEPALIVE void gameKey(int k,int down,int repeat){if(!webContextLost)platformGameKey(k,down,repeat);}
EMSCRIPTEN_KEEPALIVE void gamePad(int slot,int mask,float x,float y){updatePad(slot,unsigned(mask),{x,y},gameKey);}
EMSCRIPTEN_KEEPALIVE void gamePointer(int event,float x,float y,int finger){if(!webContextLost)platformPointer(event,x,y,finger);}
EMSCRIPTEN_KEEPALIVE void gameResize(double width,double height){webWidth=width;webHeight=height;}
EMSCRIPTEN_KEEPALIVE void gameWake(){balance::focus(true);renderRequested=true;refreshSoundtrack();}
static bool resumeBalanceOnPageShow=false;
EMSCRIPTEN_KEEPALIVE void gameConsentChanged(int enabled){
 if(!enabled)balance::applyConsent(false); // Even a short-lived withdrawal discards the old run.
 balance::applyConsent(readBalanceConsent());renderRequested=true;
}
EMSCRIPTEN_KEEPALIVE void gamePageExit(){
 finishSliderDrag();
 resumeBalanceOnPageShow=balance::active;
 balance::close(coopActive?"leave":"suspend");balance::pump();
}
EMSCRIPTEN_KEEPALIVE void gamePageReturn(){
 balance::applyConsent(readBalanceConsent());
 const bool resumeView=screen==Screen::Play||(screen==Screen::Surf&&(surfParent==Screen::Play||surfParent==Screen::Counter))||screen==Screen::Paused||draftScreen()||
  screen==Screen::Puzzle||screen==Screen::Counter||screen==Screen::Selfie||
  screen==Screen::Loadout||screen==Screen::DungeonMap||screen==Screen::WhiteOffer||(screen==Screen::Settings&&settingsParent==Screen::Paused)||
  (screen==Screen::Index&&indexParent==Screen::Paused);
 if(resumeBalanceOnPageShow&&!balance::active&&resumeView){
  balance::startRun(true,runWon);balance::transition(screen);
 }
 resumeBalanceOnPageShow=false;
}
EMSCRIPTEN_KEEPALIVE void gameBlur(){
 balance::focus(false);
 cancelSandboxChord();
 if(onlineMatch())roomFocusLost();
 else{clearInput();pauseRun();}
 refreshSoundtrack(false);
}
EMSCRIPTEN_KEEPALIVE int gameScreen(){return int(screen);}
EMSCRIPTEN_KEEPALIVE int gameLobbyReady(){return lobbyConfirmed;}
EMSCRIPTEN_KEEPALIVE void gameLobby(int mask,int seat,int mode,int code){
 lobbyMask=mask;lobbySeat=seat;lobbyMode=mode%3;roomStateChanged(RoomLobby,code);
}
EMSCRIPTEN_KEEPALIVE void gameRoomStatus(int status,int code){roomStateChanged(status,code);}
EMSCRIPTEN_KEEPALIVE void gameRoomRetrying(int retrying){roomReconnecting=retrying!=0;renderRequested=true;}
EMSCRIPTEN_KEEPALIVE int gameRoomCapacity(){return 150-int(roomReplay.size());}
EMSCRIPTEN_KEEPALIVE void gameRoomStart(int seat,int mode,unsigned seed){startRoomGame(seat,mode,seed);}
EMSCRIPTEN_KEEPALIVE void gameRoomNamesChanged(){
 for(int seat=0;seat<2;++seat){
  char name[21]{};
  webReadRoomName(seat,name);
  roomNames[seat]=roomDisplayName(name);
 }
 renderRequested=true;
}
EMSCRIPTEN_KEEPALIVE void gameRoomAction(int seat,int operation,int code,int value){applyRoomAction(seat,operation,code,value);}
EMSCRIPTEN_KEEPALIVE void gameQueueRoomMove(int seat,int sequence,int packed){queueRoomMovement(seat,sequence,packed);}
EMSCRIPTEN_KEEPALIVE double gamePopRoomMove(int seat){return seat>=0&&seat<2?popRoomMovement(seat):0;}
EMSCRIPTEN_KEEPALIVE void gameRoomTick(){tickRoomGame();}
EMSCRIPTEN_KEEPALIVE void gameRoomBufferAction(int seat,int operation,int code,int value){
 if(roomFrameActions.size()<30)roomFrameActions.push_back({seat,operation,code,value});
}
EMSCRIPTEN_KEEPALIVE int gameRoomBufferFrame(){
 bool buffered=queueRoomFrame(std::move(roomFrameActions));roomFrameActions.clear();return buffered;
}
EMSCRIPTEN_KEEPALIVE float gameValue(int i){
 if(i==18||i==19){
  const Drop* goal=nullptr;float bestDistance=1e6f;
  for(const Drop& d:drops){
   if(d.type==Loot::Repair&&g.hp>=court.maxHP())continue;
   if(!dungeon.clear(g.x,g.z,d.x,d.z,.12f))continue;
   float score=std::hypot(d.x-g.x,d.z-g.z)-(d.type==Loot::Crown?100:d.type==Loot::Seal?20:0);
   if(score<bestDistance){goal=&d;bestDistance=score;}
  }
  return goal?(i==18?goal->x:goal->z):(i==18?g.x:g.z);
 }
 if(i>=20&&i<23)return offers[i-20];
 if(i==40)return cameraRook().x;
 if(i==41)return cameraRook().y;
 if(i==42)return float(confirmedMove[0]);
 if(i==43)return float(confirmedMove[1]);
 if(i==44)return float(onlineDrafts[0].pending)+2.f*float(onlineDrafts[1].pending);
 if(i==45)return roomSettingsOpen();
 if(i==46)return roomLoadouts;
 if(i==47)return guestRook.weapon;
 if(i==48||i==49)return int(roles[i-48]);
 if(i==50)return int(chosenRole);
 if(i>=33&&i<=39){
  switch(i){case 33:return guestRook.x;case 34:return guestRook.z;case 35:return guestRook.hp;
   case 36:return guestRook.level;case 37:return coopSkins[0];case 38:return coopSkins[1];
   case 39:return float(std::count_if(enemyDoors.begin(),enemyDoors.end(),[](const EnemyDoor& door){return door.opening>.8f;}));}
 }
 switch(i){case 0:return g.x;case 1:return g.z;case 2:return g.level;case 3:return g.swing;case 4:return g.kills;case 5:return rig.body.y;case 6:return g.serial;case 7:return g.weapon;case 8:return accent;case 9:return sound;case 10:return court.floor;case 11:return court.seals;case 12:return units[kingSlot].hp;case 13:return court.hits;case 14:return g.hp;case 15:return court.summoned;case 16:return court.defeated;case 17:return g.clock;case 23:return ditherCells[ditherIndex];case 24:return perf.enabled;case 25:return perf.count;case 26:return castleCooldown;case 27:return float(profile.awards&0xffff);case 28:return brassPartyAge;case 29:return court.bossPhase();case 30:return profile.brass;case 31:return lootGuide.age;case 32:return float(carriedRelics);default:return 0;}
}
}
EM_JS(void,bindInput,(),{
 let c=document.getElementById('canvas'),p=null;
 const touchPointers=new Set();
 function reportSize(){
  const bounds=c.getBoundingClientRect();
  _gameResize(bounds.width,bounds.height);
 }
 if(typeof ResizeObserver==='function')new ResizeObserver(reportSize).observe(c);
 else window.addEventListener('resize',reportSize);
 reportSize();
 let codes={ShiftLeft:25,KeyT:23,KeyM:24,KeyN:26,KeyA:0,ArrowLeft:0,KeyD:1,ArrowRight:1,KeyW:2,ArrowUp:2,KeyS:3,ArrowDown:3,Enter:4,Space:4,Escape:5,KeyP:5,Digit1:6,Digit2:7,Digit3:8,F3:9,KeyC:10,KeyH:11,KeyE:12};
 for(let name of ['keydown','keyup'])window.addEventListener(name,e=>{
  if(name==='keydown'&&!e.repeat){
   const digit=/^(?:Digit|Numpad)([0-9])$/.exec(e.code);
   if((digit&&_gameRoomDigit(+digit[1]))||(e.code==='Backspace'&&_gameRoomDigit(10))||
      ((e.code==='Enter'||e.code==='NumpadEnter')&&_gameRoomDigit(11))){e.preventDefault();return;}
  }
  const control={Backquote:96,Enter:13,NumpadEnter:13,Backspace:8,Escape:27,Space:32,Tab:9};
  const key=control[e.code]||(e.key==='_'?95:e.code.startsWith('Key')?e.code.charCodeAt(3)+32:
   /^(?:Digit|Numpad)[0-9]$/.test(e.code)?e.code.charCodeAt(e.code.length-1):0);
  if(_gameChord(key,name==='keydown',e.repeat)){e.preventDefault();return;}
  const paired={ArrowLeft:13,ArrowRight:14,ArrowUp:15,ArrowDown:16,ShiftRight:17,KeyQ:18,Enter:19,KeyL:20,KeyR:21,KeyO:22};
  const soloActions={KeyQ:18,KeyR:21};
  const action=e.code==='Tab'?(e.shiftKey?28:27):_gamePairedControls()&&e.code in paired?paired[e.code]:
   e.code in soloActions?soloActions[e.code]:codes[e.code];
  if(action!==undefined){e.preventDefault();_gameKey(action,name==='keydown',e.repeat);}
 });
 for(let [n,event] of ['pointerdown','pointermove','pointerup','pointercancel','lostpointercapture'].entries()){
  c.addEventListener(event,e=>{
   const isTouch=e.pointerType==='touch';
   if(isTouch&&n>=2)touchPointers.delete(e.pointerId);
   if(n===0){
    if(e.button!==0)return;
    if(isTouch){touchPointers.add(e.pointerId);c.setPointerCapture(e.pointerId);}
    if(p!==null){
     if(isTouch&&touchPointers.size>=2&&touchPointers.size<=4){
      const r=c.getBoundingClientRect();
      _gamePointer(touchPointers.size+2,(e.clientX-r.left)/r.width,(e.clientY-r.top)/r.height,1);
     }
     return;
    }
    if(isTouch&&touchPointers.size>1)return;
    p=e.pointerId;c.setPointerCapture(p);c.focus();
   }else if(p!==e.pointerId&&!(n===1&&p===null&&e.pointerType==='mouse'))return;
   const r=c.getBoundingClientRect();
   _gamePointer(n,(e.clientX-r.left)/r.width,(e.clientY-r.top)/r.height,e.pointerType!=='mouse');
   if(n>=2)p=null;
  });
 }
 c.addEventListener('pointerleave',e=>{if(p===null&&e.pointerType==='mouse')_gamePointer(1,-1,-1,0);});
 c.addEventListener('webglcontextlost',()=>{p=null;touchPointers.clear();});
 window.addEventListener('storage',e=>{
  if((e.key==='rookfall.balance.v1'||e.key===null)&&e.storageArea===localStorage)
   _gameConsentChanged(e.newValue==='1');
 });
 window.addEventListener('pagehide',()=>_gamePageExit());
 window.addEventListener('pageshow',e=>{if(e.persisted)_gamePageReturn();});
 window.addEventListener('focus',()=>_gameWake());
 window.addEventListener('blur',()=>{p=null;touchPointers.clear();_gameBlur();});document.addEventListener('visibilitychange',()=>{if(document.hidden){p=null;touchPointers.clear();_gameBlur();}else _gameWake();});
 const runtime=document.querySelector('script[src$="/rook-runtime.js"]')?.getAttribute("src");
 const releaseRuntime=path=>{
  const [folder,file,extra]=(path||"").split("/");
  return /^native-[0-9a-f]{12}$/.test(folder)&&file==="rook-runtime.js"&&extra===undefined;
 };
 if(releaseRuntime(runtime)){
  let busy=false;
  const check=async()=>{
   if(busy||document.hidden||_gameScreen()!==0)return;
   busy=true;
   try{
    const response=await fetch(location.href,{cache:"no-store"});
    if(!response.ok)return;
    const latest=new DOMParser().parseFromString(await response.text(),"text/html")
     .querySelector('script[src$="/rook-runtime.js"]')?.getAttribute("src");
    if(latest!==runtime&&releaseRuntime(latest)&&_gameScreen()===0)location.reload();
   }catch(e){}finally{busy=false;}
  };
  window.addEventListener("focus",check);
  setInterval(check,60000);
 }
});
EM_JS(void,pollBrowserPads,(),{
 const pads=Array.from(navigator.getGamepads?.()||[]).filter(gamepad=>gamepad?.mapping==='standard');
 const slots=Module.padSlots||(Module.padSlots=[null,null]);
 for(let i=0;i<2;i++)if(!pads.some(pad=>pad.index===slots[i]))slots[i]=null;
 for(const pad of pads){
  const free=slots.indexOf(null);
  if(free>=0&&!slots.includes(pad.index))slots[free]=pad.index;
 }
 for(let slot=0;slot<2;slot++){
  const pad=pads.find(pad=>pad.index===slots[slot]);
  const down=index=>Boolean(pad?.buttons[index]?.pressed);
  const x=pad?.axes[0]||0,y=pad?.axes[1]||0;
  const buttons=[down(14),down(15),down(12),down(13),
   down(0),down(1),down(2),down(3),down(9),down(8)];
  let mask=0;
  buttons.forEach((state,index)=>{if(state)mask|=1<<index;});
  _gamePad(slot,mask,x,y);
 }
});
static bool frameWeb(double now,void*){
 static double prev=now;
 if(webContextLost){prev=now;return true;}
 if(webWidth>0&&webHeight>0){float scale=emscripten_get_device_pixel_ratio();
 int newW=std::max(1,int(std::round(webWidth*scale))),newH=std::max(1,int(std::round(webHeight*scale)));
 if(newW!=fw||newH!=fh){emscripten_set_canvas_element_size("#canvas",newW,newH);resizeGame(newW,newH);}
 cloudChecking=pollWebCloud(cloudCanApply())!=0;
 pollBrowserPads();
 const float elapsed=(now-prev)*.001;
 if(onlineMatch())pumpRoom(elapsed);
 runFrame(elapsed);
 if(storyLaunch){
  if(screen==Screen::Play&&!sandboxRun)checkpoint(true);
  EM_ASM({
    const script=document.querySelector('script[src$="rook-runtime.js"]');
    const target=new URL("slipstream/index.html",script ? script.src : window.location.href);
    target.searchParams.set("story","1");
    target.searchParams.set("return",window.location.pathname);
    if($0)target.searchParams.set("black-sun","1");
    else target.searchParams.set("menu","1");
    if($1)target.searchParams.set("preview","1");
    window.location.assign(target.href);
  },int(blackSunActive),int(storyPreview));
  blackSun::reset();
  return false;
 }
 }prev=now;return true;
}
int main(){
 EmscriptenWebGLContextAttributes attrs;emscripten_webgl_init_context_attributes(&attrs);attrs.majorVersion=2;attrs.alpha=false;attrs.antialias=false;attrs.depth=true;attrs.stencil=false;
 webContext=emscripten_webgl_create_context("#canvas",&attrs);
 if(webContext<=0){EM_ASM({document.querySelector('canvas').replaceWith(document.createTextNode('Rookfall needs WebGL 2. Enable hardware acceleration or try another browser.'));});return 1;}
 emscripten_webgl_make_context_current(webContext);
 emscripten_set_webglcontextlost_callback("#canvas",nullptr,false,loseWebContext);
 emscripten_set_webglcontextrestored_callback("#canvas",nullptr,false,restoreWebContext);
 balance::excludedSession=EM_ASM_INT({return Number(globalThis.rookfallCapture===true||navigator.webdriver===true);});
 balance::consent=!balance::excludedSession&&webInitBalance()!=0;
 prepareWebBalanceOutbox();
 if(!balance::excludedSession)balance::retainBatch=[](const std::string& payload){webRetainBalance(payload.c_str());};
 if(balance::consent)restoreWebBalance();
 loadSaveProfile();loadWebPrefs();
 touch=EM_ASM_INT({return navigator.maxTouchPoints>0;});initGame();loadSlot();
 if(needsWebSetup())startSetup();
 bindInput();webLineMusic(0,lineMusicLimit);fw=0;
 emscripten_request_animation_frame_loop(frameWeb,nullptr);return 0;
}
#elif defined(__ANDROID__)
#include "android.hpp"
#else
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#ifdef _WIN32
#include <SDL2/SDL_syswm.h>
#include <commdlg.h>
#endif
#include "file_slot.hpp"
#include "photo_desktop.hpp"
#include "soundtrack_native.hpp"
#include <ctime>
#if !defined(ROOK_BENCH) || defined(ROOK_BENCH_MUSIC)
extern "C" {
extern const unsigned char rook_music_lofi[],rook_music_rush[],rook_music_breakcore[],rook_music_jazz[],rook_music_line[],rook_music_shop[],rook_music_kwietek[],rook_music_dance[];
extern const int rook_music_lofi_size,rook_music_rush_size,rook_music_breakcore_size,rook_music_jazz_size,rook_music_line_size,rook_music_shop_size,rook_music_kwietek_size,rook_music_dance_size;
}
static MusicBytes musicBytes(int track){
 if(track==brassPartyTrack)return {barkaMusic,sizeof barkaMusic};
 if(track==danceTrack)return {rook_music_dance,rook_music_dance_size};
 if(track==shopTrack)return {rook_music_shop,rook_music_shop_size};
 if(track==kwietekTrack)return {rook_music_kwietek,rook_music_kwietek_size};
 if(track==lineTrack){
  const auto imported=lineMusicBytes();
  return imported.data?imported:MusicBytes{rook_music_line,rook_music_line_size};
 }
 const MusicBytes sources[]={
  {},{rook_music_lofi,rook_music_lofi_size},{rook_music_rush,rook_music_rush_size},
  {rook_music_breakcore,rook_music_breakcore_size},{rook_music_jazz,rook_music_jazz_size},
 };
 return sources[track];
}
#else
static MusicBytes musicBytes(int){return {};}
#endif
static void requestQuit(){
 SDL_Event event{};event.type=SDL_QUIT;
 SDL_PushEvent(&event);
}
static SDL_AudioDeviceID device;
static Uint64 audioUntil=0;
static bool audioRunning=false;

static void mixAudio(void*,Uint8* bytes,int size){
 float* dst=(float*)bytes;int frames=size/(2*sizeof(float));std::fill_n(dst,2*frames,0.f);
 mixGameAudio(dst,frames,audioSampleRate);
 blackSun::mixSpeech(dst,frames,audioSampleRate);
}
static void openAudio(){
 if(device)return;
 SDL_AudioSpec want{};want.freq=audioSampleRate;want.format=AUDIO_F32SYS;want.channels=2;want.samples=512;want.callback=mixAudio;
 device=SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
}
void audioWake(){
 // Desktop does not need a browser activation gesture. Only pre-open for a
 // run so a quiet menu doesn't keep a device playing silence.
 if(sound&&screen==Screen::Play)openAudio();
}
static void wakeDevice(){
 if(device&&!audioRunning){SDL_PauseAudioDevice(device,0);audioRunning=true;}
}
static void wakeDialogue(){
 openAudio();
 audioUntil=std::max(audioUntil,SDL_GetTicks64()+800);
 wakeDevice();
}
static void setSoundtrack(int track,bool playing){
 requestMusic(track,playing);
 if(playing){openAudio();wakeDevice();}
}
static void outputClip(int id,float gain){
 openAudio();
 if(!device||!soundCues.push(id,gain))return;
 audioUntil=std::max(audioUntil,SDL_GetTicks64()+Uint64(clipMilliseconds(id))+600);
 wakeDevice();
}
static int waitForAudioTail(bool suspended=false){
 if(!device)return -1;
 if(!suspended&&sound&&(soundtrackPlaying()||screen==Screen::Play||screen==Screen::Puzzle||screen==Screen::Selfie))return -1;
 Uint64 now=SDL_GetTicks64();
 if(now<audioUntil)return int(audioUntil-now);
 SDL_CloseAudioDevice(device);
 device=0;audioRunning=false;
 soundCues.clear();
 for(auto& voice:voices)voice={};
 return -1;
}
static std::string prefs(){
 char* dir=SDL_GetPrefPath("aridlin","rookfall");if(!dir)return {};
 std::string path=std::string(dir)+"settings";SDL_free(dir);return path;
}
static std::filesystem::path slotPath(){auto f=prefs();if(f.empty())return {};return std::filesystem::u8path(f).parent_path()/saveProfileFilename("run.rf");}
static std::filesystem::path lineMusicPath(){
 auto file=slotPath();return file.empty()?file:file.parent_path()/lineMusicFile;
}
#ifdef _WIN32
static HWND desktopWindowHandle(SDL_Window* win){
 SDL_SysWMinfo info{};
 SDL_VERSION(&info.version);
 if(!win||!SDL_GetWindowWMInfo(win,&info)||info.subsystem!=SDL_SYSWM_WINDOWS)return nullptr;
 return info.info.win.window;
}
static void chooseLineMusic(){
 auto* window=SDL_GetKeyboardFocus();
 wchar_t name[32768]{};
 OPENFILENAMEW dialog{};
 dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=desktopWindowHandle(window);
 dialog.lpstrFilter=L"MP3 files\0*.mp3\0\0";
 dialog.lpstrFile=name;dialog.nMaxFile=static_cast<DWORD>(std::size(name));
 dialog.lpstrTitle=L"Import Adventure Line Music";
 dialog.Flags=OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileNameW(&dialog))return;
 auto data=readLineMusic(std::filesystem::path(name));
 if(data.empty()){
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Line music","Choose a valid MP3 under 12 MiB.",window);
  return;
 }
 auto target=lineMusicPath();
 bool saved=false;
 if(!target.empty()){
  auto temp=target;
  temp+=L".import-"+std::to_wstring(GetCurrentProcessId())+L".tmp";
  std::ofstream out(temp,std::ios::binary|std::ios::trunc);
  out.write(reinterpret_cast<const char*>(data.data()),data.size());
  out.close();
  saved=out&&MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
  if(!saved)DeleteFileW(temp.c_str());
 }
 if(!saved){
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Line music","Could not save the selected MP3.",window);
  return;
 }
 if(device)SDL_LockAudioDevice(device);
 musicStream.replaceLine();
 privateLineMusic=std::move(data);
 privateLineReady.store(true,std::memory_order_release);
 if(device)SDL_UnlockAudioDevice(device);
 renderRequested=true;
}
#else
static void chooseLineMusic(){
 auto folder=lineMusicPath().parent_path().generic_u8string();
 if(folder.empty())return;
 std::string url=folder.front()=='/'?"file://":"file:///";
 for(unsigned char c:folder){
  constexpr char hex[]="0123456789ABCDEF";
  if(std::isalnum(c)||c=='/'||c==':'||c=='-'||c=='_'||c=='.')url+=c;
  else{url+='%';url+=hex[c>>4];url+=hex[c&15];}
 }
 SDL_OpenURL(url.c_str());
}
#endif
void savePrefs(bool syncCloud){
 if(FILE* f=fopen(prefs().c_str(),"w")){
  fprintf(f,"%d %d %d %d %d %d %d %d %d %u %d %d %u %d",accent,sound,best,ditherIndex,perf.enabled,soundtrack,frameSync,borderless,accessibilityFlags(),learnedCues,darkMode,rookStyle,weaponStylesPacked,mouseLook);
  for(int channel=0;channel<VolumeCount;++channel)fprintf(f," %d",volumePercent(channel));
  fprintf(f," %d %d %d %d %d\n",selectedTheme,language,cameraFov.offset,lightingFlags,int(barePiecesMode));fclose(f);if(syncCloud)nativeCloudChanged();
 }
}
unsigned runSeed(){return unsigned(std::time(nullptr))^unsigned(SDL_GetPerformanceCounter());}
#include "cloud_native.hpp"
#ifndef ROOK_BENCH
#include "icon.hpp"
#ifdef ROOK_EMBED_NOTICES
#include "third_party_notices.hpp"
#include "update.hpp"
#endif
static void printLaunchInfo(const char* body){
#ifdef _WIN32
 auto output=GetStdHandle(STD_OUTPUT_HANDLE);
 if(!output||output==INVALID_HANDLE_VALUE){
  AttachConsole(ATTACH_PARENT_PROCESS);
  output=GetStdHandle(STD_OUTPUT_HANDLE);
 }
 DWORD written=0;
 if(!output||output==INVALID_HANDLE_VALUE||
    !WriteFile(output,body,DWORD(std::strlen(body)),&written,nullptr))
  MessageBoxA(nullptr,body,"Rookfall",MB_OK);
#else
 fputs(body,stdout);
#endif
}
static void loadDesktopPrefs(){
 if(FILE* f=fopen(prefs().c_str(),"r")){
  int a,s,b,d=1,graph=0,m=defaultSoundtrack,sync=1,full=1,access=0;
  unsigned lessons=0,weaponLook=0;
  int dark=0,rook=0,mouse=0;
  if(fscanf(f,"%d%d%d%d%d%d%d%d%d%u%d%d%u%d",&a,&s,&b,&d,&graph,&m,&sync,&full,&access,&lessons,&dark,&rook,&weaponLook,&mouse)>=3){
   accent=std::clamp(a,0,accentCount-1);sound=s!=0;best=b;ditherIndex=std::clamp(d,0,5);
   perf.enabled=graph!=0;soundtrack=loadSoundtrack(m);frameSync=sync!=0;borderless=full!=0;loadAccessibilityFlags(access);learnedCues=lessons&lessonMask;
   darkMode=dark!=0;loadCosmetics(rook,weaponLook);mouseLook=mouse!=0;
   for(int channel=0,level=0;channel<VolumeCount&&fscanf(f,"%d",&level)==1;++channel)loadVolume(channel,level);
   int theme=ClassicTheme;
   if(fscanf(f,"%d",&theme)==1)loadTheme(theme);
   int lang=0;if(fscanf(f,"%d",&lang)==1)language=std::clamp(lang,0,3);
   int fov=0;if(fscanf(f,"%d",&fov)==1)cameraFov.set(fov);
   int lights;if(fscanf(f,"%d",&lights)==1)loadLighting(lights);
   int bare;barePiecesMode=fscanf(f,"%d",&bare)==1&&bare==1;
  }
  fclose(f);
 }
}
static void setDesktopMode(SDL_Window* win,bool borderlessMode,const SDL_Rect& windowed){
 const char* driver=SDL_GetCurrentVideoDriver();
#ifdef __linux__
 // The window manager reserves space for panels when maximizing. Desktop
 // fullscreen asks it to cover the output at the current display mode.
 if(borderlessMode){
  if(SDL_SetWindowFullscreen(win,SDL_WINDOW_FULLSCREEN_DESKTOP)==0)return;
  SDL_Log("Could not enter borderless fullscreen: %s",SDL_GetError());
 }else if(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN){
  if(SDL_SetWindowFullscreen(win,0)==0){
   // X11 may restore the old client origin as the decorated frame origin.
   if(driver&&std::strcmp(driver,"x11")==0){
    SDL_PumpEvents();
    SDL_SetWindowPosition(win,windowed.x,windowed.y);
   }
   return;
  }
 }
#endif
 const char* session=SDL_getenv("XDG_SESSION_TYPE");
 const bool compositorPlacement=driver&&(std::strcmp(driver,"wayland")==0||
  (std::strcmp(driver,"x11")==0&&session&&std::strcmp(session,"wayland")==0));
 SDL_SetWindowResizable(win,SDL_TRUE);
 if(compositorPlacement){
  // XWayland's work area is in X11 coordinates and can differ from the
  // compositor's per-output work area when the outputs use different scales.
  if(borderlessMode){
   SDL_SetWindowBordered(win,SDL_FALSE);
   SDL_MaximizeWindow(win);
  }else{
   SDL_RestoreWindow(win);
   SDL_SetWindowBordered(win,SDL_TRUE);
   SDL_SetWindowSize(win,windowed.w,windowed.h);
  }
  return;
 }
 SDL_SetWindowBordered(win,borderlessMode?SDL_FALSE:SDL_TRUE);
 int display=std::max(0,SDL_GetWindowDisplayIndex(win));
 if(borderlessMode){
  SDL_Rect bounds{};
  if(SDL_GetDisplayUsableBounds(display,&bounds)!=0){
   SDL_MaximizeWindow(win);
   return;
  }
  if(SDL_GetWindowFlags(win)&SDL_WINDOW_MAXIMIZED)SDL_RestoreWindow(win);
  // Keep panels clear, and avoid a monitor-sized client when panels auto-hide.
  constexpr int inset=1;
  SDL_SetWindowSize(win,std::max(1,bounds.w-2*inset),std::max(1,bounds.h-2*inset));
  SDL_SetWindowPosition(win,bounds.x+inset,bounds.y+inset);
  SDL_SetWindowResizable(win,SDL_FALSE);
 }else{
  if(SDL_GetWindowFlags(win)&SDL_WINDOW_MAXIMIZED)SDL_RestoreWindow(win);
  SDL_Rect usable{};
  int width=windowed.w,height=windowed.h;
  if(SDL_GetDisplayUsableBounds(display,&usable)==0){
   width=std::min(width,std::max(320,usable.w-24));
   height=std::min(height,std::max(240,usable.h-56));
  }
  SDL_SetWindowSize(win,width,height);
  SDL_SetWindowPosition(win,windowed.x,windowed.y);
 }
}

#include "story_launch.hpp"
int main(int argc,char** argv){
 const bool directPreview=argc==2 && !strcmp(argv[1],"--preview-ending");
 const bool verifyMenu=argc==2 && !strcmp(argv[1],"--verify-menu");
 const bool verifyEnding=argc==2 && !strcmp(argv[1],"--verify-handoff");
 const bool verifyArt=argc==2 && !strcmp(argv[1],"--verify-aurelia");
 const bool verifyStory=verifyMenu||verifyEnding||verifyArt;
 if(verifyStory){
#ifndef _WIN32
    SDL_setenv("SDL_VIDEODRIVER","offscreen",1);
    SDL_setenv("SDL_VIDEO_DRIVER","offscreen",1);
#endif
    SDL_setenv("SDL_AUDIODRIVER","dummy",1);
    SDL_setenv("SDL_AUDIO_DRIVER","dummy",1);
 }

 if(argc==2&&std::strcmp(argv[1],"--version")==0){printLaunchInfo("Rookfall " ROOKFALL_VERSION "\n");return 0;}
#ifdef ROOK_EMBED_NOTICES
 if(argc==2&&std::strcmp(argv[1],"--licenses")==0){printLaunchInfo(thirdPartyNotices);return 0;}
 if(int update=buildUpdate::handle(argc,argv);update>=0)return update;
#endif
 const bool frameTrace=argc==3&&std::strcmp(argv[1],"--frame-trace")==0;
 if(frameTrace||(argc==3&&std::strcmp(argv[1],"--frame-log")==0)){
  frameLog=fopen(argv[2],"w");
  if(!frameLog){fprintf(stderr,"Could not open frame log: %s\n",argv[2]);return 1;}
  fputs("version,gap_ms,input_ms,sim_ms,draw_ms,present_ms,save_ms,draws,triangles",frameLog);
  if(frameTrace)fputs(",limiter_ms,width,height,refresh_hz,sync,swap_interval",frameLog);
  fputc('\n',frameLog);
 }
 SDL_SetMainReady();
 SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR,"0");
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
 const bool controllerAvailable=SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)==0;
 if(!verifyStory)loadDesktopPrefs();
#ifdef _WIN32
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
#else
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
#endif
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,
#ifdef _WIN32
 3
#else
 0
#endif
 );SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
 SDL_Rect windowed{SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,540};

 if(verifyStory){windowed.w=1440;windowed.h=810;}
 Uint32 flags=SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI;
 if(verifyStory)flags|=SDL_WINDOW_HIDDEN;
#ifndef __linux__
 if(borderless)flags|=SDL_WINDOW_BORDERLESS;
#endif
 auto win=SDL_CreateWindow("Rookfall",windowed.x,windowed.y,windowed.w,windowed.h,flags);
 if(!win){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
 if(!verifyStory)setDesktopMode(win,borderless,windowed);
 if(!SDL_GL_CreateContext(win)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
#ifdef _WIN32
 if(!loadGL()){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Rookfall","OpenGL 3.3 is required.",win);return 1;}
#endif
 if(frameTrace){
  fprintf(stderr,"Rookfall %s | SDL %s | GL vendor: %s | renderer: %s | version: %s\n",
   ROOKFALL_VERSION,SDL_GetCurrentVideoDriver(),
   reinterpret_cast<const char*>(glGetString(GL_VENDOR)),
   reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
   reinterpret_cast<const char*>(glGetString(GL_VERSION)));
 }

 setWindowIcon(win);
 if(directPreview){
    int status=previewBlackSun(win);
    if(status!=rookfallMenu){SDL_Quit();return status;}
    returnFromFlight();
 }
 if(verifyMenu){
    // Exercise the real render list and both activation paths, without
    // opening the user's save, creating an account or starting Slipstream.
    balance::excludedSession=true;
    initGame();
    resizeGame(960,540);
    show(Screen::Title,1);
    auto key=[](){for(auto b:buttons)if(b.id==titleSlipstream)return b;return Button{0,0,0,0,-1};};
    render();
    if(key().id>=0 || flightUnlocked())return 10;
    recordRunResult(RunResult::Defeat);
    render();
    invoke(titleSlipstream);
    if(key().id>=0 || storyLaunch)return 11;
    recordRunResult(RunResult::Victory);
    if(storyLaunch || blackSunActive)return 12;
    const auto saved=encodeProfile(profile,{});
    profile={};
    decodeProfile(saved,profile,savedRun);
    if(!flightUnlocked())return 13;
    for(int width:{960,540,300}){
        resizeGame(width,540);
        show(Screen::Title,1);
        render();
        auto b=key();
        if(b.id<0 || b.x<0 || b.y<0 || b.x+b.w>uw || b.y+b.h>uh)return 14;
        for(auto other:buttons){
            if(other.id==b.id)continue;
            if(other.x<b.x+b.w && b.x<other.x+other.w &&
               other.y<b.y+b.h && b.y<other.y+other.h)return 15;
        }
        inputKey(3,true,false);
        if(focused!=b.id)return 16;
        inputKey(4,true,false);
        if(storyLaunch)return 17;
        inputKey(4,false,false);
        if(!storyLaunch)return 18;
        storyLaunch=false;
        float px=(b.x+.5f*b.w)/uw,py=(b.y+.5f*b.h)/uh;
        pointer(0,px,py,false);pointer(2,0,0,false);
        if(storyLaunch)return 19;
        pointer(0,px,py,false);pointer(2,px,py,false);
        if(!storyLaunch || glGetError()!=GL_NO_ERROR)return 20;
        storyLaunch=false;
    }
    profile={};
    render();
    if(key().id>=0)return 21;
    puts("Rookfall story menu passed: locked, victory, profile reload, keyboard and mouse at three aspect ratios");
    SDL_Quit();return 0;
 }

 if(verifyArt||verifyEnding){
    balance::excludedSession=true;
    int w,h;SDL_GL_GetDrawableSize(win,&w,&h);
    initGame();
    resizeGame(w,h);
    show(Screen::Title,1);
    const int status=verifyBlackSun(verifyArt,w,h);
    if(status||verifyArt){SDL_Quit();return status;}
    int result=verifyFlightReturn(win);
    SDL_Quit();return result;
 }

 loadSaveProfile();if(!directPreview)initGame();loadSlot();balance::excludedSession=frameLog!=nullptr;balance::consent=readBalanceConsent();restoreNativeBalance();loadCloudLink();loadLineMusic(lineMusicPath());touch=SDL_GetNumTouchDevices()>0;
 if(needsNativeSetup(std::filesystem::u8path(prefs())))startSetup();
 const double frequency=SDL_GetPerformanceFrequency();
 auto presentInterval=[&]{
  SDL_DisplayMode mode{};
  SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win),&mode);
  return frequency/(mode.refresh_rate>0?mode.refresh_rate:60);
 };
 bool appliedSync=frameSync,appliedBorderless=borderless;
 SDL_GL_SetSwapInterval(frameSync?1:0);
 double interval=presentInterval();
 double last=SDL_GetPerformanceCounter(),nextPresent=last;
 int result=0;
 bool running=true,suspended=false;
 std::vector<SDL_FingerID> fingers;
 SDL_FingerID primaryFinger=0;bool hasPrimaryFinger=false;
 int wait=0;
 SDL_GameController* gamepads[2]{};
 auto connectPad=[&](int device){
  if(!SDL_IsGameController(device))return;
  SDL_JoystickID id=SDL_JoystickGetDeviceInstanceID(device);
  for(auto* gamepad:gamepads)
   if(gamepad&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gamepad))==id)return;
  for(auto& gamepad:gamepads)if(!gamepad){gamepad=SDL_GameControllerOpen(device);return;}
 };
 if(controllerAvailable)for(int device=0;device<SDL_NumJoysticks();++device)connectPad(device);
#ifdef ROOK_EMBED_NOTICES
 const auto updateDirectory=buildUpdate::directory(buildUpdate::executable());
 auto nextUpdateNotice=std::chrono::steady_clock::time_point{};
#endif
 while(running){
  if(wait<0)SDL_WaitEvent(nullptr);
  else if(wait>0)SDL_WaitEventTimeout(nullptr,wait);
  double inputStart=frameLog?SDL_GetPerformanceCounter():0;
  saveDelay=0;
#ifdef _WIN32
  pollSaveResult();
#endif
  auto preceding=screen;
  int w,h,lw,lh;SDL_GL_GetDrawableSize(win,&w,&h);SDL_GetWindowSize(win,&lw,&lh);resizeGame(w,h);
  SDL_Event e;while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT)running=false;
   if(e.type==SDL_CONTROLLERDEVICEADDED)connectPad(e.cdevice.which);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED)for(auto& gamepad:gamepads){
    if(gamepad&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gamepad))==e.cdevice.which){
     SDL_GameControllerClose(gamepad);gamepad=nullptr;
    }
   }
   if(e.type==SDL_WINDOWEVENT){
    renderRequested=true;
    if(e.window.event==SDL_WINDOWEVENT_DISPLAY_CHANGED)interval=presentInterval();
    if(e.window.event==SDL_WINDOWEVENT_LEAVE)mouseAim={};
    if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){socialForeground=false;balance::focus(false);fingers.clear();hasPrimaryFinger=false;cancelSandboxChord();if(onlineMatch())roomFocusLost();else{clearInput();pauseRun();}refreshSoundtrack(false);}
    if(e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED){socialForeground=true;socialNextBeat={};balance::focus(true);loadLineMusic(lineMusicPath());refreshSoundtrack();}
   }
   if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
    int sym=e.key.keysym.sym,k=-1;
    if(screen==Screen::Rooms&&enteringCode&&e.type==SDL_KEYDOWN&&!e.key.repeat){
     if(sym>=SDLK_0&&sym<=SDLK_9){invoke(10+sym-SDLK_0);continue;}
     if(sym==SDLK_KP_0){invoke(10);continue;}
     if(sym>=SDLK_KP_1&&sym<=SDLK_KP_9){invoke(11+sym-SDLK_KP_1);continue;}
     if(sym==SDLK_BACKSPACE){invoke(20);continue;}
     if(sym==SDLK_RETURN||sym==SDLK_KP_ENTER){invoke(21);continue;}
    }
    auto scan=e.key.keysym.scancode;
    char chord=scan==SDL_SCANCODE_GRAVE?'`':scan>=SDL_SCANCODE_A&&scan<=SDL_SCANCODE_Z?char('a'+scan-SDL_SCANCODE_A):
     sym==SDLK_RETURN||sym==SDLK_KP_ENTER?'\r':sym==SDLK_BACKSPACE?'\b':sym==SDLK_ESCAPE?27:
     sym==SDLK_TAB?'\t':sym==SDLK_SPACE?' ':sym==SDLK_MINUS&&(e.key.keysym.mod&KMOD_SHIFT)?'_':
     sym>=SDLK_0&&sym<=SDLK_9?char(sym):sym==SDLK_KP_0?'0':sym>=SDLK_KP_1&&sym<=SDLK_KP_9?char('1'+sym-SDLK_KP_1):0;
    if(sandboxChordKey(chord,e.type==SDL_KEYDOWN,e.key.repeat))continue;
    if(sym==SDLK_F11&&e.type==SDL_KEYDOWN&&!e.key.repeat){borderless=!borderless;renderRequested=true;}
    switch(sym){case SDLK_TAB:k=e.key.keysym.mod&KMOD_SHIFT?tabReverse:tabForward;break;case SDLK_LSHIFT:k=25;break;case SDLK_t:k=tauntKey;break;case SDLK_m:k=mapKey;break;case SDLK_e:k=12;break;case SDLK_q:k=18;break;case SDLK_h:k=11;break;case SDLK_c:k=10;break;case SDLK_F3:k=9;break;case SDLK_a:case SDLK_LEFT:k=0;break;case SDLK_d:case SDLK_RIGHT:k=1;break;
    case SDLK_w:case SDLK_UP:k=2;break;case SDLK_s:case SDLK_DOWN:k=3;break;case SDLK_SPACE:case SDLK_RETURN:k=4;break;
    case SDLK_ESCAPE:case SDLK_p:k=5;break;case SDLK_1:case SDLK_2:case SDLK_3:k=6+sym-SDLK_1;break;}
    if(sym==SDLK_n&&screen==Screen::Counter)k=counterNextFloorKey;
    if(pairedControls()&&!onlineMatch()){
     switch(sym){
     case SDLK_LEFT:k=13;break;case SDLK_RIGHT:k=14;break;
     case SDLK_UP:k=15;break;case SDLK_DOWN:k=16;break;case SDLK_RSHIFT:k=17;break;case SDLK_q:k=18;break;case SDLK_RETURN:k=19;break;
     case SDLK_l:k=20;break;case SDLK_r:k=21;break;case SDLK_o:k=22;break;
     }
    }
    if(onlineMatch()){if(sym==SDLK_q)k=18;if(sym==SDLK_r)k=21;}
    if(k>=0)platformGameKey(k,e.type==SDL_KEYDOWN,e.key.repeat);
   }
   if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){if(e.button.which!=SDL_TOUCH_MOUSEID&&e.button.button==SDL_BUTTON_LEFT)platformPointer(e.type==SDL_MOUSEBUTTONDOWN?0:2,float(e.button.x)/lw,float(e.button.y)/lh,false);}
   if(e.type==SDL_MOUSEMOTION&&e.motion.which!=SDL_TOUCH_MOUSEID)platformPointer(1,float(e.motion.x)/lw,float(e.motion.y)/lh,false);
   if(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP){
    auto id=e.tfinger.fingerId;
    if(e.type==SDL_FINGERDOWN){
     fingers.push_back(id);
     if(fingers.size()==1){primaryFinger=id;hasPrimaryFinger=true;}
     else if(fingers.size()<=4&&hasPrimaryFinger)platformPointer(int(fingers.size())+2,e.tfinger.x,e.tfinger.y,true);
    }
    if(hasPrimaryFinger&&id==primaryFinger){
     platformPointer(e.type==SDL_FINGERDOWN?0:e.type==SDL_FINGERMOTION?1:2,e.tfinger.x,e.tfinger.y,true);
     if(e.type==SDL_FINGERUP)hasPrimaryFinger=false;
    }
    if(e.type==SDL_FINGERUP)fingers.erase(std::remove(fingers.begin(),fingers.end(),id),fingers.end());
   }
  }
  if(!running)break;
  double now=SDL_GetPerformanceCounter();
  if(appliedBorderless!=borderless){
   if(!appliedBorderless){
    SDL_GetWindowSize(win,&windowed.w,&windowed.h);
    SDL_GetWindowPosition(win,&windowed.x,&windowed.y);
   }
   setDesktopMode(win,borderless,windowed);
   appliedBorderless=borderless;
   SDL_GL_GetDrawableSize(win,&w,&h);resizeGame(w,h);
   interval=presentInterval();
   savePrefs();renderRequested=true;
  }
  if(appliedSync!=frameSync){
   appliedSync=frameSync;SDL_GL_SetSwapInterval(frameSync?1:0);nextPresent=now;
  }
  if(SDL_GetWindowFlags(win)&(SDL_WINDOW_MINIMIZED|SDL_WINDOW_HIDDEN)){
   last=nextPresent=now;
   wait=waitForAudioTail(true);
   suspended=true;
   continue;
  }
  double elapsed=suspended||(wait!=0&&preceding!=screen)?0:(now-last)/frequency;
  if(suspended){suspended=false;renderRequested=true;nextPresent=now;}
  for(int slot=0;slot<2;++slot){
   auto* pad=gamepads[slot];
   auto held=[&](SDL_GameControllerButton button){return pad&&SDL_GameControllerGetButton(pad,button);};
   int dx=pad?SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX):0;
   int dy=pad?SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY):0;
   bool buttons[]={held(SDL_CONTROLLER_BUTTON_DPAD_LEFT),held(SDL_CONTROLLER_BUTTON_DPAD_RIGHT),
    held(SDL_CONTROLLER_BUTTON_DPAD_UP),held(SDL_CONTROLLER_BUTTON_DPAD_DOWN),
    held(SDL_CONTROLLER_BUTTON_A),held(SDL_CONTROLLER_BUTTON_B),held(SDL_CONTROLLER_BUTTON_X),
    held(SDL_CONTROLLER_BUTTON_Y),held(SDL_CONTROLLER_BUTTON_START),held(SDL_CONTROLLER_BUTTON_BACK)};
   unsigned mask=0;
   for(int bit=0;bit<padButtons;++bit)if(buttons[bit])mask|=1u<<bit;
   updatePad(slot,mask,vec2(dx,dy)/32768.f,localPadInput);
  }
  pumpNativeServices(elapsed);
#ifdef ROOK_EMBED_NOTICES
  if(screen==Screen::Title&&std::chrono::steady_clock::now()>=nextUpdateNotice){
   nextUpdateNotice=std::chrono::steady_clock::now()+std::chrono::seconds(1);
   try {
    auto updated=buildUpdate::statusNotice(updateDirectory);
    if((!updated.empty()||desktopUpdateNotice.rfind("UPDATE ",0)==0)&&desktopUpdateNotice!=updated){
     desktopUpdateNotice=std::move(updated);renderRequested=true;
    }
   }catch(...){}
  }
#endif
  bool presented=runFrame(elapsed);last=now;
  double limiterMs=0;
  if(presented){
   bool measurePresent=frameLog||(perf.enabled&&screen==Screen::Play&&frameCost.interval>0);
   double beforeSwap=measurePresent?SDL_GetPerformanceCounter():0;
   SDL_GL_SwapWindow(win);
   if(measurePresent){
    frameCost.present=1000.f*(SDL_GetPerformanceCounter()-beforeSwap)/frequency;
    if(perf.enabled&&screen==Screen::Play&&perf.count&&frameCost.interval>0)
     perf.data[(perf.next+Performance::capacity-1)%Performance::capacity].present=frameCost.present;
   }
   if(frameSync){
    // Some compositors accept a swap interval while presenting immediately.
    double done=SDL_GetPerformanceCounter();
    nextPresent=std::max(done,nextPresent+interval);
    if(nextPresent>done){
     SDL_Delay(Uint32(std::ceil((nextPresent-done)*1000/frequency)));
     if(frameTrace)limiterMs=1000*(SDL_GetPerformanceCounter()-done)/frequency;
    }
   }
  }else nextPresent=now;
  if(frameLog){
   double gap=preceding==Screen::Play&&screen==Screen::Play?1000*elapsed:0;
   double input=1000*(now-inputStart)/frequency;
   if(frameTrace?(presented&&gap>0):
      std::max({gap,input,double(frameCost.update),double(frameCost.submit),double(frameCost.present),double(saveDelay)})>=50){
    fprintf(frameLog,"%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d",ROOKFALL_VERSION,gap,input,frameCost.update,
     frameCost.submit,frameCost.present,saveDelay,frameCost.calls,frameCost.triangles);
    if(frameTrace)fprintf(frameLog,",%.2f,%d,%d,%.0f,%d,%d",limiterMs,w,h,frequency/interval,frameSync,SDL_GL_GetSwapInterval());
    fputc('\n',frameLog);
    if(!frameTrace)fflush(frameLog);
   }
  }
  if(storyLaunch){
   balance::close("suspend");balance::pump();
   checkpoint(true);
   int status=enterFlight(false);
   if(status!=rookfallMenu){result=status;break;}
   returnFromFlight();
   fingers.clear();hasPrimaryFinger=false;cancelSandboxChord();
   for(auto& pad:gamepads)if(pad){SDL_GameControllerClose(pad);pad=nullptr;}
   if(controllerAvailable)for(int device=0;device<SDL_NumJoysticks();++device)connectPad(device);
   wait=0;interval=presentInterval();
   last=nextPresent=SDL_GetPerformanceCounter();
   continue;
  }
  wait=eventWait(presented);
  if((nativeCloudPolling()||socialNativeIdlePoll())&&(wait<0||wait>1000))wait=1000;
#ifdef ROOK_EMBED_NOTICES
  if(screen==Screen::Title&&wait<0)wait=1000;
#endif
  if(nativeServicesActive()&&(wait<0||wait>35))wait=35;
  int audioWait=waitForAudioTail();
  if(audioWait>=0&&(wait<0||audioWait<wait))wait=audioWait;
 }
 balance::close(coopActive?"leave":"suspend");balance::pump();
 checkpoint(true);
#ifdef _WIN32
 saveQueue.reset();
#endif
 if(frameLog)fclose(frameLog);
 for(auto* pad:gamepads)if(pad)SDL_GameControllerClose(pad);
 nativeServicesShutdown();SDL_Quit();return result;
}
#endif
#endif
