#pragma once

// Two interleaved eight-bar phrases, played by the recorded metal tine, low
// metal strike and wood block. Encounter layers enter on the next eighth note.
struct Score {
 int step=0;
 float untilNext=0;
 void advance(float dt,bool boss,int floor,bool mintActive){
  untilNext-=dt;
  if(untilNext>0)return;
  bool tension=boss||mintActive;
  constexpr int rest=-1;
  static constexpr int melody[16][8]={
   {8,rest,rest,6,rest,4,3,rest},{2,rest,rest,rest,6,rest,rest,rest},
   {7,rest,6,rest,rest,4,2,rest},{5,rest,rest,3,rest,rest,rest,rest},
   {8,rest,rest,10,9,rest,6,rest},{4,rest,7,rest,rest,rest,6,rest},
   {5,rest,rest,8,rest,3,2,rest},{0,rest,rest,rest,3,rest,rest,rest},
   {2,rest,rest,6,8,rest,rest,6},{7,rest,rest,4,rest,rest,3,rest},
   {2,rest,4,rest,6,rest,rest,rest},{rest,8,rest,6,rest,4,rest,3},
   {5,rest,8,rest,10,rest,rest,8},{7,rest,rest,5,rest,rest,4,rest},
   {6,rest,4,rest,3,rest,rest,2},{0,rest,rest,2,rest,rest,rest,rest}
  };
  static constexpr int roots[]={2,2,1,0,2,4,5,0,2,4,2,1,5,3,2,0};
  static constexpr int answers[]={6,6,5,4,6,7,8,4,6,7,6,5,8,7,6,4};
  int bar=(step/8+((floor-1)%4)*4)%16,beat=step%8;
  // A tiny amount of swing leaves space for attack cues.
  const float interval=boss?.248f:mintActive?.275f:.311f;
  untilNext+=interval*(beat%2==0?1.09f:.91f);
  const int lead=melody[bar][beat];
  if(lead!=rest)playClip(FirstNote+lead,beat==0?.18f:.13f);
  if(beat==0||beat==5){
   playClip(FirstNote+roots[bar],beat==0?.21f:.14f);
   playClip(Bass,tension?.23f:.13f);
  }
  if(beat==2||beat==6||(tension&&(beat==3||beat==7)))playClip(Wood,beat%2?.055f:.095f);
  if(tension&&beat==7)playClip(FirstNote+answers[bar],.125f);
  if(boss&&beat==4)playClip(Bass,.15f);
  if(mintActive&&beat==4)playClip(Stamp,.11f);
  if(!tension&&beat==3&&bar%4==3)playClip(FirstNote+answers[bar],.092f);
  step=(step+1)%128;
 }
};
