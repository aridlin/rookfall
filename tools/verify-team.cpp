#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void setupTeam(){
 coopActive=true;
 start(Hammer,117);
 court.arrival=g.freeze=guestRook.freeze=0;
 guestRook.x=g.x+.5f;guestRook.z=g.z;
}
static void frames(int n){while(n-->0)stepTeam(1.f/60);}
static Button firstRelicCard(){
 clearUi();buttons.clear();panel();
 assert(!buttons.empty()&&buttons.front().id==0);
 return buttons.front();
}
static void crownDraft(){
 for(int first:{0,1}){
  setupTeam();
  onlineSeat=1-first;networkCoop=true;roomLoadouts=3;
  ranks[Boots]=1;guestBuild.ranks[Spring]=1;
  guestBuild.relics=1u<<LongStep;
  court.seed=ClockSpring<<8;
  court.summoned=court.defeated=true;
  show(Screen::Play);
  drops.push_back({Loot::Crown,guestRook.x,guestRook.z,crownSettleTime,0});
  tickRoomGame();
  assert(screen==Screen::Promotion&&teamTrade.open());
  assert(royalHands[0][1]==LongStep&&royalHands[1][1]==QuietBell);
  assert(royalSeat()==onlineSeat&&royalHands[royalSeat()][0]==ClockSpring);
  const auto before=firstRelicCard();
  // A raw digit and navigation key sent before the crown arrived are stale.
  applyRoomAction(0,1,6,1);applyRoomAction(0,1,3,1);
  assert(focused==0&&!coopDraftSeat&&!onlineRoyalPicked&&!carriedRelics);
  focused=hovered=pointerPress=0;
  applyRoomAction(first,2,0,0);
  assert(!teamTrade.open()&&onlineRoyalPicked==(1u<<first)&&onlineRoyalReady());
  assert(royalHands[first][0]==ClockSpring&&royalHands[royalSeat()][0]==ClockSpring);
  const auto after=firstRelicCard();
  assert(before.y==after.y&&before.x==after.x&&pointerPress==0);
  applyRoomAction(first,2,1,0); // A second click must not award another relic.
  applyRoomAction(onlineSeat,2,0,0);
  assert(onlineRoyalPicked==3&&irisDuration>0);
  assert(carriedRelics==(1u<<ClockSpring)&&guestBuild.relics==((1u<<ClockSpring)|(1u<<LongStep)));
  while(irisDuration>0)tickRoomGame();
  assert(screen==Screen::Play&&court.floor==2);
 }
 onlineSeat=-1;networkCoop=false;
 setupTeam();
 court.seed=ClockSpring<<8;guestBuild.relics=1u<<QuietBell;g.mode=5;
 show(Screen::Promotion);
 invoke(0);
 assert(royalSeat()==1&&royalHands[royalSeat()][1]==LongStep);
 invoke(1);
 while(irisDuration>0)tickFrame(.1f);
 assert(screen==Screen::Play&&carriedRelics==(1u<<ClockSpring));
 assert(guestBuild.relics==((1u<<LongStep)|(1u<<QuietBell))&&pickedIcon==UpgradeCount+LongStep);
 setupTeam();
 g.hp=guestRook.hp=2;
 guestBuild.relics=1u<<AmberVial;
 advanceFloor();
 assert(g.hp==3&&guestRook.hp==5);
 guestRook.hp=0;
 advanceFloor();
 assert(g.hp==4&&guestRook.hp==court.maxHP()*.5f);
}
int main(){
 sound=false;
 setupTeam();
 assert(launchCastle({1,0}));
 frames(8);
 {GuestFighter fighter;assert(launchCastle({-1,0}));}
 float host=castleCooldown,guest=guestBuild.castleCooldown;
 frames(2);
 assert(castleCooldown==host*.6f&&guestBuild.castleCooldown==guest*.6f);
 assert(teamPlay.event==TeamPlay::Tandem);
 setupTeam();
 assert(launchCastle({1,0}));
 frames(16);
 {GuestFighter fighter;assert(launchCastle({-1,0}));}
 host=castleCooldown;frames(1);assert(castleCooldown==host);
 setupTeam();
 auto& u=units[0];u={};u.hp=20;
 auto hit=[&](bool second){GuestFighter fighter(second);damage(u,1,0,0,0,0);};
 hit(false);hit(false);assert(u.hp==18);
 hit(true);assert(u.hp==15);
 hit(false);hit(true);assert(u.hp==13);
 frames(80);hit(false);frames(30);hit(true);assert(u.hp==11);
 u.hp=0;frames(1);assert(teamPlay.tags[0].remaining==0);
 setupTeam();
 guestRook.hp=0;frames(60);
 guestRook.x=g.x+2;frames(1);assert(teamPlay.rescue==0);
 guestRook.x=g.x+.5f;frames(45);++court.hits;frames(1);
 assert(teamPlay.rescue==0);
 frames(85);assert(guestRook.hp==0);
 frames(5);assert(guestRook.hp==3&&guestRook.inv>1);
 g.hp=0;frames(90);assert(g.hp==3&&teamPlay.rescued==3);
 guestRook.hp=0;frames(100);assert(guestRook.hp==0);
 advanceFloor();assert(!teamPlay.rescued);
 setupTeam();guestRook.hp=g.hp=0;frames(100);assert(!g.hp&&!guestRook.hp);
 setupTeam();
 ranks[Boots]=1;guestBuild.ranks[Spring]=1;
 guestBuild.ranks[Overclock]=1;
 onlineSeat=0;networkCoop=true;
 show(Screen::Promotion,0);assert(!teamTrade.open());
 guestBuild.ranks[Overclock]=0;
 show(Screen::Promotion,0);assert(teamTrade.open());
 int rev=teamTrade.revision;
 applyRoomAction(0,11,1,rev);applyRoomAction(0,11,1,rev);
 assert(teamTrade.accepted==1&&!teamTrade.done);
 applyRoomAction(1,11,0,rev);assert(!teamTrade.accepted);
 applyRoomAction(1,11,1,rev);assert(!teamTrade.accepted);
 applyRoomAction(1,11,1,rev+1);applyRoomAction(0,11,1,rev+1);
 assert(teamTrade.done&&ranks[Boots]==0&&ranks[Spring]==1);
 assert(guestBuild.ranks[Boots]==1&&guestBuild.ranks[Spring]==0);
 onlineSeat=-1;networkCoop=false;
 show(Screen::Promotion,0);invoke(4);
 assert(teamTrade.done&&ranks[Boots]==1&&guestBuild.ranks[Spring]==1);
 guestBuild.ranks[Spring]=1;guestBuild.ranks[Boots]=0;guestBuild.ranks[Overclock]=1;
 show(Screen::Promotion,0);assert(!teamTrade.open());
 ranks[Spring]=2;
 show(Screen::Promotion,0);assert(teamTrade.open());
 crownDraft();
 puts("Team damage, tandem, rescues, trades and local/online Crown picks passed.");
}
