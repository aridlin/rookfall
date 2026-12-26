#pragma once

#include "cloud_http.hpp"
#include "balance_native.hpp"
#include <deque>

// One in-flight batch per channel. Retries reuse the exact same serial,
// frames and inputs, leaving newer actions in the outgoing queue.
struct RoomTransmission {
 using Clock=std::chrono::steady_clock;
 std::string body;
 Clock::time_point deadline{},next{};
 int retries=0;
 void begin(std::string message){
  body=std::move(message);retries=0;next={};deadline=Clock::now()+std::chrono::seconds(12);
 }
 bool retry(int status,Clock::time_point now){
  if(body.empty()||(status!=0&&status!=408&&status!=429&&status<500))return false;
  next=now+std::chrono::milliseconds(100<<std::min(retries,3));
  ++retries;
  return next<deadline;
 }
 bool timedOut()const{return retries>0&&next>=deadline;}
};
struct NativeRoom {
 int seat=-1,code=0,sequence=0;
 std::string token,legacyOpen;
 std::vector<RoomAction> events;
 std::vector<std::array<int,3>> inputBuffer;
 int inputSequence=0,pollId=0;
 RoomTransmission pollBatch,inputBatch;
 std::future<ServiceReply> inputRequest;
 std::deque<std::string> outgoing;
 std::future<ServiceReply> request;
 float carried=0;
 std::chrono::steady_clock::time_point poll{};
 bool started=false,closing=false;
};
static NativeRoom nativeRoom;
static constexpr char roomProtocol[]="28 ";
static std::string cloudKey,cloudOrigin=rookfallServiceRoot;
static bool validCloudSession(const std::string& key);
static std::chrono::steady_clock::time_point serviceTime(){return std::chrono::steady_clock::now();}

static void flushGuestInput(){
 auto& room=nativeRoom;
 if(room.seat!=1||room.inputRequest.valid()||room.closing||room.token.empty())return;
 if(!room.inputBatch.body.empty()){
  if(serviceTime()>=room.inputBatch.next)room.inputRequest=sendService("room-input",room.inputBatch.body);
  return;
 }
 if(room.inputBuffer.empty())return;
 size_t count=std::min<size_t>(32,room.inputBuffer.size());
 std::string body=std::string(roomProtocol)+"I "+std::to_string(room.code)+" "+room.token+" "+std::to_string(++room.inputSequence);
 for(size_t i=0;i<count;++i){
  auto& value=room.inputBuffer[i];
  body+="\n"+std::to_string(value[0])+" "+std::to_string(value[1])+" "+std::to_string(value[2]);
 }
 room.inputBuffer.erase(room.inputBuffer.begin(),room.inputBuffer.begin()+count);
 room.inputBatch.begin(std::move(body));
 room.inputRequest=sendService("room-input",room.inputBatch.body);
}
static void openNativeRoom(int seat,int number,int code=-1){
 auto& room=nativeRoom;
 if(room.request.valid()||room.inputRequest.valid()){roomStateChanged(RoomFailed,0);return;}
 room={};room.seat=seat;roomNames={};
 roomStateChanged(seat?RoomConnecting:RoomOpening,seat?number:0);
 std::string command=roomProtocol;
 if(seat)command+="J "+roomDigits(number);
 else if(code<0)command+="H "+std::to_string(number);
 else command+="C "+std::to_string(number)+" "+roomDigits(code);
 const bool signedIn=cloudEndpoint()==cloudOrigin&&cloudKey.find('.')!=std::string::npos&&validCloudSession(cloudKey);
 if(signedIn)room.legacyOpen=command;
 room.request=sendService("room-relay",signedIn?command+" "+cloudKey:command);
}
extern "C" void createRoom(int mode,int code){openNativeRoom(0,mode,code);}
extern "C" void joinRoom(int code){openNativeRoom(1,code);}
extern "C" void closeRoom(){
 nativeRoom.closing=true;
 roomStateChanged(RoomEnded,0);
}
extern "C" void sendRoomInput(int operation,int code,int value){
 auto& room=nativeRoom;
 if(!room.started||room.closing)return;
 if(room.seat==1){
  if(operation==5||operation==6||operation==4)room.inputBuffer.erase(std::remove_if(room.inputBuffer.begin(),room.inputBuffer.end(),
    [operation](const auto& event){return event[0]==(operation==4?8:operation);}),room.inputBuffer.end());
  if(room.inputBuffer.size()<110)room.inputBuffer.push_back({operation,code,value});
  flushGuestInput();
 }else if(operation==8){
  queueRoomMovement(0,code,value);
 }else{
  if(operation==3||operation==6)room.events.erase(std::remove_if(room.events.begin(),room.events.end(),
    [operation](const auto& event){return event[0]==0&&event[1]==operation;}),room.events.end());
  if(room.events.size()<100)room.events.push_back({0,operation,code,value});
 }
}
static bool nativeRoomReply(const ServiceReply& reply){
 if(reply.status!=200)return false;
 auto& room=nativeRoom;
 std::istringstream packet(reply.body);
 char state=0;int mode=0;unsigned seed=0;
 if(!(packet>>state>>room.code>>room.token>>mode>>seed)||(state!='P'&&state!='W'&&(state<'A'||state>'C'))||
    room.token.size()!=32||room.code<0||room.code>999999||mode<0||mode>5)return false;
 if(room.closing)return true;
 std::string line;
 std::getline(packet,line);
 std::istringstream labels(line);
 std::string hostName,guestName;
 labels>>hostName>>guestName;
 std::array<std::string,2> names={roomDisplayName(hostName),roomDisplayName(guestName)};
 if(roomNames!=names){roomNames=std::move(names);renderRequested=true;}
 if(state>='A'&&state<='C'){
  lobbyMask=state-'A';lobbySeat=room.seat;lobbyMode=mode%3;
  roomStateChanged(RoomLobby,room.code);return true;
 }
 if(state=='W'){roomStateChanged(RoomWaiting,room.code);return true;}
 if(!room.started){room.started=true;startRoomGame(room.seat,mode,seed);}
 while(std::getline(packet,line)){
  std::istringstream data(line);
  char tag=0;int a=0,b=0,c=0,d=0;
  if(!(data>>tag>>a))return false;
  if(tag=='A'&&room.seat==0){
   if(!(data>>b>>c))return false;
   if(a==8)queueRoomMovement(1,b,c);
   else if(room.events.size()<110)room.events.push_back({1,a,b,c});
  }else if(tag=='F'&&room.seat==1){
   if(a!=++room.sequence)return false;
   std::vector<RoomAction> inputs;
   while(data>>a){
    if(!(data>>b>>c>>d)||inputs.size()>=30)return false;
    inputs.push_back({a,b,c,d});
   }
   if(!queueRoomFrame(std::move(inputs)))return false;
  }else return false;
 }
 return true;
}
static void pumpNativeRoom(float elapsed){
 auto& room=nativeRoom;
 if(room.seat<0)return;
 auto now=serviceTime();
 if(serviceReady(room.inputRequest)){
  auto reply=room.inputRequest.get();
  if(reply.status==200&&reply.body=="OK")room.inputBatch={};
  else if(!room.closing&&!room.inputBatch.retry(reply.status,now)){
   roomStateChanged(reply.status==404?RoomClosed:room.inputBatch.timedOut()?RoomTimeout:RoomEnded,0);
   room.closing=true;
  }
 }
 flushGuestInput();
 if(serviceReady(room.request)){
  auto reply=room.request.get();
  if(reply.status==400&&!room.legacyOpen.empty()&&!room.closing){
   room.request=sendService("room-relay",std::move(room.legacyOpen));
   room.legacyOpen.clear();return;
  }
  room.legacyOpen.clear();
  if(nativeRoomReply(reply))room.pollBatch={};
  else if(!room.closing&&!room.pollBatch.retry(reply.status,now)){
   roomStateChanged(reply.status==412?RoomVersion:room.pollBatch.timedOut()?RoomTimeout:
                    !room.token.empty()&&reply.status==404?RoomClosed:room.started?RoomEnded:
                    reply.status==409&&!room.seat?RoomTaken:reply.status==404||reply.status==409?RoomMissing:RoomFailed,0);
   room.closing=true;
  }
 }
 if(room.closing){
  if(room.request.valid()||room.inputRequest.valid())return;
  if(!room.token.empty()){
   room.request=sendService("room-relay",std::string(roomProtocol)+"L "+std::to_string(room.code)+" "+room.token);
   room.token.clear();room.seat=-1;
  }else room={};
  return;
 }
 roomReconnecting=room.pollBatch.retries>=3||room.inputBatch.retries>=3;
 if(room.started&&room.seat==0){
  constexpr float interval=1.f/30;
  room.carried=std::min(room.carried+std::clamp(elapsed,0.f,.10f),.30f);
  while(room.carried>=interval&&room.outgoing.size()<85){
   room.carried-=interval;
   auto count=std::min<size_t>(room.events.size(),28);
   std::string frame=std::to_string(++room.sequence);
   for(size_t i=0;i<count;++i){
    for(int value:room.events[i])frame+=' '+std::to_string(value);
    const auto& event=room.events[i];
    applyRoomAction(event[0],event[1],event[2],event[3]);
   }
   room.events.erase(room.events.begin(),room.events.begin()+count);
   for(int seat=0;seat<2;++seat){
    const auto sample=static_cast<int64_t>(popRoomMovement(seat));
    if(!sample)continue;
    int sequence=int(sample/moveRadix),packed=int(sample%moveRadix);
    frame+=' '+std::to_string(seat)+" 8 "+std::to_string(sequence)+' '+std::to_string(packed);
    applyRoomAction(seat,8,sequence,packed);
   }
   if(room.closing)return;
   room.outgoing.push_back(std::move(frame));
   tickRoomGame();tickRoomGame();
  }
 }
 if(!room.request.valid()&&!room.token.empty()&&now>=room.poll){
  if(now<room.pollBatch.next)return;
  if(room.pollBatch.body.empty()){
   int cursor=room.seat==0?++room.pollId:room.sequence;
   std::string body=std::string(roomProtocol)+(lobbyConfirmed&&!room.started?"R ":"P ")+std::to_string(room.code)+" "+room.token+" "+std::to_string(cursor);
   if(room.seat==1&&room.started)body+=" "+std::to_string(std::min(60,150-int(roomReplay.size())));
   for(int n=0;n<32&&!room.outgoing.empty();++n){body+='\n';body+=room.outgoing.front();room.outgoing.pop_front();}
   room.pollBatch.begin(std::move(body));
  }
  room.request=sendService("room-relay",room.pollBatch.body);
  // Keep the 30 Hz simulation, but send two frames per poll as on web.
  room.poll=now+std::chrono::milliseconds(room.started?67:300);
 }
}

static std::filesystem::path profileDirectory(){return slotPath().parent_path();}
static std::filesystem::path cloudFile(const char* name){return profileDirectory()/saveProfileFilename(name);}
static const char* cloudSlotRoute(){return std::array{"cloud-slot","cloud-slot-2","cloud-slot-3"}[saveProfile];}
static void loadSaveProfile(){
 std::ifstream saved(profileDirectory()/"save-profile");
 int index=0;
 if(saved>>index&&index>=0&&index<saveProfileCount)saveProfile=index;
}
static bool saveSetupBackup(){
 if(slotPath().empty())return false;
 const auto record=readSlot();
 if(record.empty()){
  std::error_code error;
  return !std::filesystem::exists(slotPath(),error)&&!error;
 }
 const auto backup=cloudFile("setup-backup.rf");
 return writeSlotAt(backup,readSlotAt(backup),record);
}
static bool needsNativeSetup(const std::filesystem::path& preferences){
 if(preferences.empty())return false;
 std::ifstream saved(profileDirectory()/"setup-state");
 if(saved)return saved.get()=='P';
 std::error_code error;
 return loadedRecord.empty()&&cloudKey.empty()&&!std::filesystem::is_regular_file(preferences,error);
}
static void saveSetupState(bool complete){
 if(slotPath().empty())return;
 const auto file=profileDirectory()/"setup-state";
 writeSlotAt(file,readSlotAt(file),Bytes{static_cast<unsigned char>(complete?'1':'P')});
}
static bool validRecoveryKey(const std::string& key){
 return key.size()==43&&std::all_of(key.begin(),key.end(),[](char ch){
  return (ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='-'||ch=='_';
 });
}
static bool validCloudSession(const std::string& key){
 const auto split=key.find('.');
 if(split==std::string::npos)return validRecoveryKey(key);
 return split>=3&&split<=20&&std::all_of(key.begin(),key.begin()+split,cloudNameChar)&&
  validRecoveryKey(key.substr(split+1));
}
static std::string saveHex(const Bytes& data){
 constexpr char digits[]="0123456789abcdef";
 std::string hex;hex.reserve(data.size()*2);
 for(unsigned byte:data){hex+=digits[byte>>4];hex+=digits[byte&15];}
 return hex;
}
static bool unpackCloudHex(const std::string& hex,Bytes& bytes){
 auto digit=[](char ch){return ch>='0'&&ch<='9'?ch-'0':ch>='a'&&ch<='f'?ch-'a'+10:-1;};
 if(hex.size()<48||hex.size()%2||hex.size()>saveLimit*2)return false;
 bytes.reserve(hex.size()/2);
 for(size_t i=0;i<hex.size();i+=2){
  int a=digit(hex[i]),b=digit(hex[i+1]);if(a<0||b<0)return false;
  bytes.push_back(static_cast<unsigned char>(a*16+b));
 }
 uint32_t size=0,hash=0;
 std::memcpy(&size,bytes.data()+4,4);std::memcpy(&hash,bytes.data()+8,4);
 return size==bytes.size()&&hash==digest(bytes);
}
static std::string nativeSnapshot(){
 std::string data=saveHex(readSlot());
 int fields[]={accent,sound,best,ditherIndex+1,perf.enabled,soundtrack,accessibilityFlags(),
  int(learnedCues),darkMode,rookStyle,int(weaponStylesPacked),mouseLook};
 data+='\n';
 for(size_t i=0;i<std::size(fields);++i){if(i)data+=' ';data+=std::to_string(fields[i]);}
 return data;
}
static std::string cloudAuthOrigin,cloudPlayerId,identityToken;
static std::future<ServiceReply> identityRequest;
static std::chrono::steady_clock::time_point nextIdentityCheck{};
static int cloudRevision=0,cloudJob=0;
static bool cloudNeedsRestore=false,cloudDirty=false,suppressCloudTrack=false;
static std::future<ServiceReply> cloudRequest;
static std::chrono::steady_clock::time_point nextCloudUpload{};
static std::chrono::steady_clock::time_point nextCloudCheck{};
static bool cloudWasSafe=false;
static constexpr int cloudAutoPull=8;
static bool cloudOnLinkedServer(){return !cloudKey.empty()&&cloudEndpoint()==cloudOrigin;}
static std::string balancePlayerId(){
 if(cloudOnLinkedServer()&&!validRecoveryKey(cloudKey))return cloudPlayerId;
 if(slotPath().empty())return {};
 const auto file=profileDirectory()/"balance-player";
 std::string id;
 if(std::ifstream input(file);input>>id&&balance::validPlayerId(id))return id;
 uint32_t words[4]{};
 try{balanceNonce(words);}catch(...){return {};}
 if(!(words[0]|words[1]|words[2]|words[3]))return {};
 char hex[33];
 snprintf(hex,sizeof hex,"%08x%08x%08x%08x",words[0],words[1],words[2],words[3]);
 id=hex;
 return writeSlotAt(file,readSlotAt(file),Bytes(id.begin(),id.end()))?id:std::string{};
}
static bool cloudCanUpload(){return cloudOnLinkedServer()&&!cloudNeedsRestore;}
static bool nativeCloudPolling(){return cloudCanApply()&&cloudCanUpload()&&!validRecoveryKey(cloudKey);}
static void rememberCloudPending(bool pending){
 const auto file=cloudFile("cloud-pending");
 std::error_code error;
 if(pending){
  if(!std::filesystem::is_regular_file(file,error))std::ofstream(file).put('1');
 }else std::filesystem::remove(file,error);
}
static void nativeCloudChanged(){
 if(suppressCloudTrack||setupReplay||!cloudCanUpload())return;
 cloudDirty=true;
 rememberCloudPending(true);
}
static void showCloudStatus(int status){
 std::error_code code;
 const int link=cloudKey.empty()?0:validRecoveryKey(cloudKey)?2:1;
 setCloudStatus(status,link,std::filesystem::is_regular_file(cloudFile("cloud-backup"),code));
}
static bool saveCloudLink(){
 auto file=cloudFile("cloud-link");
 std::error_code code;
 std::filesystem::create_directories(file.parent_path(),code);
 if(cloudKey.empty()){std::filesystem::remove(file,code);return !code;}
 std::string text=cloudKey+" "+std::to_string(cloudRevision)+" "+std::to_string(int(cloudNeedsRestore))+" "+cloudOrigin+" "+cloudPlayerId+"\n";
 if(!writeSlotAt(file,readSlotAt(file),Bytes(text.begin(),text.end())))return false;
#ifndef _WIN32
 std::filesystem::permissions(file,std::filesystem::perms::owner_read|std::filesystem::perms::owner_write,code);
#endif
 return true;
}
static void loadCloudLink(){
 cloudPlayerId.clear();nextIdentityCheck={};
 std::ifstream in(cloudFile("cloud-link"));
 cloudOrigin=rookfallServiceRoot;
 if(!(in>>cloudKey>>cloudRevision>>cloudNeedsRestore)||!validCloudSession(cloudKey)){cloudKey.clear();cloudRevision=0;cloudNeedsRestore=false;}
 else {std::string origin;if(in>>origin)cloudOrigin=std::move(origin);
  std::string player;if(in>>player&&balance::validPlayerId(player))cloudPlayerId=std::move(player);
 }
 std::error_code error;
 cloudDirty=cloudCanUpload()&&std::filesystem::is_regular_file(cloudFile("cloud-pending"),error);
}
static bool applyNativeSnapshot(const std::string& snapshot){
 std::istringstream lines(snapshot);
 std::string encoded,preferences;
 if(!std::getline(lines,encoded)||!std::getline(lines,preferences))return false;
 Bytes record;
 if(!encoded.empty()&&!unpackCloudHex(encoded,record))return false;
 std::istringstream prefs(preferences);
 std::array<int,12> fields={0,1,0,2,0,defaultSoundtrack,0,0,0,0,0,0};
 for(auto& value:fields){
  std::string item;if(!(prefs>>item))return false;
  if(item=="-")continue;
  try {size_t size=0;int parsed=std::stoi(item,&size);if(size!=item.size())return false;value=parsed;}
  catch(...){return false;}
 }
 auto backup=cloudFile("cloud-backup");
 auto old=nativeSnapshot();
 if(!writeSlotAt(backup,readSlotAt(backup),Bytes(old.begin(),old.end()))||!writeSlot(loadedRecord,record))return false;
 loadSlot();
 selectedDifficulty=std::min(selectedDifficulty,profile.highestDifficulty);
 if(starting==SpoolSlot&&!spoolUnlocked)starting=Hammer;
 if(setupStep>=0){renderRequested=true;return true;}
 accent=std::clamp(fields[0],0,accentCount-1);sound=fields[1]!=0;best=std::max(0,fields[2]);
 ditherIndex=std::clamp(fields[3],1,6)-1;perf.enabled=fields[4]!=0;soundtrack=loadSoundtrack(fields[5]);
 loadAccessibilityFlags(fields[6]);learnedCues=unsigned(fields[7])&lessonMask;darkMode=fields[8]!=0;
 loadCosmetics(fields[9],unsigned(fields[10]));mouseLook=fields[11]!=0;
 suppressCloudTrack=true;savePrefs();suppressCloudTrack=false;
 resetHit();refreshSoundtrack();return true;
}
static void cloudSend(int job,std::string body){
 cloudJob=job;
 cloudRequest=sendService(cloudSlotRoute(),std::move(body));
 showCloudStatus(1);
}
extern "C" void cloudAction(int action){
 if(cloudRequest.valid()){showCloudStatus(1);return;}
 if(action==0){loadCloudLink();showCloudStatus(cloudNeedsRestore?5:0);return;}
 if(action==1||action==2){
  if(!cloudKey.empty()&&!validRecoveryKey(cloudKey)){showCloudStatus(2);return;}
  std::string body=std::string(action==1?"A ":"S ")+cloudFields[0]+" "+cloudFields[1];
  if(action==1){
   if(validRecoveryKey(cloudKey))body+=" "+cloudKey;
   else if(!readSlot().empty())body+="\n"+nativeSnapshot();
  }
  cloudAuthOrigin=cloudEndpoint();
  cloudSend(action,std::move(body));
 }else if(action==4){
  if(!cloudCanUpload()){if(cloudNeedsRestore)showCloudStatus(5);return;}
  if(readSlot().empty()){cloudDirty=false;rememberCloudPending(false);showCloudStatus(8);return;}
  cloudDirty=false;
  rememberCloudPending(true);
  cloudSend(action,"U "+cloudKey+" "+std::to_string(cloudRevision)+"\n"+nativeSnapshot());
 }else if(action==5&&cloudOnLinkedServer())cloudSend(action,"R9 "+cloudKey);
 else if(action==6){
  const std::string old=std::move(cloudKey);
  cloudKey.clear();cloudPlayerId.clear();cloudNeedsRestore=cloudDirty=false;cloudRevision=0;
  rememberCloudPending(false);
  if(!saveCloudLink()){showCloudStatus(7);return;}
  if(!old.empty()&&!validRecoveryKey(old))cloudSend(action,"X "+old);
  else showCloudStatus(0);
 }
 else if(action==7){
  std::ifstream file(cloudFile("cloud-backup"));std::stringstream body;body<<file.rdbuf();
  if(!file.eof()&&!file){showCloudStatus(7);return;}
  if(!applyNativeSnapshot(body.str())){showCloudStatus(7);return;}
  cloudNeedsRestore=!cloudKey.empty();cloudDirty=false;
  rememberCloudPending(false);
  showCloudStatus(saveCloudLink()?0:7);
 }
}
static void completeCloudRequest(){
 if(serviceReady(cloudRequest)){
  auto reply=cloudRequest.get();
  const bool auth=cloudJob==1||cloudJob==2;
  const bool automatic=cloudJob==cloudAutoPull;
  if(automatic){
   cloudChecking=false;
   if(reply.status!=200&&reply.status!=401)return;
  }
  if(cloudJob==6){showCloudStatus(0);return;}
  if(reply.status!=200){
   if(reply.status==401&&!auth){
    cloudKey.clear();cloudPlayerId.clear();cloudNeedsRestore=cloudDirty=false;cloudRevision=0;saveCloudLink();
   }
   if(reply.status==409&&!auth){cloudNeedsRestore=true;saveCloudLink();}
   if(cloudJob==4){
    const bool retry=reply.status==0||reply.status>=500||reply.status==408||reply.status==429;
    cloudDirty=retry&&cloudCanUpload();
    rememberCloudPending(cloudDirty);
   }
   showCloudStatus(reply.status==429?12:reply.status==401?(auth?6:9):
    reply.status==404?6:reply.status==409?(auth?11:5):7);
   nextCloudUpload=serviceTime()+std::chrono::seconds(10);
   return;
  }
  std::istringstream data(reply.body);
  int revision=0;
  if(auth){
   std::string key;
   bool restore=false;
   if(!(data>>key>>revision>>restore)||revision<0||!validCloudSession(key)||validRecoveryKey(key)){
    showCloudStatus(7);return;
   }
   if(restore&&loadedRecord.empty()&&!validRecoveryKey(cloudKey)){restore=false;revision=0;}
   std::string player;
   cloudPlayerId=(data>>player&&balance::validPlayerId(player))?player:std::string{};
   nextIdentityCheck={};
   cloudKey=std::move(key);cloudOrigin=cloudAuthOrigin;cloudNeedsRestore=restore;
   cloudDirty=!restore&&revision==0&&!loadedRecord.empty();
   nextCloudCheck={};
  }else if(!(data>>revision)||revision<0){showCloudStatus(7);return;}
  if(automatic){
   if(revision<=cloudRevision)return;
   if(cloudDirty||readSlot()!=loadedRecord){
    cloudNeedsRestore=true;cloudDirty=false;saveCloudLink();
    showCloudStatus(5);return;
   }
   if(!cloudCanApply())return;
  }
  if(cloudJob==5||automatic){
   if(revision==0){showCloudStatus(13);return;}
   auto split=reply.body.find('\n');
   if(split==std::string::npos||!applyNativeSnapshot(reply.body.substr(split+1))){showCloudStatus(7);return;}
   cloudNeedsRestore=cloudDirty=false;
  }
  cloudRevision=revision;
  const bool saved=saveCloudLink();
  if(saved)rememberCloudPending(cloudDirty);
  showCloudStatus(saved?(auth?(cloudNeedsRestore?4:2):3):7);
  nextCloudUpload={};
 }
}
static bool selectSaveProfile(int index){
 completeCloudRequest();
 if(cloudRequest.valid()||slotPath().empty())return false;
#ifdef _WIN32
 if(saveQueue){
  saveQueue->drain();
  pollSaveResult();
  if(saveError)return false;
  saveQueue.reset();
 }
#endif
 const auto file=profileDirectory()/"save-profile";
 if(!writeSlotAt(file,readSlotAt(file),Bytes{static_cast<unsigned char>('0'+index)}))return false;
 saveProfile=index;
 saveError=false;
 loadSlot();
 selectedDifficulty=std::min(selectedDifficulty,profile.highestDifficulty);
 if(starting==SpoolSlot&&!spoolUnlocked)starting=Hammer;
 loadCloudLink();
 clearCloudForm();
 showCloudStatus(cloudNeedsRestore?5:0);
 nextCloudUpload=nextCloudCheck={};
 cloudChecking=cloudWasSafe=false;
 cloudPlayUntil={};
 return true;
}
static void flushCloudQueue(){
 if(cloudDirty&&!cloudRequest.valid()&&cloudCanUpload())cloudAction(4);
}
static void pumpNativeServices(float dt){
 pumpNativeRoom(dt);
 completeCloudRequest();
 const auto now=serviceTime();
 if(serviceReady(identityRequest)){
  auto reply=identityRequest.get();
  if(reply.status==200&&identityToken==cloudKey&&cloudOnLinkedServer()&&balance::validPlayerId(reply.body)){
   cloudPlayerId=std::move(reply.body);
   saveCloudLink();
  }
 }
 if(balance::consent&&cloudOnLinkedServer()&&!validRecoveryKey(cloudKey)&&cloudPlayerId.empty()&&
    !identityRequest.valid()&&now>=nextIdentityCheck){
  identityToken=cloudKey;
  identityRequest=sendService(cloudSlotRoute(),"I "+identityToken);
  nextIdentityCheck=now+std::chrono::seconds(15);
 }
 if(now>=nextCloudUpload)flushCloudQueue();
 const bool safe=nativeCloudPolling();
 if(safe&&!cloudWasSafe)nextCloudCheck={};
 cloudWasSafe=safe;
 if(safe&&!cloudDirty&&!cloudRequest.valid()&&now>=nextCloudCheck){
  nextCloudCheck=now+std::chrono::seconds(15);
  cloudChecking=true;cloudJob=cloudAutoPull;
  cloudRequest=sendService(cloudSlotRoute(),"R9 "+cloudKey);
 }
}
static std::future<ServiceReply> socialRequestJob;
static std::string socialAccount(){
 const auto split=cloudKey.find('.');
 if(split==std::string::npos||!cloudOnLinkedServer()||!validCloudSession(cloudKey))return {};
 return cloudKey.substr(0,split);
}
static bool socialVisible(){return socialForeground;}
static bool socialNativeIdlePoll(){return socialVisible()&&!socialAccount().empty();}
static void sendSocial(const std::string& command){
 const auto end=command.find(' ');
 const std::string token=socialAccount().empty()?"-":cloudKey;
 std::string body="F "+command.substr(0,end)+" "+token;
 if(end!=std::string::npos)body+=command.substr(end);
 socialRequestJob=sendService("cloud-slot",std::move(body));
}
static void pollSocial(){
 if(!serviceReady(socialRequestJob))return;
 auto reply=socialRequestJob.get();
 if(reply.body.size()>8500)socialResult(502,"");
 else socialResult(reply.status,reply.body.c_str());
}
static bool nativeServicesActive(){
 if(balance::requestOutstanding||(!balance::pending.empty()&&balance::retrySeconds==0))return true;
 if(nativeRoom.seat<0&&serviceReady(nativeRoom.request))nativeRoom.request.get();
 return nativeRoom.seat>=0||nativeRoom.request.valid()||cloudRequest.valid()||
        identityRequest.valid()||socialRequestJob.valid()||cloudDirty;
}
static void nativeServicesShutdown(){
 if(socialRequestJob.valid())socialRequestJob.wait();
 if(balanceRequest.valid())balanceRequest.wait();
 if(nativeRoom.request.valid())nativeRoom.request.wait();
 if(nativeRoom.inputRequest.valid())nativeRoom.inputRequest.wait();
 if(!nativeRoom.token.empty())
  sendService("room-relay",std::string(roomProtocol)+"L "+std::to_string(nativeRoom.code)+" "+nativeRoom.token).wait();
 if(cloudRequest.valid()){cloudRequest.wait();completeCloudRequest();}
 if(serviceTime()>=nextCloudUpload)flushCloudQueue();
 if(cloudRequest.valid()){cloudRequest.wait();completeCloudRequest();}
}
