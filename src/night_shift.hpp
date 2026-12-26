#pragma once

// The camera stores the defeated build and a short movement trace, never inputs or
// screen captures. The archive belongs to the active save slot.
struct LostBuild {
 // Last three bytes of the original 64-byte rank area are reserved on
 // disk. Old readers copy them but never index them as upgrades.
 uint8_t rank[61]{},activePreset=0,recordedVisitor=0,activeVisitor=0;
 uint8_t finish[7]{},skin=0,role=0,floor=0,primary=0,level=0;
 uint32_t relics=0;
 // Last 3.2 seconds at 10 Hz. Coordinates relative to the final impact.
 struct Sample {int8_t x,z,attackerX,attackerZ;};
 Sample trace[32]{};
 uint8_t frames=0,padding[3]{};
};
static_assert(UpgradeCount<=61&&weaponKinds==7&&sizeof(LostBuild)==212);
static_assert(offsetof(LostBuild,finish)==64);
// RFP9 clients before the crossover reject any role past Queen. Expose
// a playable Rook to them. Never attach the active-role marker to a
// profile's ghost: that ghost can be copied into an unrelated new run.
static constexpr uint8_t fishVisitor=0xf5;
static void storeVisitors(LostBuild& tape,PieceRole active=PieceRole::Rook){
 tape.activeVisitor=active==PieceRole::Fishguy?fishVisitor:0;
 tape.recordedVisitor=tape.role==uint8_t(PieceRole::Fishguy)?fishVisitor:0;
 if(tape.recordedVisitor)tape.role=uint8_t(PieceRole::Rook);
}
static bool loadVisitors(LostBuild& tape){
 const bool fish=tape.activeVisitor==fishVisitor;
 if(tape.recordedVisitor==fishVisitor&&tape.role==uint8_t(PieceRole::Rook))
  tape.role=uint8_t(PieceRole::Fishguy);
 tape.activeVisitor=tape.recordedVisitor=0;
 return fish;
}
enum StoryClue : uint32_t {
 Signed=1, Named=2, Witness=4, Judgement=8, RegisterFound=16, PowerFound=32,
 WhiteHeard=64, Transmission=128, Released=256, Proved=512
};
struct BlackHistory {
 LostBuild lost{};
 uint32_t clues=0;
 uint8_t lastDeal=0,result=0,visits=0,reserved=0;
};
static_assert(sizeof(BlackHistory)==220);
enum class Disturbance:uint8_t { Quiet,Blackout,Lockdown,Mutiny,Flood,Fallen };
enum CellFlags:uint8_t { Signal=1, BoothOpen=2 };
// Starts are charged when the first line appears, never when paging or trading.
enum BlackTopic : uint32_t {
 RefusalTopic=1, ReplyTopic=2, IdentityTopic=4, WhiteTopic=8,
 AlbinoTopic=16, GreetingTopic=32, JokeTopic=64, HistoryTopic=128, BusinessTopic=256
};
struct BlackTalkState {
 static constexpr float interval=12.f;
 uint32_t heard=0;
 float wait=0;
 bool full()const{return (heard&(heard-1))!=0;}
 bool ready()const{return !full()&&wait<=0;}
 bool take(BlackTopic topic){
  if(!ready()||(heard&topic))return false;
  heard|=topic;wait=full()?0:interval;return true;
 }
 bool valid()const{
  uint32_t rest=heard&(heard-1);
  return heard<512&&!(rest&(rest-1))&&wait>=0&&wait<=interval&&(heard||wait==0);
 }
};
struct NightShift {
 uint8_t campaign=0,refused=0,met=0,paid=0;
 uint8_t spent=0,transmitted=0,played=0,cellFlags=0;
 Disturbance event{};
 uint8_t echoSlot=0,weapon=0,won=0;
 float age=0;
 LostBuild tape{};
};
static_assert(sizeof(NightShift)==228);
struct NightState : NightShift {
 BlackTalkState talks{};
 bool tradedHere=false,mateSolved=false,bare=false;
};
static NightState night;
// The foundry switch can affect the next playable floor, even across a debt interlude.
enum class PowerMode : uint8_t { Normal, Cut, Overdrive };
struct Consequences {
 PowerMode power{};
 uint8_t ally=0;
 vec2 at{};
 float cooldown=0,flash=0,heading=0,changedAt=0;
 vec2 hit{};
};
static Consequences consequences;
static bool isEcho(int slot){return night.echoSlot&&night.echoSlot==slot+1;}
static bool validLostBuild(const LostBuild& b){
 for(int i=0;i<UpgradeCount;i++)if(!stackingRank(i)&&b.rank[i]>catalog[i].cap)return false;
 return b.frames<=32&&b.skin<10&&b.role<roleCount&&b.primary<weaponKinds&&(!b.floor||b.rank[weaponUpgradeIds[b.primary]]);
}
static bool activeEvent(Disturbance e){
 return night.event==e&&night.age>=3.f&&night.age<33.f;
}
static float floodStage(){
 return activeEvent(Disturbance::Flood)?std::min({1.f,(night.age-3.f)*.21f,(33.f-night.age)*.52f}):0.f;
}
static bool risingWater(int x,int z){
 // Dry service walks form continuous crossing paths between flooded tiles.
 return x%4!=0&&z%4!=0&&dungeon.open(x,z);
}
static float shutterPhase(){return std::fmod(std::max(0.f,night.age-3.f),6.f);}
static bool shuttersDown(){return activeEvent(Disturbance::Lockdown)&&shutterPhase()<3.35f;}
static bool threshold(int a,int b){
 return dungeon.roomAt[a]!=dungeon.roomAt[b]&&(dungeon.roomAt[a]<0||dungeon.roomAt[b]<0);
}
static bool crossesShutter(float x,float z,float X,float Z){
 if(!shuttersDown())return false;
 auto a=Dungeon::cell(x,z),b=Dungeon::cell(X,Z);
 return dungeon.open(a.x,a.z)&&dungeon.open(b.x,b.z)&&threshold(Dungeon::index(a.x,a.z),Dungeon::index(b.x,b.z));
}
