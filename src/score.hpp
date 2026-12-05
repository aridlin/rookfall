#pragma once

// Two interleaved eight-bar phrases, played by the recorded metal tine, low
// metal strike and wood block. Encounter layers enter on the next eighth note.
struct Score {
 int step=0;
 float untilNext=0;
 void advance(float dt,bool boss,int floor,bool mintActive,bool puzzle=false){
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
  const float interval=puzzle?.365f:boss?.235f:mintActive?.257f:.280f;
  untilNext+=interval*(beat%2==0?1.09f:.91f);
  const int lead=melody[bar][beat];
  if(lead!=rest)playClip(FirstNote+lead,puzzle?.28f:beat==0?.48f:.40f,true);
  if(beat==0||beat==4||(beat==5&&tension)){
   playClip(FirstNote+roots[bar],puzzle?.14f:beat==0?.31f:.20f,true);
   if(!puzzle)playClip(Bass,tension?.43f:.31f,true);
  }
  if(beat==2||beat==6||(tension&&(beat==3||beat==7)))playClip(Wood,puzzle?.12f:beat%2?.13f:.23f,true);
  if(tension&&beat==7)playClip(FirstNote+answers[bar],.27f,true);
  if(mintActive&&beat==4)playClip(Stamp,.20f,true);
  if(!tension&&beat==3&&bar%4==3)playClip(FirstNote+answers[bar],.23f,true);
  step=(step+1)%128;
 }
};
