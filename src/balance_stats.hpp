#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <vector>

// The recorder lives outside Run and the room replay state. Simulation hooks
// have no side effects on the game or its random stream.
namespace balance {
using Clock=std::chrono::steady_clock;
struct Hand {
 int level=0,at=0,build=0;
 uint32_t relics=0;
 int decision=0,action=3,selected=-1,seat=0;
 std::array<std::array<int,3>,3> cards{};
 uint64_t held=0,eligible=0;
};
enum EnemyStat { PawnEnemy, BishopEnemy, SentryEnemy, HopperEnemy, PinBishopEnemy,
 EliteBishopEnemy, EliteSentryEnemy, IronKingEnemy, RegentEnemy, ArbiterEnemy, GatekeeperEnemy,
 HollowKnightEnemy, KwietekEnemy, SweeperEnemy, MortarEnemy, BellEnemy, EnemyStatCount };
// Keep the 16-entry field journal layout fixed. The recording is a bonus
// opponent with no bestiary page and only appears in the extended wire row.
constexpr int RecordingEnemy=EnemyStatCount;
struct Floor {
 double active=0,paused=0,menu=0,boss=0;
 int xp=0,castles=0,checks=0,healed=0,minHp=2147483647;
 std::array<int,2> pressure{};
 std::array<int,8> damage{},bossDamage{},kills{};
 std::array<int,5> enemies{};
 std::array<int,7> received{};
 // Per variant, HP lost by the enemy, HP lost by the party, and defeats.
 std::array<std::array<int,3>,EnemyStatCount+1> enemyCombat{};
 std::vector<std::array<int,3>> levels;
 std::vector<Hand> hands;
};
static Floor floor;
// Shared-world counters run only on the host. A consenting room guest records choices independently.
static bool active=false,recording=false,guestOnly=false;
static double elapsed=0,previousLevel=0;
static void (*flush)(const char*)=nullptr;

static int millis(double seconds){
 return int(std::min(2147483647.,std::max(0.,seconds*1000.+.5)));
}
static void add(int& total,int count){
 total=int(std::min<int64_t>(INT32_MAX,int64_t(total)+count));
}
static void hit(int source,int kind,int amount,int health,int variant=-1){
 if(!recording)return;
 const int effective=std::min(amount,health);
 add(floor.damage[source],effective);
 auto& combat=floor.enemyCombat[variant>=0?variant:kind];
 add(combat[0],effective);
 if(kind==4)add(floor.bossDamage[source],effective);
 if(amount>=health){
  ++floor.kills[source];++floor.enemies[kind];++combat[2];
 }
}
static void gainedXp(int amount){if(recording)add(floor.xp,amount);}
static void heal(float& hp,float next){if(recording)add(floor.healed,std::max(0,int(next-hp)));hp=next;}
static void received(int source,int amount,int variant=-1){
 if(!recording)return;
 add(floor.received[source],amount);
 if(variant>=0)add(floor.enemyCombat[variant][1],amount);
}
}
static void balanceLevel(int achieved,int upgrade){
 if(!balance::active)return;
 using namespace balance;
 if(balance::floor.levels.size()>=64)flush("partial");
 balance::floor.levels.push_back({achieved,previousLevel<0?-1:millis(elapsed-previousLevel),upgrade});
 previousLevel=elapsed;
}
