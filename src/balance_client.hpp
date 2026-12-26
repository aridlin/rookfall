#pragma once
#include <deque>
#include <random>
#ifdef ROOK_EMBED_NOTICES
#include "third_party_notices.hpp"
#endif
// Browser and native transports each provide one independent asynchronous POST.
static bool readBalanceConsent();
static bool storeBalanceConsent(bool enabled);
static bool sendBalanceBatch(const std::string& payload);
static int pollBalancePost(); // -2 consent withdrawn, -1 pending, 0 transport failure, or HTTP status
static void cancelBalancePost();
static void balanceNonce(uint32_t* words);
static std::string balancePlayerId();

namespace balance {
#if defined(__EMSCRIPTEN__)
constexpr char platform[]="web";
#elif defined(__ANDROID__)
constexpr char platform[]="android";
#elif defined(_WIN32)
constexpr char platform[]="windows";
#else
constexpr char platform[]="linux";
#endif
#if defined(ROOK_BALANCE_BUILD)
constexpr char version[]=ROOK_BALANCE_BUILD;
#elif defined(ROOKFALL_VERSION)
constexpr char version[]=ROOKFALL_VERSION;
#else
constexpr char version[]="development";
#endif
static bool excludedSession=false,consent=false,settingsError=false,foreground=true,requestOutstanding=false;
static bool resumed=false,endless=false;
static int starter=0,workshop=0,kit=0,players=1,sequence=0;
static int rules=6,ascension=0;
static std::string runId,playerId,current;
static bool validPlayerId(const std::string& id){
 return id.size()==32&&id.find_first_not_of("0123456789abcdef")==std::string::npos;
}
static std::deque<std::string> pending;
static void (*retainBatch)(const std::string&)=nullptr;
static int retrySeconds=0;
static Clock::time_point retryAt{},accounted{};
static bool offered=false;
static Hand hand;
static double decisionSeconds=0;
static Screen currentView=Screen::Title;
static int sampleCountdown=0;

static uint32_t relicBits(){
 return carriedRelics | (court.temper?1u<<IronSigil:0) | (court.vitality?1u<<Heartwood:0) |
        (court.magnet?1u<<Lodestone:0);
}
static int weapons(){
 int mask=0;
 for(int i=0;i<weaponKinds;++i)if(rankOf(weaponUpgradeIds[i]))mask|=1<<i;
 return mask;
}
static void account(){
 auto now=Clock::now();
 if(active&&foreground){
  double dt=std::chrono::duration<double>(now-accounted).count();
  if(currentView==Screen::Puzzle)elapsed+=dt;
  if(recording){
   if(currentView==Screen::Upgrade||currentView==Screen::Promotion)floor.menu+=dt;
   else if(currentView==Screen::Puzzle){floor.active+=dt;floor.boss+=dt;}
   else if(currentView!=Screen::Play)floor.paused+=dt;
  }
  if(offered)decisionSeconds+=dt;
 }
 accounted=now;
}
static void focus(bool focused){
 if(active)account();
 foreground=focused;
}
static void observedStep(float dt){
 if(!active)return;
 elapsed+=dt;
 if(!recording)return;
 floor.active+=dt;floor.minHp=std::min(floor.minHp,int(g.hp));
 if(court.summoned&&!court.defeated)floor.boss+=dt;
 if(--sampleCountdown<=0){
  sampleCountdown=60;
  for(const auto& u:units)floor.pressure[0]+=u.hp>0;
  ++floor.pressure[1];
 }
 if(floor.active>=3600)flush("partial");
}
template<typename T> static void number(std::string& out,T value){out+=std::to_string(value);}
template<typename T,size_t N> static void array(std::string& out,const std::array<T,N>& values){
 out+='[';
 for(size_t i=0;i<N;++i){if(i)out+=',';number(out,values[i]);}
 out+=']';
}
static void encodeHand(std::string& out,const Hand& h){
 out+='[';
 for(auto value:{h.level,h.at,h.build}){number(out,value);out+=',';}
 number(out,h.relics);out+=',';
 for(auto value:{h.decision,h.action,h.selected}){number(out,value);out+=',';}
 out+='[';bool comma=false;
 for(const auto& card:h.cards)if(card[0]>=0){
  if(comma)out+=',';
  array(out,card);comma=true;
 }
 out+="],";number(out,h.held);out+=',';number(out,h.eligible);out+=',';number(out,h.seat);out+=']';
}
static void submit(const char* outcome){
 if(!active)return;
 // A rollover can happen inside either fighter's grant or decision callback.
 GuestFighter snapshot(guestFighterActive!=guestOnly);
 account();
 std::string out;
 out.reserve(1024+160*floor.hands.size()+28*floor.levels.size());
 out="{\"schema\":1,\"synthetic\":0";
 auto key=[&](const char* name){out+=",\"";out+=name;out+="\":";};
 auto text=[&](const char* name,const std::string& value){key(name);out+='"';out+=value;out+='"';};
 auto integer=[&](const char* name,auto value){key(name);number(out,value);};
 auto series=[&](const char* name,const auto& values){key(name);array(out,values);};
 integer("rules",rules);
 if(validPlayerId(playerId))text("player",playerId);
 text("run",runId);integer("seq",sequence++);text("game",version);text("platform",platform);
 text("scope",guestOnly?"guest_choices":"party");text("mode",endless?"endless":"campaign");integer("players",players);integer("difficulty",ascension);
 integer("starter",starter);integer("stock",workshop);integer("kit",kit);integer("resumed",int(resumed));
 integer("floor",court.floor);integer("level",int(g.level));integer("build",weapons());integer("relics",relicBits());
 text("outcome",outcome);integer("active_ms",millis(floor.active));integer("paused_ms",millis(floor.paused));
 integer("menu_ms",millis(floor.menu));integer("boss_ms",millis(floor.boss));integer("xp",floor.xp);
 integer("castles",floor.castles);integer("checks",floor.checks);integer("healed",floor.healed);
 series("health",guestOnly?std::array<int,3>{}:std::array<int,3>{std::min(floor.minHp,int(g.hp)),int(g.hp),court.maxHP()});
 series("pressure",floor.pressure);series("damage",floor.damage);series("boss_damage",floor.bossDamage);
 series("kills",floor.kills);series("enemies",floor.enemies);series("received",floor.received);
 if(!guestOnly){
  key("enemy_combat");out+='[';
  const size_t count=EnemyStatCount+int(floor.enemyCombat[RecordingEnemy]!=std::array<int,3>{});
  for(size_t i=0;i<count;++i){if(i)out+=',';array(out,floor.enemyCombat[i]);}
  out+=']';
 }
 key("levels");out+='[';
 for(size_t i=0;i<floor.levels.size();++i){if(i)out+=',';array(out,floor.levels[i]);}
 out+=']';key("drafts");out+='[';
 for(size_t i=0;i<floor.hands.size();++i){if(i)out+=',';encodeHand(out,floor.hands[i]);}
 out+="]}";
 floor={};
 floor.minHp=int(g.hp);
 if(out.size()>32768)return;
 if(retainBatch)retainBatch(out);
 // Keep the newest observations while offline; one additional batch can be in flight.
 if(pending.size()==7)pending.pop_front();
 pending.push_back(std::move(out));
}
static void offer(bool relic){
 if(!active||offered||(networkCoop&&int(guestFighterActive)!=onlineSeat))return;
 account();
 hand={};hand.seat=int(guestFighterActive);hand.level=int(g.level)+(relic?0:1);hand.at=millis(elapsed);
 hand.build=weapons();hand.relics=relicBits();
 for(int id=0;id<UpgradeCount;++id){
  if(rankOf(id)>0)hand.held|=uint64_t(1)<<id;
  if(!relic&&majorEligible(id))hand.eligible|=uint64_t(1)<<id;
 }
 for(int i=0;i<3;++i){
  if(relic){
   int id=relicOffer(court.seed,i);
   hand.cards[i]={128+id,id==IronSigil?court.temper:id==Heartwood?court.vitality:id==Lodestone?court.magnet:int(hasRelic(Relic(id))),2};
   hand.cards[i][1]=std::min(255,hand.cards[i][1]);
  }else{
   int id=offers[i];
   hand.cards[i]={id,id<0?0:std::min(255,rankOf(id)),id<0?0:int(catalog[id].rarity)};
   if(id>=0)hand.eligible|=uint64_t(1)<<id;
  }
 }
 if(relic){
  unsigned first=(court.seed>>8)%CounterRatchet;
  for(int slot=0;slot<CounterRatchet;++slot){
   int id=(first+slot)%CounterRatchet;
   if(id>=ClockSpring&&hasRelic(Relic(id)))continue;
   if(ridingScooter()&&(id==LongStep||id==RedThread))continue;
   hand.eligible|=uint64_t(1)<<id;
  }
 }
 decisionSeconds=0;offered=true;
}
static void finishHand(int action,int id){
 if(!active||!offered)return;
 if(floor.hands.size()>=64)submit("partial");
 account();hand.decision=millis(decisionSeconds);hand.action=action;hand.selected=id;
 floor.hands.push_back(hand);offered=false;
}
static void decision(int action,int id){
 if(offered&&hand.seat==int(guestFighterActive))finishHand(action,id);
}
static void close(const char* outcome){
 if(!active)return;
 finishHand(3,-1);submit(outcome);active=recording=guestOnly=false;runId.clear();
}
static void startRun(bool resume,bool isEndless=false){
#ifdef ROOK_BENCH
 return;
#endif
 if(!consent||excludedSession||sandboxRun||(onlineSeat>=0&&!networkCoop))return;
 uint32_t words[4]{};
 try{balanceNonce(words);}catch(...){return;}
 if(!(words[0]|words[1]|words[2]|words[3]))return;
 char hex[33];snprintf(hex,sizeof hex,"%08x%08x%08x%08x",words[0],words[1],words[2],words[3]);
 guestOnly=networkCoop&&onlineSeat==1;
 GuestFighter snapshot(guestFighterActive!=guestOnly);
 runId=hex;playerId=balancePlayerId();sequence=0;starter=(resume||isEndless)?-1:int(g.weapon);
 // Keep every batch in one preset cohort, independent of the Ascension tier.
 rules=6+int(runPreset);ascension=runDifficulty;
 workshop=effectiveStock(profile.stock);kit=runPreset==RunPreset::Brutal?0:profile.kit;
 players=coopActive?2:1;endless=isEndless;resumed=resume;elapsed=0;previousLevel=(resume||isEndless)?-1:0;
 floor={};floor.minHp=int(g.hp);offered=false;currentView=Screen::Play;accounted=Clock::now();sampleCountdown=0;
 flush=submit;active=true;recording=!guestOnly;
}
static void transition(Screen next){
 if(!active)return;
 account();currentView=next;
 if(next==Screen::Upgrade){GuestFighter seat(guestFighterActive!=bool(coopDraftSeat));offer(false);}
 if(next==Screen::Promotion){
  // A crown can interrupt an online player's still-pending weapon hand.
  // The host will show that hand again after both players leave the relic draft.
  if(offered&&hand.cards[0][0]<128)finishHand(3,-1);
  GuestFighter seat(guestFighterActive!=guestOnly);offer(true);
 }
 if(next==Screen::Victory)close("victory");
 else if(next==Screen::Over)close("defeat");
 else if(next==Screen::Title)close(players==1?"suspend":"leave");
 else if(next==Screen::Rooms||next==Screen::Multiplayer)close("leave");
}
static void applyConsent(bool enabled){
 consent=enabled;
 if(!consent){
  active=recording=guestOnly=offered=false;floor={};hand={};runId.clear();
  pending.clear();current.clear();retrySeconds=0;retryAt={};
  if(requestOutstanding)cancelBalancePost();
 }
}
static void setConsent(bool enabled){
 settingsError=!storeBalanceConsent(enabled);
 applyConsent(enabled&&!settingsError);
}
static void pump(){
 if(requestOutstanding){
  int status=pollBalancePost();
  if(status==-2){
   requestOutstanding=false;
   if(!current.empty())applyConsent(false);
   return;
  }
  if(status<0)return;
  requestOutstanding=false;
  if(!consent||current.empty())return;
  if((status>=200&&status<300)||(status>=400&&status<500&&status!=408&&status!=429)){
   current.clear();retrySeconds=0;retryAt={};
  }else{
   retrySeconds=retrySeconds?std::min(300,2*retrySeconds):5;
   retryAt=Clock::now()+std::chrono::seconds(retrySeconds);
  }
 }
 if(!consent||(current.empty()&&pending.empty())||Clock::now()<retryAt)return;
 if(current.empty()){current=std::move(pending.front());pending.pop_front();}
 try{requestOutstanding=sendBalanceBatch(current);}catch(...){requestOutstanding=false;}
 if(!requestOutstanding)retryAt=Clock::now()+std::chrono::seconds(30);
}
}
