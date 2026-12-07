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
struct Floor {
 double active=0,paused=0,menu=0,boss=0;
 int xp=0,castles=0,checks=0,healed=0,minHp=2147483647;
 std::array<int,2> pressure{};
 std::array<int,8> damage{},bossDamage{},kills{};
 std::array<int,5> enemies{};
 std::array<int,7> received{};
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
static void hit(int source,int kind,int amount,int health){
 if(!recording)return;
 const int effective=std::min(amount,health);
 add(floor.damage[source],effective);
 if(kind==4)add(floor.bossDamage[source],effective);
 if(amount>=health){
  ++floor.kills[source];++floor.enemies[kind];
 }
}
static void gainedXp(int amount){if(recording)add(floor.xp,amount);}
static void heal(float& hp,float next){if(recording)add(floor.healed,std::max(0,int(next-hp)));hp=next;}
static void received(int source,int amount){if(recording)add(floor.received[source],amount);}
}
static void balanceLevel(int achieved,int upgrade){
 if(!balance::active)return;
 using namespace balance;
 if(balance::floor.levels.size()>=64)flush("partial");
 balance::floor.levels.push_back({achieved,previousLevel<0?-1:millis(elapsed-previousLevel),upgrade});
 previousLevel=elapsed;
}
