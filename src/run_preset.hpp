#pragma once
#include <cstdint>

// Independent of Ascension, which still determines campaign length and
// progression. Fixed encounters and network games always use Classic.
enum class RunPreset : uint8_t { Classic, Hard, Brutal };
static RunPreset runPreset=RunPreset::Classic;
static constexpr const char* presetName(RunPreset p){
 return p==RunPreset::Classic?"CLASSIC":p==RunPreset::Hard?"HARD":"BRUTAL";
}
static constexpr int presetBrass(RunPreset p){return 25*int(p);}
static int repairInterval(){return runPreset==RunPreset::Classic?10:runPreset==RunPreset::Hard?12:15;}
static float waveRate(){return 1.f+.25f*int(runPreset);}
static float pursuitRate(){return 1.f+.11f*int(runPreset);}
