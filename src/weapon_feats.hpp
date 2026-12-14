#pragma once
#include <cstdint>

// Combat records just the event. Only the single-player progression loop may
// turn it into an unlock. These bits are persisted, so append new feats at the end.
enum WeaponFeat {
 HammerTriple, Cannonball, RoyalGavel,
 SeatingPlan, BlindSide, FrontRow,
 BankJob, PartingGift, StraightLine,
 Rewind, RoundTrip, Trawl,
 ThreeDeep, Pinboard, LongShot,
 CutPower, JumpStart, LiveChain,
 Renovator, BlastRadius, QuietPlease,
 WeaponFeatCount
};
static constexpr uint32_t featBit(WeaponFeat feat){return 1u<<feat;}
static constexpr uint32_t weaponFeatMask=(1u<<WeaponFeatCount)-1;
static uint32_t pendingFeats=0;
static void performFeat(WeaponFeat feat){pendingFeats|=featBit(feat);}
