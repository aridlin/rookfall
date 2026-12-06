#pragma once

static void roomStateChanged(int status,int code){
 if(status<RoomIdle||status>RoomEnded)return;
 if(onlineMatch()&&status>=RoomMissing){
  onlineSeat=-1;applyingOnlineFrame=false;coopActive=false;
  starting=onlineOldStarter;selectedDifficulty=onlineOldDifficulty;spoolUnlocked=onlineOldSpool;
  enterRoomMenu();
 }
 roomStatus=static_cast<RoomStatus>(status);roomCode=code;
 if(roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting)focused=4;
 else if(!enteringCode)focused=0;
 renderRequested=true;
}
static void startRoomGame(int seat,int mode,unsigned seed){
 if((seat!=0&&seat!=1)||mode<0||mode>2||screen!=Screen::Rooms)return;
 onlineOldStarter=starting;onlineOldDifficulty=selectedDifficulty;onlineOldSpool=spoolUnlocked;
 starting=Hammer;selectedDifficulty=0;spoolUnlocked=false;
 onlineSeat=seat;onlineSeed=seed;roomStatus=RoomIdle;
 coopActive=mode==0;
 if(mode==0)beginRun();else if(mode==1)startDuel();else startCheckerBattle();
}
static void applyRoomAction(int seat,int operation,int code,int value){
 if(!onlineMatch()||(seat!=0&&seat!=1))return;
 applyingOnlineFrame=true;
 if(operation==1&&code>=0&&code<=22&&value>=0&&value<=3){
  if(seat==0&&code!=9&&code!=10)inputKey(code,value&1,value&2);
  if(seat==1&&code>=13&&code<=22&&code!=18&&code!=21&&pairedControls())inputKey(code,value&1,value&2);
 }else if(operation==2){
  if(seat==0&&code>=0&&code<184)invoke(code);
  if(seat==1&&screen==Screen::CheckerBattle&&(code>=14&&code<18||code>=142&&code<184))invoke(code);
 }else if(operation==3&&seat==0){
  stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==5&&seat==1&&coopActive){
  partnerStick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
 }else if(operation==6&&screen==Screen::Duel){
  matchInputs[seat].stick={std::clamp(code,-100,100)/100.f,std::clamp(value,-100,100)/100.f};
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
static void platformGameKey(int k,int down,int repeat){
 if(!onlineMatch()){inputKey(k,down,repeat);return;}
 if(k==5&&down&&!repeat&&(onlineSeat==1||competitive(screen))){closeRoom();return;}
 if(k==9){inputKey(k,down,repeat);return;}
 if(k==10)return;
 if(onlineSeat==1){
  if(k<4)k+=13;
  else if(k==4)k=17;
  else if(k==18)k=19;
  else if(k==12)k=20;
  else if(k==21)k=22;
  else return;
 }
 sendRoomInput(1,k,down|(repeat<<1));
}
static void platformPointer(int event,float x,float y,int finger){
 vec2 previous=stick;
 pointer(event,x,y,finger);
 if(onlineMatch()&&(screen==Screen::Play||screen==Screen::Duel)&&event!=4){
  int quantizedX=int(std::round(stick.x*100.f));
  int quantizedY=int(std::round(stick.y*100.f));
  if(screen==Screen::Duel)sendRoomInput(6,quantizedX,quantizedY);
  else sendRoomInput(onlineSeat==0?3:5,quantizedX,quantizedY);
  if(onlineSeat==0)stick=previous;
 }
}
