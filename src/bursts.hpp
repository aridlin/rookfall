#pragma once

struct CritStamp {vec2 at{};int multiplier=0;float age=1;};
static CritStamp critStamp;
enum class BurstKind { Steel, Heavy, Shatter, Repair, Royal, Check, Hurt, Dust,
 Ram, Fold, Fork, Snare, Staple, ShortCircuit, Bellows, CrownBreak, Seal, Guard, SweepRelease, MortarImpact, BellRelease, PassSlash };
struct BurstStyle { float lifetime,travel,streak,dust; int rays; };
static constexpr BurstStyle burstStyles[]={
 {.19f,.86f,.21f,.45f,6}, {.39f,1.34f,.38f,1.53f,12},
 {.22f,.68f,.18f,.81f,4}, {.49f,.85f,.24f,0,8},
 {.62f,1.92f,.40f,1.60f,14}, {.35f,1.25f,.40f,1.10f,10},
 {.24f,1.04f,.31f,0,8}, {.32f,0,0,1.13f,0},
 // Illustrated bursts have their own shapes; they do not emit loose particles.
 {.28f}, {.26f}, {.23f}, {.29f}, {.44f}, {.30f}, {.28f}, {.52f}, {.44f}, {.38f},
 {.13f,.64f,.19f,0,4}, {.24f,.94f,.19f,.86f,7}, {.16f,.53f,.12f,0,4}, {.16f}
};
static float dustLifetime(const BurstStyle& style){return style.dust>0?.49f+.12f*style.dust:0.f;}
struct WorldBurst {
 vec3 point{};
 vec2 bias{};
 BurstKind kind=BurstKind::Steel;
 float age=10;
 unsigned seed=0;
 int weapon=-1;
};
// A hit-stop spans simulation ticks. Keep its contact until the renderer has
// actually shown a pose, including when a room replay advances several ticks.
static constexpr float hammerStop=.082f,hammerStampTime=.115f;
struct HammerContact {
 vec3 point{};
 vec2 direction{};
 float age=10.f;
 unsigned sequence=0;
 bool lethal=false,pending=false,cinematic=false;
};
static std::array<HammerContact,2> hammerContact{};
static unsigned nextHammerContact=0;
static std::array<WorldBurst,20> worldBursts{};
static unsigned nextWorldBurst=0;
static constexpr float chainRadius=1.65f;
static std::array<int,2> chainBudget{8,8};
struct ChainTrace {vec2 from{},to{};float age=1;};
static std::array<ChainTrace,16> chainTraces{};
static unsigned chainTraceIndex=0;
static void traceChain(vec2 from,vec2 to){
 chainTraces[chainTraceIndex++%chainTraces.size()]={from,to,0};
}
// Keep short-lived chip flights and a bounded trail of floor scars separate
// from the saved bomb craters. A busy room must not evict their hit cues.
struct FloorBlow {vec2 at{};float reach=0,age=0;unsigned generation=0;bool blast=false;};
static std::array<FloorBlow,24> floorBlows{};
static unsigned nextBlow=0;
static void strikeFloor(vec2 at,float reach,bool blast=false){
 floorBlows[nextBlow++%floorBlows.size()]={at,reach,0,dungeon.generation,blast};
}
static void resetBursts(){
 floorBlows={};nextBlow=0;
 critStamp={};chainTraces={};chainTraceIndex=0;chainBudget={8,8};worldBursts={};nextWorldBurst=0;hammerContact={};}
static void emitBurst(BurstKind kind,float x,float y,float z,vec2 bias={},int weapon=-1){
 unsigned sequence=nextWorldBurst++;
 worldBursts[sequence%worldBursts.size()]={{x,y,z},bias,kind,0,sequence,weapon};
}
static void ageBursts(float step){
 for(auto& blow:floorBlows)if(blow.reach&&blow.age<2)blow.age+=step;
 if(critStamp.age<1)critStamp.age+=step;
 for(auto& trace:chainTraces)if(trace.age<.26f)trace.age+=step;
 for(auto& contact:hammerContact)if(contact.age<hammerStampTime)contact.age+=step;
 for(auto& burst:worldBursts){
  const auto& style=burstStyles[int(burst.kind)];
  if(burst.age<std::max(style.lifetime,dustLifetime(style)))burst.age+=step;
 }
}
