#pragma once
static void achievementLog(float x,float y,float w){
 int skip=awardPage*awardsPerPage,row=0;
 for(int i=0;i<AwardCount&&row<awardsPerPage;++i){
  if(!awardVisible(i))continue;
  if(skip){--skip;continue;}
  auto& a=awards[i];bool earned=unlockedAward(i);
  float top=y+42+24*row++;
  rect(x+10,top,w-20,22,earned?black:paper);
  rect(x+10,top+21.5f,w-20,.5f,black);
  if(earned)upgradeIcon(a.icon,x+13,top+4,.82f,paper);
  else rect(x+18,top+9,4,4,black);
  fitLabel(x+31,top+3,w-43,a.name,.94f,earned?paper:black);
  fitLabel(x+31,top+13,w-43,a.goal,.76f,earned?paper:black);
 }
 float half=(w-24)*.5f;
 button(0,x+10,y+216,half,"BACK");
 char next[24];snprintf(next,sizeof next,"%s %d",translated("PAGE"),1+(awardPage+1)%awardPages());
 button(1,x+14+half,y+216,half,next);
}
static void achievementToast(){
 if(awardRead==awardWrite)return;
 const auto& a=awards[awardQueue[awardRead%AwardCount]];
 float bottom=uh-uh*bottomInsetPx/fh, width=121.f,height=34.f;
 if(screen==Screen::WhiteOffer&&uw<395.f)bottom=uh-145.f;
 float appear=smooth(0.f,.28f,awardAge)*(1.f-smooth(awardDuration-.30f,awardDuration,awardAge));
 float x=uw-width-8,y=bottom+2-(height+10)*appear;
 // Leave the map and seal counter visible during early achievements.
 if(screen==Screen::Play){
  if(uw>=400.f){x-=39.f;}
  else{
   x=uw-(width+8)*appear;
   y=touch?bottom-134:bottom-107;
  }
 }
 if(screen==Screen::WhiteOffer&&uw<395.f){
  y=bottom-height-5;
  x=uw-(width+9)*appear;
 }
 rect(x+2,y+2,width,height,red);
 rect(x,y,width,height,black);
 rect(x+1,y+1,width-2,1,red);
 rect(x+6,y+6,21,21,paper);
 upgradeIcon(a.icon,x+9,y+9,.9f,black);
 fitLabel(x+32,y+7,width-36,"ACHIEVEMENT UNLOCKED",.65f,paper);
 fitLabel(x+32,y+17,width-36,a.name,.91f,paper);
 rect(x+32,y+27,81*(1-awardAge/awardDuration),.85f,red);
}
