#pragma once
#include "recordings.hpp"
#include "foley.hpp"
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
 MintCashCue, RoomFindCue, TrialWinCue, SpoolImpactCue, MenuOpenCue, CeilingTing, CeilingTingAlt, BombBlastCue, ClownHornCue, MenuDetentCue, MinorLevelCue, ArcContactCue, AirPistonCue, SpringCatchCue, BankCutCue, CaptureSnapCue, CaptureScatterCue, RoyalShearCue, KwietekDemandCue, KwietekCollectionCue, VictoryFanfareCue, WhiteFreezeCue, DanceTauntCue,
 SweepDraw, SweepCut, MortarLift, MortarDrop, BellLift, BellPeal, PinLock, PinSnap,
 IronTell, IronStrike, GlassTell, GlassCut, GateLift, GateSlam, HoofTell, HoofLand, ShardPickup, BombThrow, DoorLift, EchoHit, EvolveCue, PowerUpCue, PowerDownCue, ConvoyBell,
 Knock, Grit, Brush, Slab, Bronze, Hinge, Fan, Slide, Chink, Scatter, Stack, ClipCount };
static std::vector<float> clips[ClipCount];
static float cuePitch(int id){
 switch(id){
 case ShardPickup:case BombThrow:case DoorLift:case EchoHit:
 case SweepCut:case MortarDrop:case IronStrike:case GateSlam:case HoofLand:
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
 decodeCue(knockData,knockSamples,clips[Knock]);
 decodeCue(gritData,gritSamples,clips[Grit]);
 decodeCue(brushData,brushSamples,clips[Brush]);
 decodeCue(slabData,slabSamples,clips[Slab]);
 decodeCue(bronzeData,bronzeSamples,clips[Bronze]);
 decodeCue(hingeData,hingeSamples,clips[Hinge]);
 decodeCue(fanData,fanSamples,clips[Fan]);
 decodeCue(slideData,slideSamples,clips[Slide]);
 decodeCue(chinkData,chinkSamples,clips[Chink]);
 decodeCue(scatterData,scatterSamples,clips[Scatter]);
 decodeCue(stackData,stackSamples,clips[Stack]);
 decodeCue(bombBlastData,bombBlastSamples,clips[BombBlastCue]);
 float blastLow=0;
 for(float& sample:clips[BombBlastCue]){
  blastLow+=(sample-blastLow)*.24f;
  const float filtered=.24f*sample+.76f*blastLow;
  sample=filtered/(1.f+.42f*std::abs(filtered));
 }
 // The pressure ring dissipates after 480 ms. Leave a short debris tail.
 auto& blast=clips[BombBlastCue];
 blast.resize(cueSamples(630));
 for(int i=cueSamples(180);i<int(blast.size());++i){
  const float tail=float(blast.size()-1-i)/cueSamples(450);
  blast[i]*=tail*tail;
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
 // Wood is the board, paper is motion, loose dice are falling pieces.
 // Keep the first strike dry so it aligns with the frame of contact.
 layer(BoardMove,Knock,0,97,1.31f,.65f);
 layer(BoardReply,Knock,0,134,.86f,.71f);
 layer(BoardMate,Slab,0,163,.91f,.69f);
 layer(BoardMate,Stack,44,138,.80f,.58f);
 layer(RepairPickup,Slide,0,102,.83f,.42f);
 layer(RepairPickup,Chink,22,93,1.11f,.62f);
 layer(SealPickup,Knock,0,84,1.2f,.47f);
 layer(SealPickup,Stack,12,120,.94f,.74f);
 layer(ShardPickup,Chink,0,55,1.22f,.64f);
 layer(IrisSlide,Slide,0,153,.82f,.66f);
 layer(IrisSlide,Hinge,83,74,1.11f,.39f);
 layer(HammerDrive,HammerHit,0,220,.83f,.79f);
 layer(HammerDrive,Slab,3,155,1.10f,.68f);
 layer(HammerDrive,Grit,32,158,1.27f,.32f);
 layer(EchoHit,Slab,0,184,.72f,.66f);
 layer(EchoHit,Grit,9,175,.83f,.45f);
 layer(ChairClang,Hinge,0,103,1.05f,.83f);
 layer(ChairClang,Bronze,4,210,.83f,.67f);
 layer(ChairClang,Knock,24,90,.98f,.38f);
 layer(CardCut,Fan,0,159,1.05f,.88f);
 layer(CardStick,Stamp,0,56,1.3f,.78f);
 layer(CardStick,Knock,2,70,1.42f,.44f);
 layer(CastleCue,Slide,0,175,.71f,.82f);
 layer(CastleCue,Brush,10,146,1.27f,.55f);
 layer(AwardCue,Stack,0,112,1.05f,.54f);
 layer(AwardCue,FirstNote+9,52,115,1.f,.63f);
 layer(RivetShotCue,Hinge,0,89,1.31f,.85f);
 layer(RivetShotCue,Bass,2,80,1.35f,.48f);
 layer(RivetHitCue,Slab,0,111,1.31f,.60f);
 layer(RivetHitCue,Chink,12,74,1.07f,.48f);
 layer(BombThrow,Brush,0,195,.84f,.74f);
 layer(BombThrow,Hinge,0,69,1.16f,.48f);
 layer(BombThrow,Grit,50,175,1.1f,.32f);
 layer(DraftSlamCue,Knock,0,157,.94f,.79f);
 layer(DraftSlamCue,Fan,2,144,1.03f,.59f);
 layer(DraftCardCue,Slide,0,83,1.46f,.64f);
 layer(DraftCardCue,Stamp,14,53,1.3f,.55f);
 layer(RoyalCardCue,DraftCardCue,0,90,.90f,.95f);
 layer(RoyalCardCue,Stack,12,125,.86f,.68f);
 layer(DraftLockCue,Knock,0,90,1.3f,.66f);
 layer(DraftLockCue,Stack,19,99,1.18f,.55f);
 layer(CastleCheckCue,Slab,0,146,.92f,.77f);
 layer(CastleCheckCue,Hinge,8,105,.83f,.46f);
 layer(CastleCheckCue,Knock,56,95,1.35f,.80f);
 layer(CastleCheckCue,Bronze,60,205,1.48f,.50f);
 layer(RookDamageCue,Hurt,0,182,.79f,.84f);
 layer(RookDamageCue,Bass,0,160,.87f,.62f);
 layer(RookDamageCue,Grit,9,186,.81f,.46f);
 layer(RookGuardCue,WhiteFreezeCue,0,180,1.23f,.58f);
 layer(RookGuardCue,Bronze,0,198,1.12f,.72f);
 layer(RookGuardCue,Scatter,33,160,1.28f,.47f);
 layer(DoorLift,Reel,0,133,.77f,.66f);
 layer(DoorLift,Grit,4,240,.68f,.61f);
 layer(DoorLift,Hinge,183,120,.87f,.61f);
 layer(BossArriveCue,DoorLift,0,435,.69f,.86f);
 layer(BossArriveCue,Bass,20,288,.74f,.79f);
 layer(RoyalShearCue,WhiteFreezeCue,0,173,.76f,.48f);
 layer(RoyalShearCue,Slab,28,192,.76f,.80f);
 layer(RoyalShearCue,HammerHit,137,198,.73f,.63f);
 layer(RoyalShearCue,Scatter,164,293,.76f,.74f);
 layer(BossBreakCue,RoyalShearCue,0,358,1.14f,.86f);
 layer(MintCashCue,Stack,0,145,.92f,.71f);
 layer(MintCashCue,Chink,49,121,.82f,.54f);
 layer(RoomFindCue,Fan,0,156,1.f,.60f);
 layer(RoomFindCue,Knock,35,86,1.12f,.45f);
 layer(TrialWinCue,Knock,0,110,1.03f,.61f);
 layer(TrialWinCue,Stack,40,120,1.09f,.77f);
 layer(SpoolImpactCue,Slab,0,104,1.42f,.68f);
 layer(SpoolImpactCue,Reel,5,71,1.21f,.54f);
 layer(MenuDetentCue,Stamp,0,32,1.52f,.59f);
 layer(MenuDetentCue,Knock,0,43,1.76f,.40f);
 layer(MinorLevelCue,Stack,0,89,1.36f,.81f);
 layer(MenuOpenCue,Fan,0,141,1.17f,.49f);
 layer(MenuOpenCue,Knock,17,75,1.23f,.42f);
 layer(CeilingTing,Hinge,0,67,1.6f,.37f);
 layer(CeilingTingAlt,Knock,0,63,1.47f,.46f);
 for(int i=0;i<4;i++)layer(ArcContactCue,Grit,11.f*i,18,1.65f-.19f*i,.51f-.067f*i);
 layer(ArcContactCue,WhiteFreezeCue,0,76,1.51f,.28f);
 layer(AirPistonCue,Brush,0,140,1.41f,.59f);
 layer(AirPistonCue,Hinge,4,58,1.45f,.34f);
 layer(SpringCatchCue,Reel,0,75,1.21f,.72f);
 layer(SpringCatchCue,Knock,21,76,1.23f,.47f);
 layer(BankCutCue,Slide,0,76,1.55f,.49f);
 layer(BankCutCue,Chink,0,64,1.41f,.53f);
 layer(CaptureSnapCue,Knock,0,67,1.57f,.62f);
 layer(CaptureSnapCue,Scatter,9,175,1.37f,.61f);
 layer(CaptureScatterCue,CaptureSnapCue,0,190,1.f,.85f);
 layer(CaptureScatterCue,Grit,14,163,.94f,.48f);
 layer(CaptureScatterCue,Scatter,55,282,.79f,.58f);

 // Tells use friction and movement. A hard contact marks the release.
 layer(SweepDraw,Slide,0,190,.68f,.69f);
 layer(SweepDraw,Hinge,49,127,.77f,.47f);
 layer(SweepCut,Brush,0,193,1.06f,.92f);
 layer(SweepCut,Slab,38,116,1.21f,.67f);
 layer(MortarLift,Reel,0,92,.98f,.71f);
 layer(MortarLift,Hinge,77,143,.71f,.73f);
 layer(MortarLift,Brush,107,180,.72f,.53f);
 layer(MortarDrop,Slab,0,184,.74f,.71f);
 layer(MortarDrop,BombBlastCue,3,321,1.23f,.48f);
 layer(MortarDrop,Grit,23,212,.81f,.65f);
 layer(BellLift,Knock,0,101,1.f,.53f);
 layer(BellLift,Bronze,19,216,1.14f,.62f);
 layer(BellPeal,Bronze,0,417,.61f,.94f);
 layer(BellPeal,ChairHit,3,245,.68f,.47f);
 layer(BellPeal,Bronze,64,303,.76f,.32f);
 layer(PinLock,Knock,0,68,1.52f,.49f);
 layer(PinLock,Stack,0,65,1.3f,.59f);
 layer(PinLock,Hinge,76,122,1.13f,.64f);
 layer(PinSnap,WhiteFreezeCue,0,104,1.29f,.49f);
 layer(PinSnap,Slide,0,101,1.17f,.66f);
 layer(IronTell,Reel,0,191,.58f,.78f);
 layer(IronTell,Slab,68,162,.81f,.61f);
 layer(IronStrike,HammerDrive,0,266,.79f,.82f);
 layer(GlassTell,Chink,0,127,.76f,.67f);
 layer(GlassTell,Stack,71,136,.86f,.64f);
 layer(GlassCut,WhiteFreezeCue,0,237,1.11f,.53f);
 layer(GlassCut,Brush,0,163,1.12f,.72f);
 layer(GateLift,DoorLift,0,352,.83f,.94f);
 layer(GateSlam,Slab,0,160,.93f,.87f);
 layer(GateSlam,Bass,0,208,.75f,.63f);
 layer(GateSlam,Hinge,36,185,.73f,.55f);
 layer(HoofTell,Knock,0,98,1.14f,.74f);
 layer(HoofTell,Knock,103,127,.79f,.85f);
 layer(HoofLand,Slab,0,143,1.f,.79f);
 layer(HoofLand,Knock,17,137,.78f,.69f);
 layer(HoofLand,Grit,27,178,.93f,.57f);
 // One latch, then a short rising fifth and octave on the recorded tine.
 layer(EvolveCue,Stamp,0,86,1.08f,.83f);
 layer(EvolveCue,Knock,0,68,.89f,.45f);
 layer(EvolveCue,FirstNote+1,7,172,1.f,1.34f);
 layer(EvolveCue,FirstNote+5,73,170,1.f,1.02f);
 layer(EvolveCue,FirstNote+7,138,248,1.f,1.17f);
 // Same switch, opposite motor pitch and relay order.
 for(int cue:{PowerUpCue,PowerDownCue}){
  layer(cue,Knock,0,73,1.13f,.64f);
  bool up=cue==PowerUpCue;
  layer(cue,Reel,12,148,up?.77f:1.13f,.50f);
  layer(cue,Reel,87,182,up?1.13f:.77f,.41f);
  layer(cue,up?Chink:Slab,143,156,up?1.18f:.79f,.50f);
 }
 // Brighter double toll than the Bellman's attack, with a clapper tick.
 layer(ConvoyBell,Bronze,0,410,1.14f,.86f);
 layer(ConvoyBell,Chink,4,93,1.31f,.55f);
 layer(ConvoyBell,Bronze,195,460,1.36f,.61f);
 // Bound the layered peaks and taper cuts that end inside a recording.
 for(int id=SweepDraw;id<=ConvoyBell;++id){
  auto& pcm=clips[id];
  float peak=0;
  for(float v:pcm)peak=std::max(peak,std::abs(v));
  // Preserve headroom on sustained tones and bass-heavy attacks.
  const float ceiling=id==PowerDownCue?.49f:id==IronTell?.39f:id==BellLift||id==GlassTell?.51f:
                      id==BellPeal||id==MortarDrop?.55f:.68f;
  const float trim=std::min(2.f,ceiling/std::max(.01f,peak));
  for(size_t i=0;i<pcm.size();++i)
   pcm[i]*=trim*std::min(1.f,float(pcm.size()-1-i)/cueSamples(15));
 }
 for(int id:{CeilingTing,CeilingTingAlt}){
  float low=0;
  for(float& sample:clips[id]){
   low+=(sample-low)*.105f;
   sample-=low*.78f;
  }
 }
}
