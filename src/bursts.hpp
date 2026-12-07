#pragma once

enum class BurstKind { Steel, Heavy, Shatter, Repair, Royal, Check, Hurt, Dust,
 Ram, Fold, Fork, Snare, Staple, ShortCircuit, Bellows, CrownBreak, Seal, Guard };
struct BurstStyle { float lifetime,travel,streak,dust; int rays; };
static constexpr BurstStyle burstStyles[]={
 {.19f,.86f,.21f,0,6}, {.39f,1.34f,.38f,1.53f,12},
 {.45f,1.52f,.29f,1.12f,12}, {.49f,.85f,.24f,0,8},
 {.62f,1.92f,.40f,1.60f,14}, {.35f,1.25f,.40f,1.10f,10},
 {.24f,1.04f,.31f,0,8}, {.32f,.92f,.14f,1.13f,5},
 // Illustrated bursts have their own shapes; they do not emit loose particles.
 {.28f}, {.26f}, {.23f}, {.29f}, {.44f}, {.30f}, {.28f}, {.52f}, {.44f}, {.38f}
};
struct WorldBurst {
 vec3 point{};
 vec2 bias{};
 BurstKind kind=BurstKind::Steel;
 float age=10;
 unsigned seed=0;
};
static std::array<WorldBurst,20> worldBursts{};
static unsigned nextWorldBurst=0;
static void resetBursts(){worldBursts={};nextWorldBurst=0;}
static void emitBurst(BurstKind kind,float x,float y,float z,vec2 bias={}){
 unsigned sequence=nextWorldBurst++;
 worldBursts[sequence%worldBursts.size()]={{x,y,z},bias,kind,0,sequence};
}
static void ageBursts(float step){
 for(auto& burst:worldBursts){
  if(burst.age<burstStyles[int(burst.kind)].lifetime)burst.age+=step;
 }
}
