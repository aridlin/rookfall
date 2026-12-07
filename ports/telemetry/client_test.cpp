// Build alongside verify.cpp, using the same include paths. The transport here
// is a deterministic fake. No network request or consent preference is written.
#include "../../src/renderer.hpp"
#include "../../src/simulation.hpp"
#include "../../src/save.hpp"
#include "../../src/profile.hpp"
#include <cassert>
#include <fstream>
enum class Screen{Title,Play,Paused,Upgrade,Promotion,Over,Victory,Puzzle,Rooms,Multiplayer};
static bool sandboxRun=false;
static int onlineSeat=-1;
#include "../../src/balance_client.hpp"
static unsigned nonce=0,posts=0,cancels=0;
static int status=-1;
static bool storeBalanceConsent(bool){return true;}
static void balanceNonce(uint32_t* out){out[0]=++nonce;}
static bool sendBalanceBatch(const std::string& data){assert(data.size()<=32768);++posts;return true;}
static int pollBalancePost(){return status;}
static void cancelBalancePost(){++cancels;}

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
 puts("Consent, guest privacy, couch offers, host ownership, damage, draft context, focus, bounds, retries and withdrawal passed.");
}
