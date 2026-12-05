#pragma once
#include "recordings.hpp"
#include <vector>
#include <algorithm>
#include <iterator>
enum Clip { HammerHit, ChairHit, CardThrow, Landing, Hurt, Wood, Bass, Tine, Reel, Stamp, FirstNote,
 Shutter=FirstNote+12, BoardMove, BoardReply, BoardMate, RepairPickup, SealPickup, IrisSlide,
 HammerDrive, ChairClang, CardCut, CardStick, CastleCue, ClipCount };
static std::vector<float> clips[ClipCount];
static constexpr int cueSamples(float milliseconds){
 return int(milliseconds*audioSampleRate/1000.f+.5f);
}
static size_t clipMilliseconds(int id){
 return (clips[id].size()*1000+audioSampleRate-1)/audioSampleRate;
}
static void decodeRecordings(){
 const int16_t* data[]={hammerData,chairData,cardsData,landingData,hurtData,woodData,bassData,tineData,reelData,stampData};
 const size_t counts[]={std::size(hammerData),std::size(chairData),std::size(cardsData),std::size(landingData),std::size(hurtData),
  std::size(woodData),std::size(bassData),std::size(tineData),std::size(reelData),std::size(stampData)};
 for(int n=0;n<FirstNote;n++){
  clips[n].resize(counts[n]);
  std::transform(data[n],data[n]+counts[n],clips[n].begin(),[](int16_t sample){return sample/32768.f;});
 }

 // Tune the struck metal recording by changing playback speed once at startup.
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
 layer(HammerDrive,HammerHit,0,168.75f,1.02f,.76f);
 layer(HammerDrive,Bass,2.25f,137.5f,.76f,.38f);
 layer(HammerDrive,Stamp,41.25f,53.75f,1.31f,.29f);
 layer(ChairClang,ChairHit,0,117.5f,1.13f,.64f);
 layer(ChairClang,Stamp,7.5f,81.25f,.73f,.37f);
 layer(CardCut,CardThrow,0,77.5f,1.47f,.67f);
 layer(CardCut,Wood,15,31.875f,1.32f,.27f);
 layer(CardStick,Wood,0,38.125f,1.55f,.52f);
 layer(CardStick,Stamp,1.5f,31.875f,1.74f,.24f);
 layer(CastleCue,Reel,0,65,1.33f,.49f);
 layer(CastleCue,Wood,11.25f,56.25f,.98f,.38f);
}
