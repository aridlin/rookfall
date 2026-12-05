#pragma once
#include "recordings.hpp"
#include "foley.hpp"
#include <vector>
#include <algorithm>
enum Clip { HammerHit, ChairHit, CardThrow, Landing, Hurt, Wood, Bass, Tine, Reel, Stamp, FirstNote,
 Shutter=FirstNote+12, BoardMove, BoardReply, BoardMate, RepairPickup, SealPickup, IrisSlide,
 HammerDrive, ChairClang, CardCut, CardStick, CastleCue, ClipCount };
static std::vector<float> clips[ClipCount];
static void decodeRecordings(){
 const unsigned char* data[]={hammerData,chairData,cardsData,landingData,hurtData,woodData,bassData,tineData,reelData,stampData};
 const size_t sizes[]={sizeof(hammerData),sizeof(chairData),sizeof(cardsData),sizeof(landingData),sizeof(hurtData),sizeof(woodData),sizeof(bassData),sizeof(tineData),sizeof(reelData),sizeof(stampData)};
 for(int n=0;n<FirstNote;n++){
  clips[n].clear();int p=0,i=0;
  for(size_t j=0;j<sizes[n]*2;j++){
   int code=(data[n][j/2]>>(4*(j%2)))&15,st=steps[i];
   int delta=(st>>3)+((code&4)?st:0)+((code&2)?st>>1:0)+((code&1)?st>>2:0);
   p=std::clamp(p+((code&8)?-delta:delta),-32768,32767);
   i=std::clamp(i+adjust[code&7],0,88);
   clips[n].push_back(p/32768.f);
  }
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
 auto& shutter=clips[Shutter];shutter.assign(1040,0.f);
 for(int i=0;i<240;i++){
  float fade=1.f-i/240.f;
  shutter[i]=clips[Stamp][i]*fade;
  shutter[335+i]=clips[Wood][i]*.56f*fade;
 }
 for(int i=0;i<400;i++)shutter[640+i]=clips[Reel][i]*.08f*(1.f-i/400.f);

 // All new cues are short edits of the same low-rate CC0 recordings.
 auto layer=[](int target,int source,int delay,int length,float speed,float gain){
  auto& dst=clips[target];
  const auto& src=clips[source];
  dst.resize(std::max(dst.size(),size_t(delay+length)));
  for(int i=0;i<length;i++){
   float at=i*speed;
   size_t j=size_t(at);
   if(j+1>=src.size())break;
   float fade=std::min(1.f,(length-i)*.0125f);
   dst[delay+i]+=(src[j]+(src[j+1]-src[j])*(at-j))*gain*fade;
  }
 };
 layer(BoardMove,Wood,0,440,1.26f,.80f);
 layer(BoardMove,Stamp,80,360,1.44f,.24f);
 layer(BoardReply,Stamp,0,620,.68f,.65f);
 layer(BoardReply,Wood,125,390,.77f,.36f);
 layer(BoardMate,Bass,0,1050,.83f,.52f);
 layer(BoardMate,FirstNote+8,45,950,1.f,.65f);
 layer(BoardMate,FirstNote+11,490,930,1.f,.44f);
 layer(RepairPickup,Wood,0,270,1.55f,.34f);
 layer(RepairPickup,FirstNote+7,85,745,1.f,.63f);
 layer(SealPickup,Stamp,0,490,1.12f,.62f);
 layer(SealPickup,FirstNote+9,140,910,.91f,.38f);
 layer(IrisSlide,Reel,0,545,1.36f,.42f);
 layer(IrisSlide,Wood,295,400,.82f,.42f);
 layer(HammerDrive,HammerHit,0,1350,1.02f,.76f);
 layer(HammerDrive,Bass,18,1100,.76f,.38f);
 layer(HammerDrive,Stamp,330,430,1.31f,.29f);
 layer(ChairClang,ChairHit,0,940,1.13f,.64f);
 layer(ChairClang,Stamp,60,650,.73f,.37f);
 layer(CardCut,CardThrow,0,620,1.47f,.67f);
 layer(CardCut,Wood,120,255,1.32f,.27f);
 layer(CardStick,Wood,0,305,1.55f,.52f);
 layer(CardStick,Stamp,12,255,1.74f,.24f);
 layer(CastleCue,Reel,0,520,1.33f,.49f);
 layer(CastleCue,Wood,90,450,.98f,.38f);
}
