#pragma once

static bool debugConsoleOpen=false,sandboxChordHeld=false;
static unsigned sandboxChordLength=0,debugInputLength=0;
static char debugInput[32]{};
static const char* debugStatus="TRAILER  /  3 BOSS TAKES";
static constexpr int trailerTakeCount=3;
static constexpr float trailerTakeDuration=8.f;
static float trailerCountdown=0,trailerRemaining=0;

static void cancelSandboxChord(){sandboxChordHeld=false;sandboxChordLength=0;}

static void prepareTrailerTake(){
 start(Hammer,717);
 court.vitality=3;
 g.hp=float(court.maxHP());
 for(auto& unit:units)unit={};
 resetEnemyDoors();
 spawn=trailerTakeDuration+1;
 const auto& arena=dungeon.roomWith(Dungeon::Role::Arena);
 const float x=Dungeon::center(arena.center.x),z=Dungeon::center(arena.center.z);
 g.x=x;g.z=z+Dungeon::tile;
 dungeon.updateFlow(g.x,g.z);
 court.seals=court.quota();
 summonKing();
 auto& king=units[kingSlot];
 king.x=x+.70f*Dungeon::tile;king.z=z-Dungeon::tile;
 king.hp=king.maxHp=court.kingHealth=32;
 resetBursts();
 markBoard(king);
 court.warning=.66f;
 rig.reset();resetHit();
 runIris=false;flashAge=10;landWait=saveClock=bossIntro=0;
 pickedPulse=castleReadyPulse=hpPulse=xpPulse=sealPulse=0;
 dodgeLesson={};upgradeFit={};
 trailerCountdown=3.f;trailerRemaining=trailerTakeDuration;
 show(Screen::Play);
}

static void finishTrailer(const char* status){
 trailerTake=0;trailerCountdown=trailerRemaining=0;
 leaveSandbox();
 debugStatus=status;debugConsoleOpen=true;renderRequested=true;
}

static bool tickTrailer(float dt){
 if(!trailerTake)return false;
 if(trailerCountdown>0){
  trailerCountdown=std::max(0.f,trailerCountdown-dt);
  if(trailerCountdown<=.0001f){
   trailerCountdown=0;
   if(sound)playClip(Shutter,.58f);
  }
  return true;
 }
 trailerRemaining-=dt;
 if(trailerRemaining>.0001f)return false;
 if(trailerTake==trailerTakeCount)finishTrailer("3 TAKES COMPLETE");
 else{++trailerTake;prepareTrailerTake();}
 return true;
}

static void runDebugCommand(){
 if(std::strcmp(debugInput,"trailer")!=0){
  if(debugInputLength)debugStatus="UNKNOWN COMMAND  /  TRY TRAILER";
  return;
 }
 if(onlineMatch()||coopActive||competitive(screen)||irisDuration>0||brassPartyAge>=0){
  debugStatus="TRAILER REQUIRES SOLO PLAY";
  return;
 }
 if(!sandboxRun){checkpoint(true);if(saveError){debugStatus="COULD NOT SAVE CURRENT RUN";return;}}
 audioWake();
 sandboxRun=true;sandboxInvincible=false;
 trailerTake=1;debugConsoleOpen=false;
 prepareTrailerTake();
}

static bool sandboxChordKey(char letter,bool down,bool repeat){
 if(letter=='`'){
  if(!repeat){
   cancelSandboxChord();
   if(sandboxShortcut){
    if(down&&!onlineMatch()&&!coopActive&&!competitive(screen)&&screen!=Screen::Rooms){
     debugConsoleOpen=!debugConsoleOpen;
     clearInput();
    }
   }else sandboxChordHeld=down&&screen==Screen::Title;
  }
  return true;
 }
 if(debugConsoleOpen){
  if(!down)return true;
  if(letter==27){debugConsoleOpen=false;clearInput();return true;}
  if(letter=='\r'&&!repeat){
   runDebugCommand();
   debugInput[0]=0;debugInputLength=0;
  }else if(letter=='\b'&&debugInputLength){
   debugInput[--debugInputLength]=0;
  }else if(((letter>='a'&&letter<='z')||letter==' ')&&debugInputLength+1<sizeof(debugInput)){
   debugInput[debugInputLength++]=letter;
   debugInput[debugInputLength]=0;
  }
  renderRequested=true;
  return true;
 }
 if(!sandboxChordHeld||screen!=Screen::Title)return false;
 if(down&&!repeat){
  constexpr char code[]="papaj";
  sandboxChordLength=letter==code[sandboxChordLength]?sandboxChordLength+1:unsigned(letter==code[0]);
  if(sandboxChordLength==sizeof(code)-1){
   sandboxShortcut=true;cancelSandboxChord();focused=titleSandbox;renderRequested=true;
   if(sound)playClip(DraftLockCue,.56f);
  }
 }
 return true;
}
