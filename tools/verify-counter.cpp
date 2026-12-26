#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void fresh(bool duo=false){
 coopActive=duo;
 start(Hammer,117);
 court.arrival=g.freeze=g.inv=0;
 for(Unit& unit:units)unit={};
}
static Unit& target(float x){
 auto& u=units[0];u={};
 u.x=g.x+x;u.z=g.z;u.hp=u.maxHp=12;
 return u;
}
static void give(Relic id){carriedRelics|=1u<<id;}
static int cardsInFlight(){
 return int(std::count_if(shots,shots+P,[](const Shot& s){return s.life>0;}));
}
int main(){
 sound=false;
 fresh();
 // Position bonuses stay mutually exclusive and the short-range hit sets up a slam.
 give(CounterKnuckle);give(CounterPunchDie);
 assert(!counterItemCompatible(LongglassItem));
 auto& u=target(1);
 damage(u,1,1,0,0,0);
 assert(u.hp==9&&u.vy>3);
 u.y=.6f;damage(u,1,1,0,0,0);
 assert(u.hp==4&&u.y==0&&u.vy==0);
 target(3);damage(u,1,1,0,0,0);assert(u.hp==11);
 fresh();give(CounterLongglass);assert(!counterItemCompatible(KnuckleItem));
 target(3);damage(u,1,1,0,0,0);assert(u.hp==8);
 damage(u,1,1,0,0,0);assert(u.hp==5);
 fresh();give(CounterSpine);target(1);
 hurtRook(u.x,u.z,1);assert(u.vy>3);
 fresh();give(CounterCatchSpring);cool[Hammer]=1;cool[Chair]=-.1f;
 const float before=g.hp;
 hurtRook(g.x+1,g.z,1);
 assert(g.hp==before&&guardTimer>0&&cool[Hammer]==0&&cool[Chair]==-.1f);
 fresh();give(CounterRatchet);
 for(int i=1;i<=6;++i){
  cool[Hammer]=1;target(1);damage(u,99,1,0,0,0);
  assert(cool[Hammer]==(i==6?0:1));
 }
 fresh();give(CounterReclaimer);--g.hp;
 guardTimer=3;cool[Hammer]=3;bomb.cooldown=5;applyRepair();
 assert(guardTimer==0&&cool[Hammer]==0&&bomb.cooldown==3);
 // One-weapon runs still get both effects. A rapid second seal cannot replace a live shell.
 fresh();give(CounterMortar);give(CounterExitStamp);
 creditSeal();
 assert(bomb.age==0&&cardsInFlight()>0&&!ranks[Bomb]&&!g.levels[Cards]);
 stepBomb(.2f);creditSeal();assert(bomb.age==.2f);
 int cards=cardsInFlight();stepBomb(.3f);
 assert(cardsInFlight()>cards&&!mastery.kills[Cards]&&!mastery.kills[BombSlot]);
 fresh();give(CounterChit);give(CounterMortar);ranks[Bomb]=1;
 bomb.cooldown=6;int old=marks;creditSeal();
 assert(bomb.cooldown==0&&bomb.age<0&&marks==old+8);
 // A seal and a repair on the same tick must preserve both Overclock hits.
 give(CounterReclaimer);ranks[Overclock]=1;--g.hp;
 assert(throwBomb({1,0}));stepBomb(.15f);
 creditSeal();applyRepair();
 assert(bomb.cooldown>0&&!throwBomb({-1,0}));
 target(0);u.x=bomb.target.x;u.z=bomb.target.y;
 stepBomb(.35f);int first=u.hp;
 assert(first>0&&first<12&&!throwBomb({-1,0}));
 stepBomb(.41f);
 assert(u.hp<first&&throwBomb({-1,0}));
 // A guest's seal must apply the guest's own loadout, then count once for the team.
 fresh(true);court.floor=4;--g.hp;--guestRook.hp;
 {GuestFighter guest;give(CounterLocket);give(CounterChit);give(CounterExitStamp);}
 const float hostHp=g.hp,guestHp=guestRook.hp;
 guestRook.x=g.x+.5f;guestRook.z=g.z;old=marks;
 drops.clear();leaveDrop(Loot::Seal,guestRook.x,guestRook.z);gather(.3f);
 assert(g.hp==hostHp&&guestRook.hp==guestHp+1&&court.seals==1&&marks==old+8);
 assert(cardsInFlight()==0);
 {GuestFighter guest;assert(cardsInFlight()>0);}
 puts("Counter synergies, single-weapon builds and co-op ownership passed.");
}
