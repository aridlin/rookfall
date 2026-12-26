// Build alongside verify.cpp, using the same include paths. The transport here
// is a deterministic fake. No network request or consent preference is written.
#include "client_fixture.hpp"

int main(int argc,char** argv){
 start(Hammer,191);
 balance::startRun(false);assert(!balance::recording);
 balance::setConsent(true);
 sandboxRun=true;balance::startRun(false);assert(!balance::recording);
 sandboxRun=false;onlineSeat=1;balance::startRun(false);assert(!balance::recording);
 onlineSeat=-1;balance::startRun(false);assert(balance::recording);
 balance::observedStep(.25f);
 units[0]={};units[0].hp=units[0].maxHp=2;
 damage(units[0],8,1,0,1,0,false,false,Hammer);
 assert(balance::floor.damage[Hammer]==2&&balance::floor.kills[Hammer]==1);
 balance::gainedXp(10);
 g.hp=5;balance::heal(g.hp,6);
 assert(balance::floor.xp==10&&balance::floor.healed==1);
 g.xp=g.goal;assert(advanceEarnedLevels());g.mode=2;
 balance::transition(Screen::Upgrade);
 int chosen=offers[0];
 balance::decision(0,chosen);pick(0);balance::transition(Screen::Play);
 assert(balance::floor.hands.size()==1&&balance::floor.levels.size()==1);
 assert(balance::floor.hands[0].cards[0][0]==chosen&&balance::floor.levels[0][1]==250);
 balance::transition(Screen::Paused);
 balance::accounted-=std::chrono::seconds(2);
 balance::focus(false);
 const double foregroundPause=balance::floor.paused;
 assert(foregroundPause>=2);
 balance::accounted-=std::chrono::hours(3);
 balance::focus(true);assert(balance::floor.paused==foregroundPause);
 advanceFloor();assert(balance::pending.size()==1);
 if(argc==2){std::ofstream out(argv[1]);out<<balance::pending.front();}
 auto first=balance::pending.front();
 balance::pump();assert(posts==1&&balance::current==first);
 status=503;balance::pump();assert(posts==1&&balance::retrySeconds==5&&balance::current==first);
 balance::retryAt={};status=-1;balance::pump();assert(posts==2&&balance::current==first);
 for(int i=0;i<20;++i)balance::submit("partial");
 assert(balance::pending.size()==7);
 balance::setConsent(false);
 assert(cancels==1&&balance::pending.empty()&&balance::current.empty()&&!balance::recording);
 balance::setConsent(true);status=200;balance::pump();assert(posts==2);
 balance::startRun(true);assert(balance::previousLevel<0&&nonce==2);
 balance::offer(false); // Online draft remains pending when a crown is collected.
 balance::transition(Screen::Promotion);
 const int relic=128+relicOffer(court.seed,0);
 balance::decision(0,relic);
 assert(balance::floor.hands.size()==2);
 assert(balance::floor.hands[0].action==3&&balance::floor.hands[1].cards[0][0]==relic);
 balance::close("suspend");assert(balance::pending.size()==1);
 balance::excludedSession=true;balance::startRun(false);assert(!balance::active);
 balance::excludedSession=false;
 onlineSeat=1;coopActive=networkCoop=true;start(Cards,191);balance::startRun(false);
 assert(balance::active&&balance::guestOnly&&!balance::recording);
 balance::gainedXp(8);balance::hit(2,0,3,2);balance::observedStep(.25f);
 assert(balance::floor.xp==0&&balance::floor.damage[2]==0&&balance::floor.active==0);
 balance::offer(false);assert(!balance::offered); // Remote host's offer is private.
 {
  GuestFighter seat;
  g.xp=g.goal;assert(advanceEarnedLevels());g.mode=2;
  balance::offer(false);balance::decision(0,offers[0]);pick(0);
 }
 assert(balance::floor.hands.size()==1&&balance::floor.hands[0].seat==1);
 assert(balance::floor.levels.size()==1&&balance::floor.levels[0][1]==250);
 balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".guest.json");out<<balance::pending.back();}
 onlineSeat=-1;networkCoop=false;start(Chair,192);balance::startRun(false);
 for(int i=0;i<2;++i){
  GuestFighter seat(i==1);
  g.xp=g.goal;assert(advanceEarnedLevels());g.mode=2;
  balance::offer(false);balance::decision(0,offers[0]);pick(0);
 }
 assert(balance::floor.hands.size()==2&&balance::floor.hands[0].seat==0&&balance::floor.hands[1].seat==1);
 assert(balance::floor.levels.size()==1);
 balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".couch.json");out<<balance::pending.back();}
 coopActive=false;start(Hammer,193);balance::startRun(false);
 g.level=1504;g.goal=levelGoal(1504);g.xp=g.goal;g.mode=2;
 offers[0]=Aftershock;offers[1]=Spring;offers[2]=QuickCastle;
 ranks[Aftershock]=500;ranks[Spring]=254;ranks[QuickCastle]=255;
 balance::observedStep(.25f);balance::offer(false);balance::decision(0,Aftershock);pick(0);
 assert(ranks[Aftershock]==501&&balance::floor.hands.size()==1);
 const auto& cards=balance::floor.hands.front().cards;
 assert(cards[0][1]==255&&cards[1][1]==254&&cards[2][1]==255);
 balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".stack.json");out<<balance::pending.back();}
 start(Hammer,717);balance::startRun(false);
 for(int i=0;i<3;i++){
  auto& u=units[i];u={};u.hp=u.maxHp=8;u.x=.85f+i*.88f;
 }
 assert(launchCastle({1,0}));
 for(int i=0;i<32;++i){moveFighter(1.f/60,1,0);balance::observedStep(1.f/60);}
 assert(balance::floor.castles==1&&balance::floor.checks==3);
 balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".bounce.json");out<<balance::pending.back();}
 start(Hammer,718);balance::startRun(false);
 g.level=24;g.goal=levelGoal(24);g.xp=g.goal;g.mode=2;
 offers[0]=LoadedDice;offers[1]=LuckyPenny;offers[2]=CompoundInterest;
 ranks[LoadedDice]=4;
 balance::observedStep(.25f);balance::offer(false);balance::decision(0,LoadedDice);pick(0);
 assert(ranks[LoadedDice]==5&&balance::floor.hands.size()==1);
 balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".luck.json");out<<balance::pending.back();}
 start(Cards,719);balance::startRun(false);
 g.level=24;g.goal=levelGoal(24);g.xp=g.goal;g.mode=2;
 offers[0]=PromotionFraud;offers[1]=DivineIntervention;offers[2]=IllegalMove;
 balance::observedStep(.25f);balance::offer(false);balance::decision(0,PromotionFraud);pick(0);
 assert(ranks[PromotionFraud]==1&&balance::floor.hands.size()==1);
 auto& target=units[0];target={};target.maxHp=target.hp=14;target.x=.8f;
 miracles.life=1;miracles.fall=.01f;
 stepMiracles(.02f);
 assert(target.hp==0);
 balance::observedStep(.25f);balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".miracle.json");out<<balance::pending.back();}
 start(Hammer,721);balance::startRun(false);
 night.tape.floor=6;night.tape.rank[Hammer]=1;
 assert(startRecordingFight({0,0}));
 auto& rival=units[night.echoSlot-1];
 const int hp=int(rival.hp);
 rival.wind=.01f;rival.ax=g.x;rival.az=g.z;
 stepRecordingFight(rival,.02f,{g.x,g.z},{g.x,g.z},1,true);
 damage(rival,500,0,1,0,0,false,false,Hammer);
 assert(balance::floor.enemyCombat[balance::RecordingEnemy]==(std::array<int,3>{hp,1,1}));
 assert(!balance::floor.enemyCombat[balance::SentryEnemy][0]);
 balance::observedStep(.25f);balance::close("leave");
 if(argc==2){std::ofstream out(std::string(argv[1])+".echo.json");out<<balance::pending.back();}
 profile.stock=(1<<StockCount)-1;profile.kit=GambitKit;
 struct PresetCase{RunPreset preset;int rules,stock,kit;};
 for(auto test:{PresetCase{RunPreset::Classic,6,0xffff,GambitKit},
                PresetCase{RunPreset::Hard,7,0xff01,GambitKit},
                PresetCase{RunPreset::Brutal,8,0x8001,0}}){
  start(Hammer,722,20,test.preset);applyStartingStock();balance::startRun(false);
  balance::observedStep(.25f);balance::close("suspend");
  const auto& batch=balance::pending.back();
  assert(batch.find("\"rules\":"+std::to_string(test.rules)+",")!=std::string::npos);
  assert(batch.find("\"difficulty\":20,")!=std::string::npos);
  assert(batch.find("\"stock\":"+std::to_string(test.stock)+",\"kit\":"+std::to_string(test.kit)+",")!=std::string::npos);
  if(argc==2){std::ofstream out(std::string(argv[1])+"."+presetName(test.preset)+".json");out<<batch;}
 }
 puts("Consent, guest privacy, couch offers, host ownership, damage, draft context, focus, bounds, retries, withdrawal and preset cohorts passed.");
}
