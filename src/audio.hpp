#pragma once
#include "recordings.hpp"
#include "kwietek_voice.hpp"
#include "victory_fanfare.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
#include <iterator>
enum Clip { HammerHit, ChairHit, CardThrow, Landing, Hurt, Wood, Bass, Tine, Reel, Stamp, FirstNote,
 Shutter=FirstNote+12, BoardMove, BoardReply, BoardMate, RepairPickup, SealPickup, IrisSlide,
 HammerDrive, ChairClang, CardCut, CardStick, CastleCue, AwardCue, RivetShotCue, RivetHitCue, DraftSlamCue, DraftCardCue, RoyalCardCue, DraftLockCue,
 CastleCheckCue, RookDamageCue, RookGuardCue, BossArriveCue, BossBreakCue,
 MintCashCue, RoomFindCue, TrialWinCue, SpoolImpactCue, MenuOpenCue, CeilingTing, CeilingTingAlt, BombBlastCue, ClownHornCue, MenuDetentCue, MinorLevelCue, ArcContactCue, AirPistonCue, SpringCatchCue, BankCutCue, CaptureSnapCue, CaptureScatterCue, RoyalShearCue, KwietekDemandCue, KwietekCollectionCue, VictoryFanfareCue, WhiteFreezeCue, DanceTauntCue, ClipCount };
static std::vector<float> clips[ClipCount];
static float cuePitch(int id){
 switch(id){
 case HammerHit:case HammerDrive:case ChairClang:case CardThrow:case CardCut:case CardStick:
 case Landing:case Reel:case CastleCue:case RivetShotCue:case RivetHitCue:case SpoolImpactCue:
 case CeilingTing:case CeilingTingAlt:case MenuDetentCue:case DraftCardCue:case ArcContactCue:
 case AirPistonCue:case SpringCatchCue:case CaptureSnapCue:case CaptureScatterCue:case BombBlastCue:
  break;
 default:return 1.f;
 }
 // Keep audio variation independent of the run's random seed.
 static uint32_t state=0x9E3779B9u;
 state^=state<<13;state^=state>>17;state^=state<<5;
 return .945f+.105f*float(state&255u)/255.f;
}
static constexpr int cueSamples(float milliseconds){
 return int(milliseconds*audioSampleRate/1000.f+.5f);
}
static size_t clipMilliseconds(int id){
 return (clips[id].size()*1000+audioSampleRate-1)/audioSampleRate;
}
// The bake tool stores mono IMA WAV blocks without the WAV container.
static void decodeCue(const uint8_t* data,int samples,std::vector<float>& out){
 constexpr int stepTable[]={
  7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,
  88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,
  598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,
  3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,
  12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767
 };
 constexpr int indexDelta[]={-1,-1,-1,-1,2,4,6,8};
 out.resize(samples);
 for(int n=0;n<samples;data+=256){
  int value=(int(data[0])|(int(data[1])<<8));if(value>=32768)value-=65536;
  int index=std::min(int(data[2]),88);
  out[n++]=value/32768.f;
  for(int j=0;j<504&&n<samples;++j){
   int nibble=(data[4+j/2]>>((j%2)*4))&15;
   int magnitude=nibble&7;
   int difference=((2*magnitude+1)*stepTable[index])>>3;
   value=std::clamp(value+(nibble&8?-difference:difference),-32768,32767);
   index=std::clamp(index+indexDelta[magnitude],0,88);
   out[n++]=value/32768.f;
  }
 }
}
static void decodeRecordings(){
 const uint8_t* data[]={hammerData,chairData,cardsData,landingData,hurtData,woodData,bassData,tineData,reelData,stampData};
 const int counts[]={hammerSamples,chairSamples,cardsSamples,landingSamples,hurtSamples,woodSamples,
  bassSamples,tineSamples,reelSamples,stampSamples};
 for(int n=0;n<FirstNote;n++)decodeCue(data[n],counts[n],clips[n]);
 decodeCue(bombBlastData,bombBlastSamples,clips[BombBlastCue]);
 float blastLow=0;
 for(float& sample:clips[BombBlastCue]){
  blastLow+=(sample-blastLow)*.24f;
  const float filtered=.24f*sample+.76f*blastLow;
  sample=filtered/(1.f+.42f*std::abs(filtered));
 }
 decodeCue(clownHornData,clownHornSamples,clips[ClownHornCue]);
 decodeCue(iceCrackData,iceCrackSamples,clips[WhiteFreezeCue]);
 auto decodeLowRate=[](const uint8_t* encoded,int count,int cue){
  std::vector<float> speech;
  decodeCue(encoded,count,speech);
  auto& sound=clips[cue];
  constexpr int ratio=audioSampleRate/8000;
  sound.resize(speech.size()*ratio);
  for(size_t i=0;i<speech.size();++i){
   const float from=speech[i],to=speech[std::min(i+1,speech.size()-1)];
   for(int sub=0;sub<ratio;++sub)
    sound[i*ratio+sub]=from+(to-from)*sub/ratio;
  }
 };
 decodeLowRate(kwietekVoice0,kwietekVoice0Samples,KwietekDemandCue);
 decodeLowRate(kwietekVoice1,kwietekVoice1Samples,KwietekCollectionCue);
 decodeLowRate(victoryFanfareData,victoryFanfareSamples,VictoryFanfareCue);

 // Pitch-shift the recorded chip tap for pickup and achievement cues.
 constexpr float hz[]={110,130.81f,146.83f,164.81f,174.61f,196,220,261.63f,293.66f,329.63f,349.23f,392};
 for(int n=0;n<12;n++){
  const auto& original=clips[Tine];auto& dest=clips[FirstNote+n];
  float rate=hz[n]/187.f;dest.resize(size_t((original.size()-1)/rate));
  for(size_t i=0;i<dest.size();i++){
   float phase=i*rate;size_t j=size_t(phase);
   dest[i]=original[j]+(original[j+1]-original[j])*(phase-j);
  }
 }
 // Two short curtain clicks, cut from the recorded latch and wood block.
 auto& shutter=clips[Shutter];shutter.assign(cueSamples(130),0.f);
 const int clickLength=cueSamples(30),clickGap=cueSamples(41.875f),tailLength=cueSamples(50);
 for(int i=0;i<clickLength;i++){
  float fade=1.f-float(i)/clickLength;
  shutter[i]=clips[Stamp][i]*fade;
  shutter[clickGap+i]=clips[Wood][i]*.56f*fade;
 }
 for(int i=0;i<tailLength;i++)shutter[cueSamples(80)+i]=clips[Reel][i]*.08f*(1.f-float(i)/tailLength);

 // Build layered cues from short cuts of the recorded PCM.
 auto layer=[](int target,int source,float delayMs,float lengthMs,float speed,float gain){
  int delay=cueSamples(delayMs),length=cueSamples(lengthMs);
  auto& dst=clips[target];
  const auto& src=clips[source];
  dst.resize(std::max(dst.size(),size_t(delay+length)));
  for(int i=0;i<length;i++){
   float at=i*speed;
   size_t j=size_t(at);
   if(j+1>=src.size())break;
   float fade=std::min(1.f,float(length-i)/cueSamples(10));
   dst[delay+i]+=(src[j]+(src[j+1]-src[j])*(at-j))*gain*fade;
  }
 };
 layer(BoardMove,Wood,0,55,1.26f,.80f);
 layer(BoardMove,Stamp,10,45,1.44f,.24f);
 layer(BoardReply,Stamp,0,77.5f,.68f,.65f);
 layer(BoardReply,Wood,15.625f,48.75f,.77f,.36f);
 layer(BoardMate,Bass,0,131.25f,.83f,.52f);
 layer(BoardMate,FirstNote+8,5.625f,118.75f,1.f,.65f);
 layer(BoardMate,FirstNote+11,61.25f,116.25f,1.f,.44f);
 layer(RepairPickup,Wood,0,33.75f,1.55f,.34f);
 layer(RepairPickup,FirstNote+7,10.625f,93.125f,1.f,.63f);
 layer(SealPickup,Stamp,0,61.25f,1.12f,.62f);
 layer(SealPickup,FirstNote+9,17.5f,113.75f,.91f,.38f);
 layer(IrisSlide,Reel,0,68.125f,1.36f,.42f);
 layer(IrisSlide,Wood,36.875f,50,.82f,.42f);
 layer(HammerDrive,HammerHit,0,159,.94f,.87f);
 layer(HammerDrive,Bass,0,112,1.06f,.61f);
 layer(HammerDrive,ChairHit,4,66,.85f,.28f);
 layer(HammerDrive,Reel,36,65,1.15f,.23f);
 layer(ChairClang,ChairHit,0,92,1.19f,.86f);
 layer(ChairClang,Wood,0,44,1.11f,.36f);
 layer(ChairClang,Reel,5,60,1.20f,.34f);
 layer(CardCut,CardThrow,0,77.5f,1.47f,.67f);
 layer(CardCut,CardThrow,19,46,.93f,.20f);
 layer(CardStick,Wood,0,38.125f,1.55f,.52f);
 layer(CardStick,Stamp,1.5f,31.875f,1.74f,.24f);
 layer(CastleCue,CardThrow,0,80,1.22f,.64f);
 layer(CastleCue,Wood,18,56.25f,.98f,.38f);
 layer(AwardCue,FirstNote+5,0,105,1.f,.46f);
 layer(AwardCue,FirstNote+9,77,125,1.f,.58f);
 layer(RivetShotCue,Reel,0,45,1.46f,.72f);
 layer(RivetShotCue,Stamp,0,41,1.32f,.78f);
 layer(RivetShotCue,Bass,2,54,1.40f,.48f);
 layer(RivetHitCue,ChairHit,0,62,1.20f,.75f);
 layer(RivetHitCue,Wood,0,32,1.55f,.52f);
 // Keep each transient distinct using cuts of the recorded latches, stamps,
 // wood, metal and casino chips from the same CC0 sound bank.
 layer(DraftSlamCue,Bass,0,147,.88f,.95f);
 layer(DraftSlamCue,HammerHit,1,86,1.02f,.60f);
 layer(DraftSlamCue,Wood,7,31,1.19f,.60f);
 layer(DraftSlamCue,Reel,22,78,.92f,.27f);
 layer(DraftCardCue,CardThrow,0,38,1.35f,.48f);
 layer(DraftCardCue,Stamp,11,45,1.35f,.81f);
 layer(RoyalCardCue,DraftCardCue,0,60,.93f,1.f);
 layer(RoyalCardCue,Tine,7,145,1.17f,.83f);
 layer(RoyalCardCue,Wood,0,33,.93f,.37f);
 layer(DraftLockCue,Reel,0,61,1.12f,.64f);
 layer(DraftLockCue,Wood,0,38,.85f,.68f);
 layer(DraftLockCue,Tine,27,105,1.24f,.45f);
 layer(CastleCheckCue,ChairHit,0,100,.87f,.82f);
 layer(CastleCheckCue,Reel,5,45,1.43f,.50f);
 layer(CastleCheckCue,Wood,0,38,1.37f,.40f);
 layer(RookDamageCue,Hurt,0,130,.86f,.86f);
 layer(RookDamageCue,Bass,0,97,1.08f,.52f);
 layer(RookDamageCue,Wood,3,44,1.04f,.37f);
 // A sharp fracture followed by two small chips, with a short guard clang underneath.
 layer(RookGuardCue,Wood,0,45,1.58f,.73f);
 layer(RookGuardCue,Stamp,3,33,1.34f,.65f);
 layer(RookGuardCue,Reel,8,90,1.10f,.42f);
 layer(RookGuardCue,WhiteFreezeCue,13,108,1.45f,.40f);
 layer(RookGuardCue,Tine,64,43,1.41f,.19f);
 layer(BossArriveCue,Bass,0,240,.74f,.85f);
 layer(BossArriveCue,Reel,28,101,.72f,.66f);
 layer(BossArriveCue,HammerHit,49,135,.81f,.46f);
 // The collar shears, then two separated masses strike the floor.
 layer(RoyalShearCue,Reel,0,66,.77f,.61f);
 layer(RoyalShearCue,ChairHit,0,112,.70f,.74f);
 layer(RoyalShearCue,Bass,18,168,.69f,.63f);
 layer(RoyalShearCue,HammerHit,105,98,.86f,.53f);
 layer(RoyalShearCue,Stamp,183,77,.82f,.35f);
 layer(BossBreakCue,HammerHit,0,134,.94f,.66f);
 layer(BossBreakCue,ChairHit,12,100,.84f,.72f);
 layer(BossBreakCue,Tine,47,158,.74f,.56f);
 layer(MintCashCue,Stamp,0,58,1.34f,.78f);
 layer(MintCashCue,Tine,6,109,1.36f,.61f);
 layer(MintCashCue,Tine,36,125,.92f,.53f);
 layer(RoomFindCue,Reel,0,56,1.10f,.46f);
 layer(RoomFindCue,CardThrow,10,57,1.15f,.59f);
 layer(RoomFindCue,Tine,39,103,.90f,.45f);
 layer(TrialWinCue,Bass,0,134,1.08f,.61f);
 layer(TrialWinCue,Tine,1,108,1.15f,.73f);
 layer(TrialWinCue,Tine,46,129,1.53f,.52f);
 layer(SpoolImpactCue,Reel,0,60,1.39f,.64f);
 layer(SpoolImpactCue,ChairHit,3,56,1.52f,.59f);
 layer(MenuDetentCue,Reel,0,27,1.71f,.55f);
 layer(MenuDetentCue,Wood,0,18,1.50f,.25f);
 layer(MinorLevelCue,Reel,0,28,1.60f,.48f);
 layer(MinorLevelCue,FirstNote+7,13,83,1.10f,.42f);
 layer(MenuOpenCue,CardThrow,0,52,.84f,.51f);
 layer(MenuOpenCue,Reel,5,68,1.25f,.53f);
 // Use two very short contacts from the recorded mechanical latch and
 // soften the strike with a little of the higher chip-tap resonance.
 layer(CeilingTing,Reel,0,55,1.44f,.67f);
 layer(CeilingTing,Tine,3,81,1.37f,.32f);
 layer(CeilingTingAlt,Reel,0,53,1.60f,.64f);
 layer(CeilingTingAlt,Tine,3,77,1.51f,.30f);
 // The lance uses a fluttering contact cut from the recorded reel. The
 // second tap carries less bass so a sustained lock leaves room for combat.
 for(int i=0;i<4;i++)layer(ArcContactCue,Reel,8.f*i,13.f,1.63f-.12f*i,.38f-.064f*i);
 layer(ArcContactCue,Tine,3.f,81.f,1.58f,.26f);
 layer(AirPistonCue,CardThrow,0,66,.78f,.52f);
 layer(AirPistonCue,Reel,7,28,1.37f,.33f);
 layer(SpringCatchCue,Reel,0,32,.84f,.45f);
 layer(SpringCatchCue,Stamp,19,26,1.61f,.41f);
 layer(BankCutCue,CardThrow,0,43,1.64f,.48f);
 layer(BankCutCue,Tine,9,47,1.75f,.39f);
 // A piece separates on the dry crack. The off-beat taps are the loose
 // fragments landing, distinct from the weapon striking at the same instant.
 layer(CaptureSnapCue,Wood,0,31,1.76f,.72f);
 layer(CaptureSnapCue,Stamp,5,21,1.49f,.43f);
 layer(CaptureSnapCue,Tine,37,43,1.78f,.34f);
 layer(CaptureScatterCue,CaptureSnapCue,0,80,1.f,.88f);
 layer(CaptureScatterCue,ChairHit,20,45,1.28f,.42f);
 layer(CaptureScatterCue,Wood,57,38,1.04f,.46f);
 layer(CaptureScatterCue,Tine,89,55,1.34f,.31f);
 for(int id:{CeilingTing,CeilingTingAlt}){
  float low=0;
  for(float& sample:clips[id]){
   low+=(sample-low)*.105f;
   sample-=low*.78f;
  }
 }
}
