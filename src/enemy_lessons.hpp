#pragma once

enum EnemyLesson { PawnLesson, BishopLesson, PinLesson, SentryLesson, HopperLesson,
 EliteSentryLesson, IronLesson, RegentLesson, ArbiterLesson, GateLesson, HollowLesson, SweeperLesson, MortarLesson, BellLesson, RailLesson, CollectorLesson };
struct EnemyEntry { const char* name;const char* lesson;float tell,attack;int tile; };
static constexpr EnemyEntry enemyEntries[]={
 {"PAWN","CLOSE CONTACT HURTS. BACK OUT OF REACH.",.52f,.42f,0},
 {"BISHOP","DASHES DIAGONALLY AFTER MARKING ITS LINE.",enemyWind(1,false,false),enemyBurst(1,false,false),1},
 {"PIN BISHOP / ELITE","FIRES ONCE BETWEEN THE RED RAILS. STEP OUT BEFORE THE SHOT.",enemyWind(1,true,true),enemyBurst(1,true,true),1},
 {"SENTRY","RAMS IN A STRAIGHT FILE. HIT IT WHILE IT RECOVERS.",enemyWind(2,false,false),enemyBurst(2,false,false),2},
 {"HOPPER","PASS UNDER THE JUMP. ONLY THE LANDING RING HITS.",enemyWind(3,false,false),enemyBurst(3,false,false),3},
 {"ELITE SENTRY","LONGER RAM. STEP SIDEWAYS AND PUNISH THE RECOVERY.",enemyWind(2,false,true),enemyBurst(2,false,true),2},
 {"IRON KING","ALTERNATES STRAIGHT AND DIAGONAL MARKS. LEAVE THE RED TILES.",1.04f,.26f,-1},
 {"GLASS REGENT","CUTS A ROW OR SLIDES ALONG IT. DODGE ACROSS THE LINE.",.92f,.36f,-1},
 {"THE ARBITER","SOLVE THE BOARD. ASKING FOR A HINT COSTS HEALTH.",.90f,.46f,-1},
 {"THE GATEKEEPER","STAMPS A STRIP OF TILES. DODGE ACROSS THE OPEN AXIS.",1.24f,.26f,-1},
 {"HOLLOW KNIGHT","LEAPS IN AN L AND SHOCKS THE TILES AROUND ITS LANDING.",.85f,.48f,-1},
 {"SWEEPER","DODGE OUT OF THE MARKED FAN OR INTERRUPT THE WIND-UP.",variantAttacks[0].wind,variantAttacks[0].flash,SweeperKind},
 {"MORTAR","LOCKS A SPOT WHEN THE RING APPEARS. MOVE OUT BEFORE IT CLOSES.",variantAttacks[1].wind,variantAttacks[1].flash,MortarKind},
 {"BELLMAN","CHARGES A RING IN EVERY DIRECTION. BACK PAST ITS EDGE OR INTERRUPT IT.",variantAttacks[2].wind,variantAttacks[2].flash,BellKind},
 {"PIN BISHOP","STEP ACROSS THE RAILS ONCE THE LINE STOPS MOVING.",enemyWind(1,true,false),enemyBurst(1,true,false),1},
 {"EL LIL KWIETEK","USE THE PILLARS. AFTER THREE BURSTS YOU HAVE 4.2 S TO APPROACH.",kwietekTell,kwietekCadence*4,-1}
};

// A drill is a throwaway solo session. Only the selected enemy enters the
// arena. Reuse its real AI, hit tests and timing, including the Arbiter board.
static int practicePage=-1;
static bool inPractice(){return sandboxRun&&practicePage>=0;}
static bool practiceCleared(){
 return inPractice()&&g.hp>0&&units[enemyEntries[practicePage].tile<0?kingSlot:0].hp<=0;
}
static void startPractice(){
 const int page=practicePage;
 const auto& lesson=enemyEntries[page];
 start(starting,0x443500u+page);
 // Detach all interactables and queued waves from the generated campaign room.
 mint.cleared=1;trial.phase=TrialPhase::Expired;discoveries.opened=3;treasure={};
 usedLandmarks=landmarkMask;whitePlaced=false;court.arrival=0;
 spawn=std::numeric_limits<float>::infinity();
 if(page==CollectorLesson){
  startCollection();
  // Skip the story scene but allow time to see the room before the first tell.
  units[kingSlot].wait=0;
  units[kingSlot].wind=1.f+kwietekTell;
 }else{
  g.z=lesson.tile<0?1.45f:2.4f;g.dirZ=-1;
  setCollectionLayout();
  if(lesson.tile<0){
   court.floor=1+page-IronLesson;
   summonKing();
   units[kingSlot].x=0;units[kingSlot].z=-1.65f;
  }else{
   court.floor=3;
   auto& unit=units[0];
   unit.kind=lesson.tile;unit.z=-2.4f;unit.wait=.65f;
   if(page==PinLesson||page==EliteSentryLesson)unit.phase=-2;
   else if(page==RailLesson)unit.phase=-1;
   unit.hp=unit.maxHp=pieceHealth(unit,court.floor,0,0);
  }
 }
 if(lesson.tile<0)setSandboxRank(weaponUpgradeIds[starting],3);
 enemyDoors.clear();enemyDoorGeneration=dungeon.generation;
}
