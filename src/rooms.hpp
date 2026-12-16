#pragma once

// The browser host orders input on a fixed clock. Both peers run the same
// simulation and keep rendering native game UI at their own resolution.
enum RoomStatus { RoomIdle, RoomOpening, RoomWaiting, RoomConnecting, RoomMissing, RoomFailed, RoomEnded, RoomVersion, RoomLobby, RoomTaken, RoomTimeout, RoomClosed };
static constexpr bool supportsRooms=true;
static int onlineSeat=-1,roomCode=0;
static RoomStatus roomStatus=RoomIdle;
static int lobbyMask=0,lobbySeat=0,lobbyMode=0,lobbyStarter=0;
static bool lobbyConfirmed=false;
static unsigned onlineSeed=0;
static bool applyingOnlineFrame=false,enteringCode=false;
static bool editingHostCode=false,roomReconnecting=false;
static int hostCode=-1;
static std::string roomDigits(int code){
 return std::to_string(1000000+code).substr(1);
}
static int joinCode=0,joinDigits=0,onlineOldStarter=0,onlineOldDifficulty=0;
static bool onlineOldSpool=false,onlineDumbassMode=false;

static std::array<std::string,2> roomNames;
static std::string roomDisplayName(const std::string& name){
 if(name.size()<3||name.size()>20)return {};
 std::string display;
 for(char ch:name){
  if(ch>='a'&&ch<='z')display+=char(ch-'a'+'A');
  else if((ch>='0'&&ch<='9')||ch=='_')display+=ch;
  else return {};
 }
 return display;
}
static const char* roomPlayerLabel(int seat){
 return onlineSeat>=0&&!roomNames[seat].empty()?roomNames[seat].c_str():seat==0?"P1":"P2";
}

extern "C" void createRoom(int mode,int code);
extern "C" void joinRoom(int code);
extern "C" void closeRoom();
extern "C" void sendRoomInput(int operation,int code,int value);
static bool roomPartnerVisualReady=false;
static KnightHop roomLocalHop;
static float roomLocalHeading=0;
static vec2 roomLocalVelocity{};
static bool roomRemoteVisualReady=false;
static vec2 roomRemoteVisual{};
static vec2 roomPartnerVisual{},roomLocalTouch{};
static std::array<bool,4> roomLocalDirections{};
static bool onlineMatch(){return onlineSeat>=0;}
