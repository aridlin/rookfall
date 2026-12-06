#pragma once
#include <deque>

using RoomAction=std::array<int,4>;
static std::deque<std::vector<RoomAction>> roomReplay;
static std::vector<RoomAction> roomFrameActions;
static float roomReplayClock=0;
static bool roomSecondTick=false;
static void resetRoomPresentation(){
 roomReplay.clear();roomFrameActions.clear();roomReplayClock=0;roomSecondTick=false;
 roomPartnerVisualReady=false;roomLocalTouch={};roomLocalDirections={};
}

static void roomStateChanged(int status,int code){
 if(status<RoomIdle||status>RoomVersion)return;
 if(onlineMatch()&&status>=RoomMissing){
  onlineSeat=-1;applyingOnlineFrame=false;coopActive=false;resetRoomPresentation();
  starting=onlineOldStarter;selectedDifficulty=onlineOldDifficulty;spoolUnlocked=onlineOldSpool;
  enterRoomMenu();
 }
 roomStatus=static_cast<RoomStatus>(status);roomCode=code;
 if(roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting)focused=4;
 else if(!enteringCode)focused=0;
 renderRequested=true;
}
static void startRoomGame(int seat,int mode,unsigned seed){
 if((seat!=0&&seat!=1)||mode<0||mode>5||screen!=Screen::Rooms)return;
 onlineOldStarter=starting;onlineOldDifficulty=selectedDifficulty;onlineOldSpool=spoolUnlocked;
 starting=Hammer;selectedDifficulty=0;spoolUnlocked=false;
 onlineSeat=seat;onlineSeed=seed;roomStatus=RoomIdle;
 onlineDumbassMode=mode>=3;mode%=3;resetRoomPresentation();
 coopActive=mode==0;
 if(mode==0){
  coopSkins={0,1};beginRun();
  sendRoomInput(7,equippedRook(),0);
 }else if(mode==1)startDuel();else startCheckerBattle();
}
static void applyRoomAction(int seat,int operation,int code,int value){
 if(!onlineMatch()||(seat!=0&&seat!=1))return;
 applyingOnlineFrame=true;
 if(operation==1&&code>=0&&code<=22&&value>=0&&value<=3){
  if(seat==0&&code!=9&&code!=10)inputKey(code,value&1,value&2);
  if(seat==1&&code>=13&&code<=22&&code!=18&&code!=21&&pairedControls())inputKey(code,value&1,value&2);
 }else if(operation==2){
  if(coopChoiceScreen()){
   if(seat==coopDraftSeat&&code>=0&&code<=(screen==Screen::Upgrade?4:2))invoke(code);
  }else if(coopActive&&screen==Screen::Counter&&code>=80&&code<80+2*counterStockSize){
   int choice=code-80;buyCoopCounterItem(seat,choice%counterStockSize,choice/counterStockSize);
  }else if(coopActive&&screen==Screen::Play&&seat==1&&code>=2&&code<=4&&guestRook.hp>0){
   GuestFighter fighter;invoke(code);
  }else if(seat==0&&code>=0&&code<184)invoke(code);
  if(seat==1&&screen==Screen::CheckerBattle&&(code>=14&&code<18||code>=142&&code<184))invoke(code);
 }else if(operation==3&&seat==0){
  stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==5&&seat==1&&coopActive){
  partnerStick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==6&&screen==Screen::Duel){
  matchInputs[seat].stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==7&&coopActive&&code>=0&&code<rookStyleCount&&value==0){
  coopSkins[seat]=code;worldUploadNeeded=true;
 }else if(operation==4){
  auto& receiver=matchInputs[seat];receiver={};
  if(seat==0){std::fill(keys,keys+4,false);stick={};dragging=false;keyPress=-1;}
  else{std::fill(partnerKeys,partnerKeys+4,false);partnerMove=partnerStick={};partnerDash=false;}
 }
 applyingOnlineFrame=false;
}
static void tickRoomGame(){
 if(!onlineMatch())return;
 applyingOnlineFrame=true;tickFrame(1.f/60);applyingOnlineFrame=false;
}
static bool queueRoomFrame(std::vector<RoomAction> actions){
 if(roomReplay.size()>=150)return false;
 roomReplay.emplace_back(std::move(actions));return true;
}
static void animateRoomGuest(float elapsed){
 float dt=std::clamp(elapsed,0.f,.10f);
 constexpr float frame=1.f/60;
 roomReplayClock=std::min(roomReplayClock+dt,frame*2);
 // Replay packets at the simulation rate. Catch up gradually after a burst,
 // without skipping any of the authoritative input events.
 int bonus=roomReplay.size()>6?std::min(5,int(roomReplay.size())-5):0;
 for(int steps=0;steps<8&&!roomReplay.empty()&&(roomReplayClock>=frame||bonus>0);++steps){
  if(roomReplayClock>=frame)roomReplayClock-=frame;
  else --bonus;
  if(!roomSecondTick){
   auto actions=std::move(roomReplay.front());
   for(const auto& item:actions){applyRoomAction(item[0],item[1],item[2],item[3]);if(!onlineMatch())return;}
  }
  tickRoomGame();
  if(!onlineMatch())return;
  if(roomSecondTick)roomReplay.pop_front();
  roomSecondTick=!roomSecondTick;
 }
 if(!coopActive||screen!=Screen::Play||guestRook.hp<=0){roomPartnerVisualReady=false;return;}
 const vec2 authoritative=partnerPosition();
 if(!roomPartnerVisualReady||glm::distance(roomPartnerVisual,authoritative)>1.16f)roomPartnerVisual=authoritative;
 roomPartnerVisualReady=true;
 vec2 movement=roomLocalTouch+vec2(float(roomLocalDirections[1])-roomLocalDirections[0],
                                    float(roomLocalDirections[3])-roomLocalDirections[2]);
 if(glm::dot(movement,movement)>.01f){
  movement=glm::normalize(movement)*(3.1f*(1+.12f*guestBuild.ranks[Boots])*dt);
  vec2 step=roomPartnerVisual;
  move(step.x,step.y,movement.x,movement.y,.30f);
  vec2 ahead=step-authoritative;
  float lead=glm::length(ahead);
  if(lead>.47f)step=authoritative+ahead*(.47f/lead);
  if(dungeon.fits(step.x,step.y,.30f))roomPartnerVisual=step;
 }else roomPartnerVisual=glm::mix(roomPartnerVisual,authoritative,1.f-std::exp(-dt*20.f));
 worldUploadNeeded=true;
}
static void roomFocusLost(){
 roomLocalDirections={};roomLocalTouch={};dragging=false;pointerPress=-1;mouseAim={};
 if(onlineMatch())sendRoomInput(4,0,0);
}
static void platformGameKey(int k,int down,int repeat){
 if(!onlineMatch()){inputKey(k,down,repeat);return;}
 if(coopChoiceScreen()&&k!=5&&k!=9){
  if(onlineSeat==coopDraftSeat)inputKey(k,down,repeat);
  return;
 }
 if(k==5&&down&&!repeat&&(onlineSeat==1||competitive(screen))){closeRoom();return;}
 if(k==9){inputKey(k,down,repeat);return;}
 if(k==10)return;
 if(coopActive&&screen==Screen::Counter&&k!=5){
  if(onlineSeat==0||k!=4||focused!=6)inputKey(k,down,repeat);
  return;
 }
 if(onlineSeat==0&&screen!=Screen::Play&&screen!=Screen::Puzzle&&!competitive(screen)){
  inputKey(k,down,repeat);return;
 }
 if(onlineSeat==1){
  if(k<4){roomLocalDirections[k]=down;k+=13;}
  else if(k==4)k=17;
  else if(k==18)k=19;
  else if(k==12&&coopActive&&screen==Screen::Play){
   if(down&&!repeat){
    GuestFighter fighter;
    sendRoomInput(2,nearTrial()?2:nearDiscovery()>=0?4:3,0);
   }
   return;
  }
  else if(k==12)k=20;
  else if(k==21)k=22;
  else return;
 }
 if(!repeat)sendRoomInput(1,k,down);
}
static void platformPointer(int event,float x,float y,int finger){
 if(!onlineMatch()){pointer(event,x,y,finger);return;}
 if(coopChoiceScreen()){if(onlineSeat==coopDraftSeat)pointer(event,x,y,finger);return;}
 if(coopActive&&screen==Screen::Counter){pointer(event,x,y,finger);return;}
 if(onlineSeat==1&&screen!=Screen::Play&&screen!=Screen::Duel&&screen!=Screen::CheckerBattle)return;
 const auto before=screen;
 const vec2 authoritative=stick;
 const vec2 previous=roomLocalTouch;
 stick=roomLocalTouch;
 pointer(event,x,y,finger);
 roomLocalTouch=stick;
 stick=authoritative;
 if(before!=screen||event==4)return;
 if((screen==Screen::Play||screen==Screen::Duel)&&roomLocalTouch!=previous){
  int quantizedX=int(std::round(roomLocalTouch.x*100.f));
  int quantizedY=int(std::round(roomLocalTouch.y*100.f));
  if(screen==Screen::Duel)sendRoomInput(6,quantizedX,quantizedY);
  else sendRoomInput(onlineSeat==0?3:5,quantizedX,quantizedY);
 }
}
