#pragma once

// Standard D-pad/left-stick directions and south, east, west, north, start, back.
static constexpr int padButtons=10;
struct PadState { unsigned mask=0;std::array<int,padButtons> routed{}; };
static PadState pads[2];

static void updatePad(int slot,unsigned mask,vec2 axes,void(*send)(int,int,int)){
 if(slot<0||slot>=2)return;
 // Keep D-pad movement digital. The stick stays proportional in combat and
 // becomes four navigation keys in menus. Rescale outside the radial dead zone.
 const bool playPad=screen==Screen::Play&&(slot==0||(coopActive&&!networkCoop));
 const bool shopPad=screen==Screen::Counter&&slot==0;
 const bool walking=(playPad||shopPad)&&!roomDraftVisible()&&!roomSettingsOpen()&&!debugConsoleOpen;
 const float magnitude=glm::length(axes);
 padTravel[slot]=walking&&magnitude>.18f?axes*(std::min(1.f,(magnitude-.18f)/.82f)/magnitude):vec2(0);
 if(!walking){
  mask|=(axes.x<-.53f?1u:0)|(axes.x>.53f?2u:0)|(axes.y<-.53f?4u:0)|(axes.y>.53f?8u:0);
 }
 auto& pad=pads[slot];
 unsigned changed=pad.mask^mask;
 pad.mask=mask;
 const bool paired=pairedControls()&&!onlineMatch();
 const bool arena=competitive(screen);
 int mapping[padButtons]={0,1,2,3,4,5,12,21,5,mapKey};
 if(screen==Screen::Play&&paired&&slot==1){
  const int second[]={13,14,15,16,17,17,-1,-1,5,-1};
  std::copy(std::begin(second),std::end(second),mapping);
 }else if(arena){
  mapping[5]=18;
  if(paired&&slot==1){
   const int second[]={13,14,15,16,17,19,20,22,5,-1};
   std::copy(std::begin(second),std::end(second),mapping);
  }
 }else if(slot==1&&screen==Screen::Play)return;
 for(int bit=0;bit<padButtons;++bit){
  if(!(changed&(1u<<bit)))continue;
  bool down=(mask&(1u<<bit))!=0;
  if(down)pad.routed[bit]=mapping[bit];
  int key=pad.routed[bit];
  if(key>=0)send(key,down,0);
 }
}
static void localPadInput(int key,int down,int repeat){platformGameKey(key,down,repeat);}
