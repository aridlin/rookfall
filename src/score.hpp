// An eight-bar score played on pitched scrap metal, a low strike and a wooden block.
struct Score {
 int step=0;
 float untilNext=0;
 void advance(float dt,bool boss,int floor){
  untilNext-=dt;if(untilNext>0)return;
  untilNext+=boss?.246f:.315f;
  static constexpr int melody[8][8]={
   {8,-1,-1,6,-1,4,3,-1},{2,-1,-1,-1,6,-1,-1,-1},
   {7,-1,6,-1,-1,4,2,-1},{5,-1,-1,3,-1,-1,-1,-1},
   {8,-1,-1,10,9,-1,6,-1},{4,-1,7,-1,-1,-1,6,-1},
   {5,-1,-1,8,-1,3,2,-1},{0,-1,-1,-1,3,-1,-1,-1}};
  static constexpr int roots[]={2,2,1,0,2,4,5,0};
  int bar=(step/8+floor-1)%8,beat=step%8;
  int note=melody[bar][beat];
  if(note>=0)playClip(FirstNote+note,beat==0?.17f:.12f);
  if(beat==0||beat==5){
   playClip(FirstNote+roots[bar],.17f);playClip(Bass,boss?.23f:.14f);
  }
  if(beat==2||beat==6||(boss&&(beat==3||beat==7)))playClip(Wood,beat%2?.055f:.095f);
  if(boss&&beat==7)playClip(FirstNote+roots[bar]+5,.10f);
  step=(step+1)%64;
 }
};
