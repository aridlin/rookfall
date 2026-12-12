#pragma once

// The service owns relationships and privacy settings. The client only keeps the
// current menu view and sends commands through the existing account transport.
enum class SocialPage { Contacts, Search, Player };
struct SocialContact {
 char kind;
 std::string name;
 int value;
};
struct SocialProfile {
 std::string name;
 bool visible=false;
 std::array<unsigned long long,7> stats{};
};
static Screen socialParent=Screen::Multiplayer;
static bool cloudFromSocial=false,socialForeground=true;
static SocialPage socialPage=SocialPage::Contacts;
static std::string socialUser,socialInput,socialTarget,socialAccountSeen,socialRequester;
static std::vector<SocialContact> socialContacts;
static SocialProfile socialProfile;
static char socialKind=0;
static int socialRoom=0,socialListPage=0;
static bool socialPublic=false,socialBusy=false;
static const char* socialNotice=nullptr;
static std::string socialOperation,socialQueued;
static std::chrono::steady_clock::time_point socialNextBeat{},socialNextList{},socialNextAccount{};
static std::string socialAccount();
static bool socialVisible();
static void sendSocial(const std::string& command);
static void pollSocial();

static std::string socialUpper(std::string text){
 for(char& ch:text)if(ch>='a'&&ch<='z')ch=char(ch-'a'+'A');
 return text;
}

static void socialRequest(std::string command){
 if(socialBusy){
  if(command!="beat"&&command!="list")socialQueued=std::move(command);
  return;
 }
 socialBusy=true;socialRequester=socialAccount();
 socialOperation=command;
 sendSocial(command);
 if(command!="beat"&&command!="list")renderRequested=true;
}

static void socialResult(int status,const char* body){
 socialBusy=false;
 if(socialRequester!=socialAccount()){socialQueued.clear();return;}
 if(socialOperation!="beat"){
  if(status==200){
   std::istringstream input(body);
   char line=0;int enabled=0;
   std::string user;
   if(input>>line>>user>>enabled&&line=='F'){
    socialUser=user=="-"?"":user;socialPublic=enabled!=0;
    socialContacts.clear();
    while(input>>line){
     if(line=='E'){
      SocialContact contact{};
      if(!(input>>contact.kind>>contact.name>>contact.value))break;
      if(socialContacts.size()<128)socialContacts.push_back(std::move(contact));
     }else if(line=='P'){
      SocialProfile profile;int visible=0;
      if(!(input>>profile.name>>visible))break;
      profile.visible=visible!=0;
      if(profile.visible)for(auto& value:profile.stats)input>>value;
      if(input&&profile.name==socialTarget)socialProfile=std::move(profile);
     }else break;
    }
    const auto priority=[](const SocialContact& contact){
     return contact.kind=='J'?0:contact.kind=='I'?1:contact.kind=='F'?(contact.value?2:3):4;
    };
    std::stable_sort(socialContacts.begin(),socialContacts.end(),
     [&](const auto& a,const auto& b){return priority(a)<priority(b);});
    if(socialOperation.rfind("invite ",0)==0)socialNotice="INVITE SENT";
    else if(socialOperation.rfind("request ",0)==0)socialNotice="REQUEST SENT";
    else if(socialOperation.rfind("publish ",0)==0)socialNotice=socialPublic?"STATS ARE PUBLIC":"STATS ARE PRIVATE";
    else if(socialOperation!="list")socialNotice=nullptr;
   }
  }else if(status!=0||screen==Screen::Social){
   socialNotice=status==401?"SIGN IN TO USE FRIENDS":status==404?"PLAYER OR ROOM UNAVAILABLE":
                status==409?"REQUEST OR ROOM NO LONGER AVAILABLE":status==429?"TRY AGAIN IN A MOMENT":
                "FRIENDS SERVICE UNAVAILABLE";
  }
  renderRequested=true;
 }
 if(!socialQueued.empty()&&(screen==Screen::Social||socialQueued.rfind("dismiss ",0)==0)){
  auto next=std::move(socialQueued);
  socialQueued.clear();socialRequest(std::move(next));
 }else socialQueued.clear();
}

static void tickSocial(){
 pollSocial();
 const auto now=std::chrono::steady_clock::now();
 if(now<socialNextAccount)return;
 socialNextAccount=now+std::chrono::milliseconds(400);
 const auto account=socialAccount();
 if(account!=socialAccountSeen){
  socialAccountSeen=account;socialUser=account;socialContacts.clear();socialPublic=false;
  socialNextBeat=socialNextList={};renderRequested=true;
 }
 if(socialBusy)return;
 if(socialVisible()&&!account.empty()&&now>=socialNextBeat){
  socialNextBeat=now+std::chrono::seconds(25);socialRequest("beat");return;
 }
 if(screen==Screen::Social&&!account.empty()&&now>=socialNextList){
  socialNextList=now+std::chrono::seconds(10);socialRequest("list");
 }
}

static bool socialCanInviteRoom(){
 return roomStatus==RoomWaiting&&!socialAccountSeen.empty()&&roomNames[0]==roomDisplayName(socialAccountSeen);
}

static void showSocial(Screen parent){
 socialParent=parent;socialPage=SocialPage::Contacts;socialListPage=0;
 socialInput.clear();socialTarget.clear();socialNotice=nullptr;
 socialNextList=socialNextAccount={};show(Screen::Social,0);
}

static void socialOpenProfile(const std::string& name,char kind=0,int room=0){
 socialPage=SocialPage::Player;socialTarget=name;socialKind=kind;socialRoom=room;
 socialProfile={};socialNotice=nullptr;focused=0;
 socialRequest("view "+name);
}

static constexpr int socialRows=4;
static constexpr int socialFirstRow=30,socialFirstKey=100;
static void socialInvoke(int id){
 if(id==0){
  if(socialPage!=SocialPage::Contacts){
   socialPage=SocialPage::Contacts;socialNotice=nullptr;focused=0;return;
  }
  show(socialParent,5);
  return;
 }
 if(id==1){socialPage=SocialPage::Search;socialInput.clear();socialNotice=nullptr;focused=3;return;}
 if(id==2){
  cloudFromSocial=true;show(Screen::Cloud,1);cloudAction(0);return;
 }
 if(id==3&&socialPage==SocialPage::Search){
  if(socialInput.size()<3){socialNotice="ENTER AT LEAST THREE CHARACTERS";return;}
  socialOpenProfile(socialInput);return;
 }
 if(id==4&&socialPage==SocialPage::Search){
  if(!socialInput.empty())socialInput.pop_back();
  return;
 }
 if(socialPage==SocialPage::Search&&id>=socialFirstKey&&id<socialFirstKey+128){
  const char ch=char(id-socialFirstKey);
  if(cloudNameChar(ch)&&socialInput.size()<20)socialInput+=ch;
  return;
 }
 if(id==5){socialRequest(std::string("publish ")+(socialPublic?"0":"1"));return;}
 if(id==6||id==7){
  socialListPage=std::max(0,socialListPage+(id==6?-1:1));return;
 }
 if(id==8){socialOpenProfile(socialUser);return;}
 if(id>=socialFirstRow&&id<socialFirstRow+socialRows){
  const auto row=static_cast<size_t>(socialListPage*socialRows+id-socialFirstRow);
  if(row<socialContacts.size()){
   const auto& contact=socialContacts[row];
   socialOpenProfile(contact.name,contact.kind,contact.value);
  }
  return;
 }
 if(socialPage!=SocialPage::Player||socialTarget.empty())return;
 if(id==9){
  if(socialKind=='J'&&socialRoom>=100000&&socialRoom<=999999){
   socialRequest("dismiss "+socialTarget);
   show(Screen::Rooms,4);roomStatus=RoomConnecting;enteringCode=false;joinRoom(socialRoom);
  }else if(socialKind=='I'){
   socialRequest("accept "+socialTarget);socialPage=SocialPage::Contacts;focused=0;
  }else if(socialKind=='F'&&socialParent==Screen::Rooms&&socialCanInviteRoom()){
   socialRequest("invite "+socialTarget+" "+std::to_string(roomCode));
  }else if(socialKind==0){
   socialRequest("request "+socialTarget);socialPage=SocialPage::Contacts;focused=0;
  }
 }
 if(id==10){
  socialRequest(std::string(socialKind=='J'?"dismiss ":"remove ")+socialTarget);
  socialPage=SocialPage::Contacts;focused=0;
 }
}

static bool socialTextKey(char key,bool down,bool repeat){
 if(screen!=Screen::Social||socialPage!=SocialPage::Search)return false;
 if(key=='\t'||key==0)return false;
 if(key!=27&&key!='\r'&&key!='\b'&&!cloudNameChar(key))return false;
 if(!down||repeat)return true;
 if(key==27)socialInvoke(0);
 else if(key=='\r')socialInvoke(3);
 else if(key=='\b')socialInvoke(4);
 else socialInvoke(socialFirstKey+key);
 renderRequested=true;
 return true;
}
