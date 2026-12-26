#pragma once
#include <deque>

using RoomAction=std::array<int,4>;
#include "room_prediction.hpp"
static std::deque<std::vector<RoomAction>> roomReplay;
static std::vector<RoomAction> roomFrameActions;
static float roomReplayClock=0;
static bool roomSecondTick=false;
static void resetRoomPresentation(){
 resetRoomMotion();
 roomReplay.clear();roomFrameActions.clear();roomReplayClock=0;roomSecondTick=false;
 roomPartnerVisualReady=false;roomLocalTouch={};roomLocalDirections={};bombDashTap={};
 roomDraftDeferred=false;displayedDraftRevision=-1;roomDraftAge=0;
 roomSettingsView=Screen::Play;roomSettingsFocus=0;roomSettingsList=-1;roomSettingsTab=0;
}

static void roomStateChanged(int status,int code){
 if(status<RoomIdle||status>RoomClosed)return;
 roomReconnecting=false;
 if(onlineMatch()&&status>=RoomMissing){
  onlineSeat=-1;applyingOnlineFrame=false;coopActive=networkCoop=false;resetRoomPresentation();
  starting=onlineOldStarter;selectedDifficulty=onlineOldDifficulty;spoolUnlocked=onlineOldSpool;
  enterRoomMenu();
 }
 if(status!=RoomLobby)lobbyConfirmed=false;
 else if(roomStatus!=RoomLobby){
  // The host can still be looking at the invitee's profile when they join.
  // Bring the ready controls into view, without confirming on either player's behalf.
  if(screen==Screen::Social&&socialParent==Screen::Rooms)show(Screen::Rooms,6);
  focused=6;lobbyStarter=starting;lobbyConfirmed=false;enteringCode=false;
 }
 roomStatus=static_cast<RoomStatus>(status);roomCode=code;
 if(roomStatus==RoomTaken){
  enteringCode=editingHostCode=true;joinDigits=joinCode=0;focused=roomKeypad[0];
 }else if(roomStatus==RoomLobby){
  if(focused!=4&&focused!=6&&!(focused==7&&!lobbyConfirmed&&lobbyMode==0))focused=6;
 }else if(roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting)focused=4;
 else if(!enteringCode)focused=0;
 renderRequested=true;
}
static void startRoomGame(int seat,int mode,unsigned seed){
 if((seat!=0&&seat!=1)||mode<0||mode>5||
    (screen!=Screen::Rooms&&!(screen==Screen::Social&&socialParent==Screen::Rooms)))return;
 const int chosen=roomStatus==RoomLobby?lobbyStarter:starting;
 onlineOldStarter=starting;onlineOldDifficulty=selectedDifficulty;onlineOldSpool=spoolUnlocked;
 starting=Hammer;selectedDifficulty=0;spoolUnlocked=false;
 lobbyConfirmed=false;onlineSeat=seat;onlineSeed=seed;roomStatus=RoomIdle;
 onlineDumbassMode=mode>=3;mode%=3;resetRoomPresentation();
 networkCoop=coopActive=mode==0;onlineDrafts={};onlineRoyalPicked=roomLoadouts=0;
 if(mode==0){
  coopSkins={0,1};beginRun();
  // Online rooms use the five core roles.
  sendRoomInput(7,equippedRook(),int(roomRole()));
  sendRoomInput(10,profile.stock,chosen+weaponKinds*profile.kit);
 }else if(mode==1)startDuel();else startCheckerBattle();
}
struct RoomWorkshop {int stock=0,kit=0,weapon=Hammer;};
static std::array<RoomWorkshop,2> roomWorkshop{};
static void equipRoomWorkshop(int seat){
 const auto& loadout=roomWorkshop[seat];
 GuestFighter fighter(seat==1);
 spoolUnlocked=(loadout.stock&(1<<YoYoStock))!=0;
 const int weapon=loadout.weapon==SpoolSlot&&!spoolUnlocked?Hammer:loadout.weapon;
 g.weapon=weapon;
 g.levels[Hammer]=g.levels[Chair]=g.levels[Cards]=0;
 if(weapon<3)g.levels[weapon]=1;
 else ranks[weaponUpgradeIds[weapon]]=1;
 applyStartingStock(loadout.stock,loadout.kit);
}
static void restoreRoomWorkshop(){
 if(!networkCoop||!roomLoadoutReady())return;
 equipRoomWorkshop(0);equipRoomWorkshop(1);
 onlineDrafts[0].pending=onlineDrafts[1].pending=false;
}
static void applyRoomWorkshop(int seat,int stock,int packed){
 if(!networkCoop||(roomLoadouts&(1u<<seat))||stock<0||stock>=(1<<StockCount)||packed<0)return;
 int kit=packed/weaponKinds;
 if(!isKit(kit)||!(stock&(1<<kit)))kit=0;
 roomWorkshop[seat]={stock,kit,packed%weaponKinds};
 if(balance::active&&seat==onlineSeat){balance::workshop=stock;balance::kit=kit;balance::starter=roomWorkshop[seat].weapon;}
 equipRoomWorkshop(seat);
 roomLoadouts|=1u<<seat;worldUploadNeeded=true;
}
static void applyRoomAction(int seat,int operation,int code,int value){
 if(!onlineMatch()||(seat!=0&&seat!=1))return;
 applyingOnlineFrame=true;
 // Raw keys queued in Play must never navigate or select the local Crown hand.
 if(operation==1&&screen!=Screen::Promotion&&code>=0&&code<=22&&value>=0&&value<=3){
  if(seat==0&&code!=9&&code!=10)inputKey(code,value&1,value&2);
  if(seat==1&&code>=13&&code<=22&&code!=18&&code!=21&&pairedControls())inputKey(code,value&1,value&2);
 }else if(operation==2){
  if(screen==Screen::Evolution){
   const int choice=code-evolutionAction-2*evolutionSlot;
   if(seat==evolutionSeat&&(choice==0||choice==1))selectForm(1+choice);
  }else if(code==78&&screen==Screen::Play){
   danceTime[seat]=0;worldUploadNeeded=renderRequested=true;refreshSoundtrack();
  }else if(code==77&&screen==Screen::Play){
   if(seat==1&&coopActive){GuestFighter fighter;invoke(tauntAction,true);}
   else if(seat==0)invoke(tauntAction,true);
  }else if(coopChoiceScreen()){
   chooseOnlineRoyal(seat,code);
  }else if(coopActive&&screen==Screen::Counter&&code>=counterBuyAction&&code<counterBuyAction+counterDisplayCount){
   int choice=code-counterBuyAction;buyCoopCounterItem(seat,choice%counterStockSize,choice/counterStockSize);
  }else if(coopActive&&screen==Screen::Play&&seat==1&&((code>=2&&code<=4)||code==chestAction||code==curseAction||code==overtimeAction||code==75||code==tauntAction)&&guestRook.hp>0){
   GuestFighter fighter;invoke(code,code==tauntAction&&value==1);
  }else if(seat==0&&code>=0&&code<184)invoke(code,code==tauntAction&&value==1);
  if(seat==1&&screen==Screen::CheckerBattle&&(code>=14&&code<18||code>=142&&code<184))invoke(code);
 }else if(operation==3&&seat==0){
  stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==5&&seat==1&&coopActive){
  partnerStick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==6&&screen==Screen::Duel){
  matchInputs[seat].stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==8){
  applyRoomMovement(seat,code,value);
 }else if(operation==11&&networkCoop){
  applyTrade(seat,code,value);
 }else if(operation==10){
  applyRoomWorkshop(seat,code,value);
 }else if(operation==9){
  chooseOnlineDraft(seat,code,value);
 }else if(operation==7&&coopActive&&code>=0&&code<rookStyleCount&&value>=0&&value<coreRoleCount){
  roles[seat]=PieceRole(value);coopSkins[seat]=code;worldUploadNeeded=true;
 }else if(operation==4){
  roomMoveInbox[seat].clear();
  auto& receiver=matchInputs[seat];receiver={};
  if(seat==0){std::fill(keys,keys+4,false);stick={};dragging=false;keyPress=-1;}
  else{std::fill(partnerKeys,partnerKeys+4,false);partnerMove=partnerStick={};partnerDash=false;}
 }
 applyingOnlineFrame=false;
}
static void tickRoomGame(){
 if(!onlineMatch())return;
 if(roomLoadoutReady()){applyingOnlineFrame=true;tickFrame(roomStep);applyingOnlineFrame=false;}
 finishRoomMotionTick();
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
}
static void updateRoomView(float elapsed){
 const float dt=std::clamp(elapsed,0.f,.10f);
 if(networkCoop&&roomDraftPending()){
  const int current=onlineDrafts[onlineSeat].revision;
  if(displayedDraftRevision!=current){
   displayedDraftRevision=current;roomDraftDeferred=false;roomDraftAge=0;
   roomLocalDirections={};roomLocalTouch={};localCastlePress=false;touchBombWindow=touchTauntWait=0;bombDashTap={};
   selectBanish=false;focused=0;
   if(!roomSettingsOpen())pointerPress=keyPress=-1;
  }
  if(roomDraftVisible()&&!roomSettingsOpen()){
   draftSounds(roomDraftAge,dt,false,onlineSeat==1?guestBuild.offers:offers);
   roomDraftAge+=dt;
  }
 }
 if(networkCoop&&screen==Screen::Play&&!roomDraftVisible()&&!roomSettingsOpen()){
  bombDashTap.advance(dt);
  tickTouchActions(dt);
 }else{bombDashTap={};touchBombWindow=touchTauntWait=0;}
 updateRemoteRook(dt);
 updateLocalMovement(dt);
 if(networkCoop&&screen==Screen::Play){
  const unsigned previous=rig.footfalls();
  rig.step(std::max(.0001f,dt),accessibilityMode);
  rig.pullLook(dt,float(fw)/fh,mouseLook?mouseAim:vec2(0));
  if(sound&&rig.footfalls()!=previous)playClip(rig.footfalls()%2?CeilingTing:CeilingTingAlt,.09f);
  worldUploadNeeded=true;
 }
}
static void roomFocusLost(){
 if(danceLatched||danceTime[onlineSeat==1?1:0]>0)stopHeldDance();
 finishSliderDrag();tauntKeyAge=tauntPointerAge=-1;lastTauntTap={};
 padTravel={};roomLocalDirections={};roomLocalTouch={};localCastlePress=false;touchBombWindow=touchTauntWait=0;bombDashTap={};dragging=false;pointerPress=-1;mouseAim={};
 if(onlineMatch())sendRoomInput(4,0,0);
}
static void toggleRoomSettings(){
 if(!onlineMatch())return;
 if(roomSettingsOpen()){roomSettingsView=Screen::Play;refreshSoundtrack();}
 else{
  roomSettingsView=Screen::Settings;roomSettingsTab=settingsTab;
  roomSettingsFocus=firstSetting();roomSettingsList=-1;
  roomFocusLost();
  if(sound)playClip(MenuOpenCue,.55f);
 }
 hovered=pointerPress=keyPress=-1;renderRequested=true;
}
struct RoomDraftControls {
 int previousSeat=coopDraftSeat;
 RoomDraftControls(){roomDraftControl=true;screen=Screen::Upgrade;coopDraftSeat=onlineSeat;}
 ~RoomDraftControls(){roomDraftControl=false;screen=Screen::Play;coopDraftSeat=previousSeat;}
};
static void platformGameKey(int k,int down,int repeat){
 if(k==counterNextFloorKey&&screen!=Screen::Counter)return;
 if(k==25&&onlineMatch()){
  if(down&&!repeat&&networkCoop&&screen==Screen::Play&&!roomDraftVisible()&&!roomSettingsOpen()){
   bombDashTap={};requestRoomCastle();
  }
  return;
 }
 if(!onlineMatch()){inputKey(k,down,repeat);return;}
 if(k==5&&down&&!repeat){toggleRoomSettings();return;}
 if(roomSettingsOpen()){
  RoomSettingsScope settings;
  inputKey(k,down,repeat);return;
 }
 if(networkCoop&&screen==Screen::Play){
  if(roomDraftVisible()){
   if(k==12&&down&&!repeat){roomDraftDeferred=true;selectBanish=false;renderRequested=true;return;}
   RoomDraftControls draftControls;
   inputKey(k,down,repeat);return;
  }
  if(roomDraftPending()&&k==12&&down&&!repeat){roomDraftDeferred=false;renderRequested=true;return;}
  if(k<4){roomLocalDirections[k]=down;return;}
  if(k==4){
   if(down&&!repeat){
    bool ready=onlineSeat==1?guestBuild.ranks[Bomb]&&guestBuild.bomb.cooldown<=0:ranks[Bomb]&&bomb.cooldown<=0;
    const auto action=bombDashTap.press(ready&&!hopQueueOpen(onlineSeat==1));
    if(action==DashTap::Throw)invoke(75);
    else if(action==DashTap::Dash)requestRoomCastle();
   }
   return;
  }
  if(k==18){if(down&&!repeat){bombDashTap={};invoke(75);}return;}
  if(k==tauntKey){tauntKeyInput(down,repeat);return;}
 }
 if(screen==Screen::Evolution){if(onlineSeat==evolutionSeat)inputKey(k,down,repeat);return;}
 if(coopChoiceScreen()&&k!=5&&k!=9){
  if(onlineRoyalReady())inputKey(k,down,repeat);
  return;
 }

 if(k==9){inputKey(k,down,repeat);return;}
 if(k==10)return;
 if(coopActive&&screen==Screen::Counter&&k!=5){
  inputKey(k,down,repeat);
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
    sendRoomInput(2,nearTrial()?2:nearChest()?chestAction:nearDiscovery()>=0?4:nearContract()?curseAction:nearOvertime()?overtimeAction:3,0);
   }
   return;
  }
  else if(k==12)k=20;
  else if(k==21)k=22;
  else return;
 }
 // Menu navigation, map and taunt bindings are local. Unknown key IDs
 // invalidate the entire frame on the relay, disconnecting both seats.
 if(!repeat&&k>=0&&k<=22)sendRoomInput(1,k,down);
}
static void platformPointer(int event,float x,float y,int finger){
 if(!onlineMatch()){pointer(event,x,y,finger);return;}
 if(roomSettingsOpen()){
  RoomSettingsScope settings;
  pointer(event,x,y,finger);return;
 }
 if(roomDraftVisible()){
  RoomDraftControls draftControls;
  pointer(event,x,y,finger);return;
 }
 if(screen==Screen::Evolution){if(onlineSeat==evolutionSeat)pointer(event,x,y,finger);return;}
 if(coopChoiceScreen()){if(onlineRoyalReady())pointer(event,x,y,finger);return;}
 if(coopActive&&screen==Screen::Counter){pointer(event,x,y,finger);return;}
 if(onlineSeat==1&&screen!=Screen::Play&&screen!=Screen::Duel&&screen!=Screen::CheckerBattle)return;
 const auto before=screen;
 const vec2 authoritative=stick;
 const vec2 previous=roomLocalTouch;
 stick=roomLocalTouch;
 pointer(event,x,y,finger);
 roomLocalTouch=stick;
 stick=authoritative;
 if(before!=screen||event>=4)return;
 if((screen==Screen::Play||screen==Screen::Duel)&&roomLocalTouch!=previous){
  int quantizedX=int(std::round(roomLocalTouch.x*100.f));
  int quantizedY=int(std::round(roomLocalTouch.y*100.f));
  if(screen==Screen::Duel)sendRoomInput(6,quantizedX,quantizedY);
  else if(!networkCoop)sendRoomInput(onlineSeat==0?3:5,quantizedX,quantizedY);
 }
}
