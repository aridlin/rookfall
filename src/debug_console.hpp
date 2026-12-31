#pragma once

static bool debugConsoleOpen=false,sandboxChordHeld=false;
static unsigned sandboxChordLength=0,debugInputLength=0;
static char debugInput[32]{};
static const char* debugStatus="TYPE HELP FOR COMMANDS";
static int debugHelp=0;
static constexpr const char* debugHelpPages[][3]={
 {"SANDBOX   HEAL   GOD   ZLOTY   EXIT", "HELP RUN / HELP SCENES / HELP TACTICS", "AURELIA    UNLOCKS DEFEAT    UNLOCKS WIN"},
 {"FLOOR <1-10>   MINT   HURT <1-20>", "ENEMY <NAME>   /   HELP ENEMIES", "GIVE <WEAPON>   SPAWN   CLEAR   REFILL"},
 {"TRAILER <SHOT>   KWIETEK   PAPAJ", "BOSS   NEXT   DRAFT   SEALS   SURF", "AURELIA    UNLOCKS DEFEAT    UNLOCKS WIN"},
 {"ENEMY PAWN   /   ENEMY BISHOP", "ENEMY SENTRY   /   ENEMY HOPPER", "ENEMY SWEEPER   /   MORTAR   /   BELLMAN"},
 {"BLACK   /   RECORDING   /   REWIND","BLACKOUT   /   LOCKDOWN   /   FLOOD","CIVIL WAR   /   CAMERA FAILURE"},
 {"FORMATION   /   CASCADE","CONVOY   /   ARMOUR","EXIT   /   RETURN TO MENU"}
};
static constexpr int trailerTakeCount=3;
static constexpr float trailerTakeDuration=8.f;
static float trailerCountdown=0,trailerRemaining=0;
enum class TrailerScene { Opener, Selfie, Hammer, Capture, Draft, Corridor, Arbiter, Checker, Standoff, Impact, Relics, Coop };
struct TrailerShot {const char* command;const char* title;TrailerScene scene;};
static constexpr TrailerShot trailerShots[]={
 {"opener","IRON KING OPENER",TrailerScene::Opener},
 {"selfie","STICK CAM",TrailerScene::Selfie},
 {"hammer","CO-OP HAMMER",TrailerScene::Hammer},
 {"capture","FIRST CAPTURE",TrailerScene::Capture},
 {"draft","UPGRADE DRAFT",TrailerScene::Draft},
 {"corridor","CARDS IN THE CORRIDOR",TrailerScene::Corridor},
 {"arbiter","ARBITER BOARD",TrailerScene::Arbiter},
 {"checker","CHECKER THROW",TrailerScene::Checker},
 {"standoff","IRON KING STANDOFF",TrailerScene::Standoff},
 {"impact","HAMMER IMPACT",TrailerScene::Impact},
 {"relics","ROYAL RELICS",TrailerScene::Relics},
 {"coop","DUNGEON CO-OP",TrailerScene::Coop},
};
static int trailerShot=0,trailerLastShot=0;
static constexpr int trailerShotCount=int(std::size(trailerShots));

static void cancelSandboxChord(){sandboxChordHeld=false;sandboxChordLength=0;}

static vec2 trailerCorridor(vec2 fallback){
 for(int z=3;z<Dungeon::side-2;++z)for(int x=1;x<Dungeon::side-1;++x){
  if(!dungeon.open(x,z)||!dungeon.open(x,z-1)||!dungeon.open(x,z-2))continue;
  if(dungeon.open(x-1,z)&&dungeon.open(x+1,z))continue;
  return {Dungeon::center(x),Dungeon::center(z)};
 }
 return fallback;
}
static void trailerPlaceUnit(int slot,int kind,vec2 at,int hp){
 if(!dungeon.fits(at.x,at.y,.29f))return;
 auto& unit=units[slot];
 unit={};unit.kind=kind;unit.hp=unit.maxHp=float(hp);
 unit.x=at.x;unit.z=at.y;unit.heading=0;unit.wait=.65f;
}
static void trailerPlaceKing(vec2 position){
 court.seals=court.quota();
 summonKing();
 auto& king=units[kingSlot];
 king.x=position.x;king.z=position.y;
 king.hp=king.maxHp=court.kingHealth=32;
 resetBursts();
}
static void prepareTrailerTake(){
 const auto scene=trailerShots[trailerShot].scene;
 const bool partners=scene==TrailerScene::Hammer||scene==TrailerScene::Coop;
 const bool puzzle=scene==TrailerScene::Arbiter||scene==TrailerScene::Checker;
 coopActive=partners;networkCoop=false;
 const int weapon=scene==TrailerScene::Corridor?Cards:Hammer;
 start(weapon,717);
 if(puzzle){advanceFloor();advanceFloor();}
 court.vitality=3;g.hp=float(court.maxHP());
 for(auto& unit:units)unit={};
 resetEnemyDoors();
 spawn=trailerTakeDuration+1;
 const auto& arena=dungeon.roomWith(Dungeon::Role::Arena);
 const vec2 center(Dungeon::center(arena.center.x),Dungeon::center(arena.center.z));
 vec2 rook=center+vec2(0,Dungeon::tile);
 if(scene==TrailerScene::Corridor)rook=trailerCorridor(rook);
 g.x=rook.x;g.z=rook.y;g.heading=Pi;travelDirection={0,-1};
 dungeon.updateFlow(g.x,g.z);
 if(partners){resetPartnerPosition();guestRook.x=center.x+1.23f;guestRook.z=rook.y-.20f;coopSkins={equippedRook(),1};guestFlow.update();}
 dodgeLesson={};upgradeFit={};
 rig.reset();resetHit();
 runIris=false;flashAge=guestFlashAge=10;landWait=saveClock=bossIntro=0;
 pickedPulse=castleReadyPulse=hpPulse=xpPulse=sealPulse=0;
 irisElapsed=irisDuration=0;irisMidpoint=nullptr;
 trailerCountdown=3.f;trailerRemaining=trailerTakeDuration;
 show(Screen::Play);

 switch(scene){
 case TrailerScene::Opener:
 case TrailerScene::Standoff:
 case TrailerScene::Impact:{
  const bool impact=scene==TrailerScene::Impact;
  const bool close=impact||scene==TrailerScene::Opener;
  const vec2 position=center+vec2(close?.85f:-1.12f,close?-.65f:-1.65f);
  trailerPlaceKing(position);markBoard(units[kingSlot]);court.warning=impact?.92f:close?.60f:.84f;
  if(impact){
   const vec2 aim=glm::normalize(position-rook);
   g.heading=atan2f(aim.x,aim.y);g.dirX=aim.x;g.dirZ=aim.y;g.phase=.06f;g.serial=1;
  }
  break;
 }
 case TrailerScene::Selfie:
  trailerPlaceUnit(0,0,center+vec2(-1.4f,-.5f),2);
  openSelfie();
  break;
 case TrailerScene::Hammer:
  trailerPlaceUnit(0,1,center+vec2(-.61f,-.39f),9);
  trailerPlaceUnit(1,0,center+vec2(.55f,.08f),6);
  guestRook.heading=Pi;
  break;
 case TrailerScene::Capture:
  trailerPlaceUnit(0,0,center+vec2(-.52f,.18f),1);
  trailerPlaceUnit(1,1,center+vec2(1.0f,-.82f),4);
  ranks[Bomb]=1;
  break;
 case TrailerScene::Draft:
  g.xp=g.goal;g.mode=2;
  offers[0]=Aftershock;offers[1]=Cards;offers[2]=Plating;
  show(Screen::Upgrade);
  break;
 case TrailerScene::Corridor:
  ranks[ArcLance]=1;
  trailerPlaceUnit(0,1,rook-vec2(0,2.4f),12);
  trailerPlaceUnit(1,0,rook-vec2(0,1.35f),4);
  break;
 case TrailerScene::Arbiter:
 case TrailerScene::Checker:
  trailerPlaceKing(center+vec2(0,-Dungeon::tile));
  g.mode=6;court.beat=0;
  resetArbiter();checkerThrow={};
  checkerThrow.active=scene==TrailerScene::Checker;
  arbiter.boardAge=.35f;
  show(Screen::Puzzle);
  break;
 case TrailerScene::Relics:
  trailerPlaceKing(center+vec2(0,-Dungeon::tile));
  units[kingSlot].hp=0;court.defeated=true;
  leaveDrop(Loot::Crown,center.x,center.y);drops.back().age=.70f;
  break;
 case TrailerScene::Coop:
  trailerPlaceUnit(0,1,center+vec2(-1.55f,-1.7f),8);
  trailerPlaceUnit(1,3,center+vec2(1.10f,-1.25f),7);
  guestRook.levels[Hammer]=0;guestRook.levels[Cards]=1;guestRook.weapon=Cards;
  break;
 }
}

static bool trailerActionAllowed(int id){
 if(trailerCountdown>0)return false;
 switch(screen){
 case Screen::Play:return id==1||id==75||id==tauntAction;
 case Screen::Selfie:return id==0||id==1;
 case Screen::Puzzle:return id!=arbiterExitButton;
 case Screen::Upgrade:return id>=0&&id<=4;
 case Screen::Promotion:return id>=0&&id<=2;
 default:return false;
 }
}
static void finishTrailer(const char* status){
 trailerTake=0;trailerCountdown=trailerRemaining=0;coopActive=false;
 leaveSandbox();
 debugStatus=status;debugConsoleOpen=true;renderRequested=true;
}

static bool tickTrailer(float dt){
 if(!trailerTake)return false;
 renderRequested=true;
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
 if(trailerTake<trailerTakeCount){++trailerTake;prepareTrailerTake();}
 else if(trailerShot<trailerLastShot){++trailerShot;trailerTake=1;prepareTrailerTake();}
 else finishTrailer("CAPTURE COMPLETE");
 return true;
}

static void runTrailerCommand(){
 int first=0,last=trailerShotCount-1;
 if(std::strcmp(debugInput,"trailer")!=0){
  int shot=-1;
  if(std::strncmp(debugInput,"trailer ",8)==0){
   for(int i=0;i<trailerShotCount;++i)
    if(std::strcmp(debugInput+8,trailerShots[i].command)==0)shot=i;
  }
  if(shot<0){
   if(debugInputLength)debugStatus="UNKNOWN SHOT / TRY TRAILER";
   return;
  }
  first=last=shot;
 }
 if(onlineMatch()||(!trailerTake&&coopActive)||competitive(screen)||irisDuration>0||brassPartyAge>=0){
  debugStatus="TRAILER REQUIRES SOLO PLAY";
  return;
 }
 if(!sandboxRun){checkpoint(true);if(saveError){debugStatus="COULD NOT SAVE CURRENT RUN";return;}}
 balance::close("suspend");
 audioWake();
 sandboxRun=true;sandboxInvincible=false;
 trailerTake=1;trailerShot=first;trailerLastShot=last;debugConsoleOpen=false;
 prepareTrailerTake();
}

static int debugNumber(std::string_view input,int maximum){
 int value=0;
 for(char letter:input){
  if(letter<'0'||letter>'9')return 0;
  value=value*10+letter-'0';
  if(value>maximum)return 0;
 }
 return value;
}
static bool debugSpawnPiece(int kind){
 int slot=0;
 while(slot<kingSlot&&(units[slot].hp>0||units[slot].dead>0))++slot;
 if(slot==kingSlot)return false;
 const vec2 at(g.x,g.z);
 const vec2 away[]={{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1}};
 for(float distance:{1.85f,1.25f,1.f})for(vec2 direction:away){
  const vec2 target=at+direction*distance;
  if(!dungeon.fits(target.x,target.y,.34f)||!dungeon.clear(at.x,at.y,target.x,target.y,.12f))continue;
  if(std::any_of(units,units+N,[&](const Unit& unit){
   return unit.hp>0&&glm::distance(vec2(unit.x,unit.z),target)<.69f;
  }))continue;
  Unit example{};
  example.kind=kind;
  trailerPlaceUnit(slot,kind,target,pieceHealth(example,court.floor,g.clock,runDifficulty));
  return units[slot].hp>0;
 }
 return false;
}
static void runDebugCommand(){
 debugHelp=0;

 std::string_view command(debugInput);
 while(!command.empty()&&command.front()==' ')command.remove_prefix(1);
 while(!command.empty()&&command.back()==' ')command.remove_suffix(1);
 if(command=="aurelia"||command=="floor 30"){
  if(trailerTake||irisDuration>0||brassPartyAge>=0||onlineMatch()||coopActive||
     (screen!=Screen::Title&&screen!=Screen::Play&&screen!=Screen::Paused)){
   debugStatus="USE AURELIA IN SOLO PLAY OR AT TITLE";return;
  }
  debugConsoleOpen=false;debugStatus="TYPE HELP FOR COMMANDS";
  blackSun::begin(true);return;
 }
 if(command.empty())return;
 if(command=="help tactics"){debugHelp=6;debugStatus="TACTICS / SOLO PREVIEWS";return;}
 if(command=="help night"){debugHelp=5;debugStatus="NIGHT SHIFT / SOLO PREVIEWS";return;}
 if(command=="help enemies"){debugHelp=4;debugStatus="SPAWN A PIECE IN SANDBOX";return;}
 if(command=="help"||command=="help run"||command=="help scenes"){
  debugHelp=command=="help run"?2:command=="help scenes"?3:1;
  debugStatus=debugHelp==2?"SANDBOX COMMANDS":debugHelp==3?"SCENE AND TRAILER COMMANDS":"COMMANDS";
  return;
 }
 if(command=="unlocks"||command=="unlocks defeat"||command=="unlocks win"){
  if(screen!=Screen::Title||onlineMatch()||coopActive||trailerTake||irisDuration>0||brassPartyAge>=0){
   debugStatus="OPEN UNLOCKS FROM THE MAIN MENU";return;
  }
  debugConsoleOpen=false;
  previewUnlockReview(command=="unlocks win");
  debugStatus="UNLOCK PREVIEW COMPLETE";
  return;
 }
 if(command=="trailer"||command.substr(0,8)=="trailer "){runTrailerCommand();return;}
 constexpr std::string_view events[]={"blackout","lockdown","civil war","flood","camera failure"};
 const auto event=std::find(std::begin(events),std::end(events),command);
 const bool evolutionPreview=command=="evolve"||(command.size()==8&&command.substr(0,7)=="evolve "&&command[7]>='1'&&command[7]<='7');
 const bool fieldDemo=command=="formation"||command=="cascade"||command=="convoy"||command=="armour";
 if(fieldDemo||event!=std::end(events)||evolutionPreview||command=="mains"||command=="black"||command=="recording"||command=="rewind"){
  if(screen!=Screen::Title||onlineMatch()||coopActive||trailerTake||irisDuration>0||brassPartyAge>=0){
   debugStatus="START THIS PREVIEW FROM THE MAIN MENU";return;
  }
  debugConsoleOpen=false;audioWake();
  // Sandbox scenes use the campaign simulation, never the active checkpoint.
  sandboxRun=true;sandboxInvincible=false;beginRun();
  runIris=false;bossIntro=0;
  if(fieldDemo){
   fieldPreview=true;
   court.seed=417;court.floor=(command=="convoy"||command=="armour")?convoyFloor-1:1;
   advanceFloor(command=="cascade"?Route::Foundry:Route::Regular);
   g.clock=36;
   resetEnemyDoors();court.arrival=0;spawn=10;g.phase=.5f;
   auto place=[](int i,int kind,vec2 p){
    auto& u=units[i];u={};u.kind=kind;u.x=p.x;u.z=p.y;
    u.hp=u.maxHp=pieceHealth(u,court.floor,g.clock,runDifficulty);
    u.wait=.71f;if(kind==1)u.phase=-1;
   };
   if(command=="formation"){
    g.z=1.40f;
    place(0,1,{1.27f,-2.1f});place(1,0,{.92f,-1.13f});
    place(2,2,{-2.82f,.42f});place(3,3,{2.62f,-.21f});
    planScreens();
   }else if(command=="cascade"){
    for(auto& bay:wallFixtures()){
     if(bay.score==-1000||absf(bay.inward.x)<.9f||bay.widthScale<1)continue;
     vec2 start=bay.center+bay.inward*3.56f+vec2(0,.35f);
     vec2 target=bay.center+bay.inward*1.20f;
     if(!dungeon.clear(start.x,start.y,target.x,target.y,.33f))continue;
     g.x=start.x;g.z=start.y;
     place(0,2,target);
     place(1,0,bay.center+bay.inward*.68f+vec2(0,.88f));
     place(2,1,bay.center+bay.inward*.66f-vec2(0,.92f));
     cool[Hammer]=1.15f;
     for(int slot=0;slot<3;slot++)units[slot].stun=1.6f;
     break;
    }
    setSandboxRank(Hammer,1);
   }else if(command=="armour"){
    resolveConvoy(false);for(auto& u:units)u={};
    summonKing();units[kingSlot].x=.6f;units[kingSlot].z=-2.83f;
   }else{
    field.travelled=convoyRoad().crossing-5.8f;g.z=1.15f;
    for(int i=0;i<5;i++){auto at=crewStation(i);units[i].x=at.x;units[i].z=at.y;}
    setSandboxRank(weaponUpgradeIds[starting],3);
   }
  }else if(event!=std::end(events)){
   night.event=Disturbance(1+(event-std::begin(events)));night.age=1.6f;
  }else if(evolutionPreview){
   int slot=command.size()==8?command[7]-'1':0;
   setSandboxRank(weaponUpgradeIds[slot],1);
   mastery.kills[slot]=evolutions[slot].quota;court.arrival=0;
   offerEvolution();
  }else if(command=="mains"){
   night.campaign=1;advanceFloor(Route::Foundry);night.campaign=0;
   for(auto& site:landmarks)if(site.kind==FoundrySwitch){
    g.x=site.center.x+.37f;g.z=site.center.y+1.1f;
   }
  }else if(command=="recording"){
   night.tape=profile.black.lost;
   if(!night.tape.floor){
    auto& lost=night.tape;lost.floor=6;lost.role=uint8_t(PieceRole::Knight);
    lost.level=16;lost.skin=1;lost.primary=Cards;
    lost.rank[Cards]=2;lost.rank[Hammer]=1;lost.rank[Boots]=2;lost.rank[SplitDeck]=1;
   }
   night.campaign=1;advanceFloor();night.campaign=0;night.event=Disturbance::Quiet;
   for(auto& site:landmarks)if(site.kind==LostRecording){
    g.x=site.center.x+.45f;g.z=site.center.y+1.12f;
   }
  }else{
   while(!whitePresent()&&court.floor<whiteFloor+2)advanceFloor();
   if(command=="rewind"){
    whiteDeal=WhiteDeal::BorrowedTime;whitePlaced=false;
   }else{
    g.x=whiteCenter.x+.66f;g.z=whiteCenter.y+.42f;
    night.refused=1;speakToBlack();
   }
  }
  dungeon.updateFlow(g.x,g.z);rig.reset();resetHit();
  renderRequested=worldUploadNeeded=true;return;
 }
 if(command=="surf"){
  if(onlineMatch()||coopActive||trailerTake||irisDuration>0||brassPartyAge>=0||
     (screen!=Screen::Title&&screen!=Screen::Play)){
   debugStatus="USE SURF FROM TITLE OR SOLO PLAY";return;
  }
  debugConsoleOpen=false;audioWake();enterSurf();return;
 }
 if(command=="kwietek"||command=="papaj"){
  if(onlineMatch()||coopActive||competitive(screen)||trailerTake||irisDuration>0||brassPartyAge>=0){
   debugStatus="PREVIEW REQUIRES SOLO PLAY / WAIT FOR SCENE END";return;
  }
  if(command=="papaj"){
   debugConsoleOpen=false;
   audioWake();
   startBrassParty();
   return;
  }
  if(!sandboxRun){
   checkpoint(true);
   if(saveError){debugStatus="COULD NOT SAVE CURRENT RUN";return;}
   sandboxRun=true;sandboxInvincible=false;
   beginRun();
  }else if(screen!=Screen::Play)beginRun();
  debt={10,court.floor+1,0};
  startCollection();
  runIris=false;bossIntro=0;
  resetHit();rig.reset();show(Screen::Play);
  audioWake();
  debugConsoleOpen=false;debugStatus="KWIETEK TEST / EXIT TO LEAVE SANDBOX";
  renderRequested=worldUploadNeeded=true;
  return;
 }
 if(command=="sandbox"){
  if(trailerTake||irisDuration>0||brassPartyAge>=0){debugStatus="WAIT UNTIL THE SCENE ENDS";return;}
  if(sandboxRun){debugStatus="SANDBOX IS ALREADY ACTIVE";return;}
  checkpoint(true);
  if(saveError){debugStatus="COULD NOT SAVE CURRENT RUN";return;}
  debugConsoleOpen=false;debugStatus="SANDBOX ACTIVE";
  sandboxRun=true;sandboxInvincible=false;sandboxCategory=sandboxSelection=0;sandboxFeedback=nullptr;
  beginRun();
  return;
 }
 if(command=="exit"&&sandboxRun){
  if(trailerTake)finishTrailer("CAPTURE CANCELED");
  else{leaveSandbox();debugStatus="LEFT SANDBOX";}
  return;
 }
 const bool gear=command.substr(0,5)=="give ",floor=command.substr(0,6)=="floor ",
            enemy=command.substr(0,6)=="enemy ",hurt=command.substr(0,5)=="hurt ";
 const bool cash=command=="zloty"||command=="marks";
 const bool tool=floor||enemy||hurt||cash||command=="mint"||command=="heal"||command=="god"||command=="boss"||command=="next"||
  command=="spawn"||command=="clear"||command=="refill"||command=="draft"||command=="seals";
 if(!gear&&!tool){debugStatus="UNKNOWN COMMAND / TYPE HELP";return;}
 if(!sandboxRun||trailerTake||screen!=Screen::Play||irisDuration>0){
  debugStatus="RUN SANDBOX AND ENTER THE DUNGEON";return;
 }
 if(gear){
  constexpr std::string_view weapon[]={"hammer","chair","cards","spool","rivet","arc","bomb"};
  const auto found=std::find(std::begin(weapon),std::end(weapon),command.substr(5));
  if(found==std::end(weapon)){debugStatus="GIVE HAMMER CHAIR CARDS SPOOL RIVET ARC OR BOMB";return;}
  debugStatus=sandboxGrantUpgrade(weaponUpgradeIds[found-std::begin(weapon)])?"WEAPON GRANTED":"WEAPON AT MAX RANK";
 }else if(floor){
  const int destination=debugNumber(command.substr(6),10);
  if(!destination){debugStatus="USE FLOOR 1 THROUGH FLOOR 10";return;}
  debt={};
  court.floor=destination-1;
  advanceFloor();
  rig.reset();resetHit();refreshSoundtrack();
  debugStatus="MOVED TO FLOOR";
 }else if(enemy){
  constexpr std::pair<std::string_view,int> pieces[]={
   {"pawn",0},{"bishop",1},{"sentry",2},{"hopper",3},
   {"sweeper",SweeperKind},{"mortar",MortarKind},{"bellman",BellKind}
  };
  const auto found=std::find_if(std::begin(pieces),std::end(pieces),
   [name=command.substr(6)](const auto& piece){return piece.first==name;});
  if(found==std::end(pieces)){debugHelp=4;debugStatus="CHOOSE AN ENEMY";return;}
  debugStatus=debugSpawnPiece(found->second)?"PIECE SPAWNED":"NO ROOM FOR ANOTHER PIECE";
 }else if(hurt){
  const int amount=debugNumber(command.substr(5),20);
  if(!amount){debugStatus="USE HURT 1 THROUGH HURT 20";return;}
  if(sandboxInvincible){debugStatus="TURN OFF GOD BEFORE TESTING DAMAGE";return;}
  const float before=g.hp;
  const int blocks=court.blocked;
  g.inv=0;
  hurtRook(g.x,g.z,amount);
  if(sound&&court.blocked!=blocks)playClip(RookGuardCue,.82f);
  if(g.mode==3&&!borrowedTime::rescue()){show(Screen::Over);debugConsoleOpen=false;}
  if(borrowedTime::flash>0){rig.reset();debugConsoleOpen=false;}
  debugStatus=g.hp<before?"DAMAGE APPLIED":"GUARD BLOCKED THE HIT";
 }else if(command=="mint"){
  if(debt.active){debugStatus="THE COLLECTION ROOM HAS NO MINT";return;}
  g.x=mintCenter.x;g.z=mintCenter.y;
  dungeon.updateFlow(g.x,g.z);
  rig.reset();resetHit();
  debugStatus=mint.cleared?"MOVED TO THE SPENT MINT":"MOVED TO BRASS MINT";
 }else if(command=="heal"){
  g.hp=float(court.maxHP());debugStatus="HEALTH RESTORED";
 }else if(command=="god"){
  sandboxInvincible=!sandboxInvincible;
  debugStatus=sandboxInvincible?"INVULNERABILITY ON":"INVULNERABILITY OFF";
 }else if(cash){
  earnMarks(100);debugStatus="ADDED 100 ZŁ";
 }else if(command=="spawn"){
  queueEnemyWave(3);debugStatus="REINFORCEMENTS QUEUED";
 }else if(command=="clear"){
  for(int i=0;i<kingSlot;++i)units[i]={};
  night.echoSlot=0;resetEnemyDoors();debugStatus="ORDINARY PIECES CLEARED";
 }else if(command=="refill"){
  std::fill(std::begin(cool),std::end(cool),0.f);
  castleCooldown=guardTimer=bomb.cooldown=0;debugStatus="COOLDOWNS READY";
 }else if(command=="draft"){
  if(g.level>=levelLimit||!draft()){debugStatus="NO DRAFT AVAILABLE";return;}
  g.xp=std::max(g.xp,g.goal);g.mode=2;show(Screen::Upgrade);
  debugConsoleOpen=false;debugStatus="DRAFT OPENED";
 }else if(command=="seals"){
  if(court.summoned){debugStatus="BOSS ALREADY SUMMONED";return;}
  while(!court.summoned&&court.seals<court.quota())creditSeal();
  debugStatus="SEAL QUOTA FILLED";
 }else if(command=="boss"){
  if(court.summoned){debugStatus="BOSS ALREADY SUMMONED";return;}
  court.seals=court.quota();summonKing();debugStatus="BOSS SUMMONED";
 }else{
  advanceFloor();rig.reset();refreshSoundtrack();debugStatus="FLOOR ADVANCED";
  if(g.mode==counterMode){show(Screen::Counter);}
 }
 renderRequested=worldUploadNeeded=true;
}

static bool sandboxChordKey(char letter,bool down,bool repeat){
 if(blackSunActive)return false;
 if(!debugConsoleOpen&&codeKey(letter,down,repeat))return true;
 if(socialTextKey(letter,down,repeat))return true;
 if(cloudFormKey(letter,down,repeat))return true;
 if(letter=='`'){
  if(!repeat){
   cancelSandboxChord();
   if(sandboxShortcut){
    if(down&&brassPartyAge<0&&!onlineMatch()&&(!coopActive||trailerTake)&&!competitive(screen)&&screen!=Screen::Rooms){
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
  }else if(((letter>='a'&&letter<='z')||(letter>='0'&&letter<='9')||letter==' ')&&debugInputLength+1<sizeof(debugInput)){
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

static constexpr int debugKeyBase=300;
static bool debugTouchInput(int phase,vec2 point){
 static int step=0;
 static vec2 pressAt{};
 static bool pressed=false;
 static float lastGesture=0;
 const vec2 gap=glm::abs(point-titleRookCenter);
 const bool overRook=screen==Screen::Title&&gap.x<titleRookRadius.x&&gap.y<titleRookRadius.y;
 if(phase==6){
  touchBombWindow=touchTauntWait=0;multiTouchTap=true;
  const vec2 firstGap=glm::abs(pressAt-titleRookCenter);
  if(sandboxShortcut&&brassPartyAge<0&&!onlineMatch()&&(!coopActive||trailerTake)&&!competitive(screen)&&screen!=Screen::Rooms){
   debugConsoleOpen=!debugConsoleOpen;clearInput();step=0;
  }else if(!sandboxShortcut&&overRook&&firstGap.x<titleRookRadius.x&&firstGap.y<titleRookRadius.y){
   step=1;lastGesture=menuTime;clearInput();
  }
  pressed=false;
  return true;
 }
 if(debugConsoleOpen)return false;
 if(step&&(screen!=Screen::Title||menuTime-lastGesture>12.f))step=0;
 if(phase==0){
  pressAt=point;pressed=overRook;
  return step&&pressed;
 }
 if(!step||!pressed)return false;
 if(phase==3){pressed=false;return true;}
 if(phase!=2)return true;
 pressed=false;
 const vec2 delta=point-pressAt;
 if(step==5){
  if(glm::length(delta)<9.f&&overRook){
   sandboxShortcut=true;debugConsoleOpen=true;clearInput();
   debugStatus="CONSOLE UNLOCKED / FOUR FINGERS TO TOGGLE";
   if(sound)playClip(DraftLockCue,.56f);
  }
  step=0;
  return true;
 }
 const vec2 directions[]={{-1,0},{1,0},{0,-1},{0,1}};
 const float progress=glm::dot(delta,directions[step-1]);
 const float lateral=std::abs(glm::dot(delta,vec2(directions[step-1].y,directions[step-1].x)));
 if(progress>=13.f&&progress>lateral){++step;lastGesture=menuTime;}
 else step=0;
 return true;
}
static void debugConsolePointer(int phase,vec2 point){
 if(phase<0||phase>3)return;
 auto hit=std::find_if(buttons.begin(),buttons.end(),[&](const Button& b){
  return b.id>=debugKeyBase&&point.x>=b.x&&point.x<b.x+b.w&&point.y>=b.y&&point.y<b.y+b.h;
 });
 const int id=hit==buttons.end()?-1:hit->id;
 if(phase==0)pointerPress=id;
 if(phase==2||phase==3){
  const int before=pointerPress;pointerPress=-1;
  if(phase==2&&id>=debugKeyBase&&id==before)sandboxChordKey(char(id-debugKeyBase),true,false);
 }
 hovered=id;renderRequested=true;
}
