#pragma once

// The browser host orders input on a fixed clock. Both peers run the same
// simulation and keep rendering native game UI at their own resolution.
enum RoomStatus { RoomIdle, RoomOpening, RoomWaiting, RoomConnecting, RoomMissing, RoomFailed, RoomEnded, RoomVersion };
static constexpr bool supportsRooms=true;
static int onlineSeat=-1,roomCode=0;
static RoomStatus roomStatus=RoomIdle;
static unsigned onlineSeed=0;
static bool applyingOnlineFrame=false,enteringCode=false;
static int joinCode=0,joinDigits=0,onlineOldStarter=0,onlineOldDifficulty=0;
static bool onlineOldSpool=false,onlineDumbassMode=false;

extern "C" void createRoom(int mode);
extern "C" void joinRoom(int code);
extern "C" void closeRoom();
extern "C" void sendRoomInput(int operation,int code,int value);
static bool roomPartnerVisualReady=false;
static float roomLocalHeading=0;
static vec2 roomLocalVelocity{};
static bool roomRemoteVisualReady=false;
static vec2 roomRemoteVisual{};
static vec2 roomPartnerVisual{},roomLocalTouch{};
static std::array<bool,4> roomLocalDirections{};
static bool onlineMatch(){return onlineSeat>=0;}
