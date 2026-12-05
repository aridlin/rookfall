#pragma once
#include "recordings.hpp"
#include <vector>
#include <algorithm>
static std::vector<float> clips[5];
static void decodeRecordings(){
 const unsigned char* data[]={hammerData,chairData,cardsData,landingData,hurtData};
 const size_t sizes[]={sizeof(hammerData),sizeof(chairData),sizeof(cardsData),sizeof(landingData),sizeof(hurtData)};
 for(int n=0;n<5;n++){
  clips[n].clear();int p=0,i=0;
  for(size_t j=0;j<sizes[n]*2;j++){
   int code=(data[n][j/2]>>(4*(j%2)))&15,st=steps[i];
   int delta=(st>>3)+((code&4)?st:0)+((code&2)?st>>1:0)+((code&1)?st>>2:0);
   p=std::clamp(p+((code&8)?-delta:delta),-32768,32767);
   i=std::clamp(i+adjust[code&7],0,88);
   clips[n].push_back(p/32768.f);
  }
 }
}
