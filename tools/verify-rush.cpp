#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void battle(PieceRole role){
 start(Hammer,117);roles[0]=role;court.arrival=0;g.freeze=0;
 const auto c=dungeon.roomWith(Dungeon::Role::Arena).center;
 g.x=Dungeon::center(c.x);g.z=Dungeon::center(c.z);
 for(auto& u:units)u={};
}
static Unit& enemy(int slot,float x,float z,int hp=8){
 auto& u=units[slot];u.x=g.x+x;u.z=g.z+z;u.hp=u.maxHp=hp;return u;
}
static void prime(){
 for(int i=0;i<3;i++)recordCapture();
 assert(pieceMove.rush.ready());
}
static void patterns(){
 for(int i=0;i<roleCount;i++){
  const auto role=PieceRole(i);battle(role);
  auto& r=pieceMove.rush;
  prime();r.advance(15);assert(r.ready());
  if(role!=PieceRole::Knight){
   castleCooldown=.1f;
   assert(!launchCastle({1,0})&&r.ready());
   castleCooldown=0;
  }
  assert(launchCastle({1,0})&&r.pending&&!r.ready());
  moveFighter(1.f/60,0,0);
  assert(r.pending==(role==PieceRole::Pawn||role==PieceRole::Knight||role==PieceRole::Fishguy));
  for(int j=0;j<60&&r.pending;j++)moveFighter(1.f/60,0,0);
  assert(!r.pending&&r.flare>0&&r.count>0);
  for(int j=0;j<r.count;j++){
   auto s=r.strokes[j];
   assert(dungeon.clear(s.a.x,s.a.y,s.b.x,s.b.y,.05f));
  }
  battle(role);castleDirection={1,0};
  auto& axis=enemy(0,1.8f,0);auto& diagonal=enemy(1,1.55f,1.55f);
  auto& corner=enemy(2,2.7f,1.23f);auto& summit=enemy(3,0,0);
  prime();r.commit();fireCrownRush();
  assert((axis.hp<8)==(role!=PieceRole::Bishop&&role!=PieceRole::Pawn));
  assert((diagonal.hp<8)==(role!=PieceRole::Rook&&role!=PieceRole::Knight));
  assert((corner.hp<8)==(role==PieceRole::Knight));
  assert(summit.hp==(role==PieceRole::Pawn?4:6));
  if(role==PieceRole::Fishguy){
   assert(r.count==5);
   for(int j=0;j<r.count;++j)assert(r.strokes[j].b.x>r.strokes[j].a.x);
  }
 }
}
static void charge(){
 battle(PieceRole::Rook);auto& r=pieceMove.rush;
 recordCapture();r.advance(CrownRush::interval+.01f);assert(!r.chain);
 prime();r.commit();
 for(int i=0;i<3;i++)enemy(i,1+i*.7f,0,1);
 fireCrownRush();
 assert(g.kills==7&&r.chain==0&&mastery.kills[0]==0&&castleChecks==0);
 r.advance(4);recordCapture();assert(r.chain==1);
 coopActive=true;resetPartner();
 {GuestFighter partner;assert(!pieceMove.rush.chain);prime();}
 assert(r.chain==1&&guestBuild.skill.rush.ready());
 advanceFloor();assert(!r.chain&&!guestBuild.skill.rush.chain);coopActive=false;
 battle(PieceRole::Rook);g.x=g.z=0;
 const auto wall=Dungeon::cell(Dungeon::tile,0);
 dungeon.floor[Dungeon::index(wall.x,wall.z)]=0;dungeon.rebuildClearance();
 auto& behind=enemy(0,1.9f,0);prime();r.commit();fireCrownRush();
 assert(behind.hp==8);
}
static void hands(){
 spoolUnlocked=true;
 for(int weapon=0;weapon<weaponKinds;weapon++)for(int seed=1;seed<64;seed+=2){
  start(weapon,seed);g.hp=seed%4==1?3:6;g.xp=g.goal;assert(advanceEarnedLevels());
  if(g.hp<=3)assert(offers[2]==Plating);
  assert(competingUpgrade(offers[0])>=0&&catalog[offers[0]].requires==weaponUpgradeIds[weapon]);
  assert(isWeaponUpgrade(offers[1])&&offers[1]!=weaponUpgradeIds[weapon]);
  assert(offers[2]==LoadedDice||offers[2]==Plating);
  const int banned=offers[0];banishedUpgrades.set(banned);
  assert(draft(0)&&offers[0]!=banned);
 }
}
int main(){
 sound=false;patterns();charge();hands();
 battle(PieceRole::Rook);profile.awards|=introSeen;
 show(Screen::Over);unlockCards.clear();
 assert(!offerNextPiece());profile.lifetime.captures=20;
 assert(offerNextPiece());invoke(nextPieceButton());
 assert(screen==Screen::Play&&roles[0]==PieceRole::Knight);
 puts("Crown Rush timing, 6 patterns, walls, recharge, co-op, 224 opening drafts and alternate retry passed.");
}
