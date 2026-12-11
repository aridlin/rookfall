#pragma once

// Keep the original kind values stable in saves and the legacy telemetry bins.
enum VariantKind { SweeperKind=5, MortarKind, BellKind };
struct VariantAttack { float wind, flash, recovery, minRange, maxRange, speed; };
static constexpr VariantAttack variantAttacks[]={
 {.69f,.30f,1.52f,.75f,2.42f,1.43f}, // sweeps a wide forward sector
 {.86f,.24f,1.90f,2.45f,6.20f,.88f}, // marks a circle where the player stands
 {.66f,.26f,1.70f,.45f,2.35f,1.26f}, // rings its bell in every direction
};
static constexpr float sweeperReach=2.78f,sweeperHalfArc=1.02f;
static constexpr float mortarRadius=1.30f,bellRadius=2.64f;
static bool variantKind(float kind){return kind==SweeperKind||kind==MortarKind||kind==BellKind;}
static const VariantAttack& variantAttack(int kind){return variantAttacks[kind-SweeperKind];}
static int legacyEnemyKind(float kind){
 return kind==SweeperKind?3:kind==MortarKind?1:kind==BellKind?0:int(kind);
}
