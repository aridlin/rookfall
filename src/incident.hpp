#pragma once
#include <ctime>
#include "enemy_lessons.hpp"

// One-floor exhibitions use the sandbox's save isolation, with fixed equipment
// and no workshop bonuses, free redraws or mod menu.
struct Incident {const char *name,*rule;int floor,slot,enemy,boss,bonus;};
static constexpr Incident incidents[]={
 {"THE SILENT STACKS","SWEEPERS FLANK YOU. TURNSTILE CATCHES PIECES BEHIND YOU.",3,Chair,SweeperKind,1,-1},
 {"THE FOUNDRY","DODGE THE MORTARS. BANK YOUR SEVEN CARDS OFF THE WALLS.",4,Cards,MortarKind,3,Piercing},
 {"THE BELL TOWER","CHECK A BELLMAN TO REARM YOUR HAMMER AND TRIGGER AN ECHO.",5,Hammer,BellKind,4,ChargeDie},
 {"THE WINDING ROOM","DODGE THE HOPPERS. CUT ACROSS THE RETURN TO SNARE THEM.",3,SpoolSlot,3,0,RatchetReturn},
 {"THE PRESS HALL","BRACED SENTRIES ADVANCE. LINE THEM UP FOR PIERCING HITS.",4,RivetSlot,2,3,BoredBarrel},
 {"THE EXCHANGE","CROSS THE BISHOP RAILS. HOLD THE BEAM FOR FIVE PULSES TO INTERRUPT.",3,ArcSlot,1,1,ArcFocus},
 {"THE POWDER ROOM","CHECK TO REARM YOUR BOMB. CATCH A WIND-UP TO RECHARGE CASTLE.",3,BombSlot,BellKind,0,Counterplay}
};
static constexpr const char* dailyRule[]={"EXTRA HEARTS","FAST FOOTWORK","CASTLING GUARD"};
static int dailyBonus(unsigned day){return int((day/7+day)%std::size(dailyRule));}
static_assert(std::size(incidents)<=weaponKinds);
static int incidentPage=-1;
// Only the editor changes the selection. The simulation snapshots it on start.
static bool editingChallenge=false,challengeSettled=false;
static unsigned selectedRules=Rush;
static int challengePaid=0;
static int challengePrize(unsigned rules){
 const int count=int(std::bitset<4>(rules).count());
 return count*(count+1)/2;
}
static bool incidentRecord=false;
static uint32_t incidentTicks=0;
static unsigned incidentDay=0;
static bool inIncident(){return sandboxRun&&incidentPage>=0;}
static unsigned todayUTC(){return unsigned(std::time(nullptr)/86400);}
static int incidentId(int page,unsigned day){return page?page-1:int(day%std::size(incidents));}
static const Incident& currentIncident(){return incidents[incidentId(incidentPage,incidentDay)];}
static void startIncident(){
 incidentRecord=false;incidentTicks=0;
 const auto& entry=currentIncident();
 unsigned seed=incidentPage?0x73541u+incidentPage*141u:incidentDay*2654435761u;
 spoolUnlocked=entry.slot==SpoolSlot;
 const unsigned rules=editingChallenge?selectedRules:challengeRules;
 start(entry.slot,seed,1);
 challengeSettled=false;challengePaid=0;
 if(rules){
  challengeRules=rules;
  editingChallenge=false;
  g.hp=court.maxHP();
 }
 featuredKind=entry.enemy;featuredBoss=entry.boss;
 court.floor=entry.floor-1;
 runFinalFloor=entry.floor;
 advanceFloor();
 whitePlaced=false; // No optional deal can replace the fixed starting rules.
 setSandboxRank(weaponUpgradeIds[entry.slot],3);
 setSandboxRank(evolutions[entry.slot].support,1);
 if(entry.bonus>=0)setSandboxRank(entry.bonus,1);
 if(entry.slot==BombSlot)setSandboxRank(Chair,1);
 if(!incidentPage)switch(dailyBonus(incidentDay)){
  case 0:++court.vitality;g.hp=court.maxHP();break;
  case 1:setSandboxRank(Boots,rankOf(Boots)+1);break;
  case 2:setSandboxRank(Plating,1);break;
 }
 g.level=3;g.goal=levelGoal(3);
}

// A 12 second rolling tactical replay at 10 Hz. Never feeds input into the
// simulation, touches a save, or depends on analytics consent.
struct TapeFrame {
 vec2 rook;
 int hp,count;
 // Largest royal pattern is a five-cell cross (nine unique tiles).
 std::array<Dungeon::Cell,9> marks;
 int markCount;
 ContactStamp contact;
 bool check;
 CastleImpact impact;
 struct Piece {vec2 at,mark;int type;bool warning,royal;};
 Piece pieces[N];
};
struct Tape {
 static constexpr int capacity=120;
 TapeFrame frames[capacity];
 int count=0,next=0,ticks=0;
 unsigned generation=0,checks=0;
 void clear(){
  count=next=ticks=0;generation=dungeon.generation;
  checks=castleChecks;lastContact={};
 }
 void record(){
  if(generation!=dungeon.generation)clear();
  if(++ticks<6&&g.hp>0&&g.mode!=7)return;
  ticks=0;
  auto& frame=frames[next];
  frame.rook={g.x,g.z};frame.hp=std::max(0,int(g.hp));frame.count=0;
  frame.markCount=0;
  if(court.warning>0||court.strike>0)for(auto cell:court.target){
   if(frame.markCount==int(frame.marks.size()))break;
   frame.marks[frame.markCount++]=cell;
  }
  frame.contact=lastContact;lastContact={};
  frame.check=castleChecks>checks;frame.impact=castleImpact;checks=castleChecks;
  for(const auto& u:units)if(u.hp>0){
   const bool royal=u.kind==4;
   const bool warning=royal?(debt.active?u.wind<kwietekTell:frame.markCount>0):u.wind>0||u.burst>0;
   const int type=royal&&debt.active?balance::KwietekEnemy:enemyStat(u);
   vec2 mark(u.x,u.z);
   if(warning&&!royal){
    if(u.kind==MortarKind||isEcho(int(&u-units)))mark={u.ax,u.az};
    else if(u.kind==SweeperKind)mark+=vec2(u.ax,u.az)*sweeperReach;
    else if(u.kind==1||u.kind==2||u.kind==3){
     const bool pin=u.kind==1&&u.phase<0;
     const float range=pin?pinRange(u):chargeRange(u)*(u.wind>0?1.f:clamp(u.burst/enemyBurst(int(u.kind),false,elite(u)),0,1));
     const vec2 aim(u.ax,u.az);
     if(pin){
      for(float d=.25f;d<=range;d+=.25f){
       const vec2 at=vec2(u.x,u.z)+aim*d;
       if(!dungeon.fits(at.x,at.y,.09f))break;
       mark=at;
      }
     }else mark+=aim*range;
    }
   }
   frame.pieces[frame.count++]={{u.x,u.z},mark,type,warning,royal};
  }
  count=std::min(count+1,capacity);next=(next+1)%capacity;
 }
 bool available()const{return count>0&&generation==dungeon.generation;}
 const TapeFrame& at(int i)const{return frames[(next+capacity-count+i)%capacity];}
 int lastHit()const{
  for(int i=count-1;i>=0;--i)if(at(i).contact.lost)return i;
  return -1;
 }
};
static Tape tape;
struct TapePlayer {
 float cursor=0;
 bool paused=false,drag=false,half=false,reading=false;
 int frame()const{return std::clamp(int(cursor),0,std::max(0,tape.count-1));}
 void advance(float dt){
  if(paused||!tape.available())return;
  cursor=std::fmod(cursor+dt*(half?5.f:10.f),float(tape.count+10));
 }
 void seek(int index){cursor=float(std::clamp(index,0,std::max(0,tape.count-1)));paused=true;}
};
static TapePlayer tapePlayer;
static constexpr int lessonTypes[]={
 balance::PawnEnemy,balance::BishopEnemy,balance::EliteBishopEnemy,balance::SentryEnemy,
 balance::HopperEnemy,balance::EliteSentryEnemy,balance::IronKingEnemy,balance::RegentEnemy,
 balance::ArbiterEnemy,balance::GatekeeperEnemy,balance::HollowKnightEnemy,balance::SweeperEnemy,
 balance::MortarEnemy,balance::BellEnemy,balance::PinBishopEnemy,balance::KwietekEnemy};
static int replayLesson(){
 if((indexParent!=Screen::Over&&indexParent!=Screen::Victory)||!tape.available())return -1;
 const int hit=tape.lastHit();
 if(hit<0)return -1;
 for(size_t i=0;i<std::size(lessonTypes);i++)
  if(lessonTypes[i]==tape.at(hit).contact.enemy)return int(i);
 return -1;
}
static float replayWidth(){return std::min(350.f,uw-24);}
static bool scrubReplay(int phase,vec2 point){
 const float left=(uw-replayWidth())*.5f+11,width=replayWidth()-22;
 const float y=(uh-240)*.5f+193;
 if(!tape.available())return false;
 if(phase==0)tapePlayer.drag=point.x>=left&&point.x<=left+width&&std::abs(point.y-y)<=10.f;
 if(!tapePlayer.drag)return false;
 if(phase<=2)tapePlayer.seek(int(std::round((tape.count-1)*(point.x-left)/width)));
 if(phase>=2)tapePlayer.drag=false;
 renderRequested=true;
 return true;
}
static unsigned shownEvolutions=0;
static void resetFieldNotes(){
 tape.clear();shownEvolutions=evolvedMask();
 std::fill_n(encounters,balance::EnemyStatCount,Encounter{});
}

// Only campaign combat contributes to career totals. The uncommitted delta
// moves with the checkpoint and is discarded on loading a different profile.
static Encounter careerEntry(int type){
 Encounter result=profile.journal.enemies[type];
 if(!sandboxRun&&!coopActive){
  auto add=[](unsigned& value,unsigned extra){value+=std::min(extra,UINT32_MAX-value);};
  add(result.damage,encounters[type].damage);
  add(result.lost,encounters[type].lost);
  add(result.captures,encounters[type].captures);
 }
 return result;
}
static void bankEncounters(Profile& next){
 for(int i=0;i<balance::EnemyStatCount;i++)next.journal.enemies[i]=careerEntry(i);
}
static void clearEncounters(){
 std::fill_n(encounters,balance::EnemyStatCount,Encounter{});
}
static void scoreIncident(Journal& journal,bool won){
 if(!incidentPage&&journal.day!=incidentDay){
  journal.day=incidentDay;journal.daily={};
 }
 auto& result=incidentPage?journal.floors[currentIncident().slot]:journal.daily;
 if(result.attempts<UINT32_MAX)++result.attempts;
 if(!won)return;
 if(result.clears<UINT32_MAX)++result.clears;
 const uint32_t time=std::max(incidentTicks,1u);
 incidentRecord=!result.bestTicks||time<result.bestTicks;
 if(incidentRecord)result.bestTicks=time;
}
