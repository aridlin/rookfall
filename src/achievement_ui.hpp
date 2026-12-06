#pragma once
static void achievementLog(float x,float y,float w){
 for(int row=0;row<awardsPerPage&&awardPage*awardsPerPage+row<AwardCount;++row){
  int i=awardPage*awardsPerPage+row;
  auto& a=awards[i];bool earned=unlockedAward(i);
  float top=y+42+17*row;
  rect(x+10,top,w-20,15,earned?black:paper);
  rect(x+10,top+14.5f,w-20,.5f,black);
  if(earned)upgradeIcon(a.icon,x+12,top+2,.65f,paper);
  else rect(x+15,top+5,4,4,black);
  label(x+26,top+2,a.name,.77f,earned?paper:black);
  label(x+26,top+9,a.goal,.56f,earned?paper:black);
 }
 float half=(w-24)*.5f;
 button(0,x+10,y+216,half,"BACK");
 button(1,x+14+half,y+216,half,awardPage?"PAGE 1":"PAGE 2");
}
static void achievementToast(){
 if(awardRead==awardWrite)return;
 const auto& a=awards[awardQueue[awardRead]];
 float bottom=uh-uh*bottomInsetPx/fh, width=121.f,height=34.f;
 float appear=smooth(0.f,.28f,awardAge)*(1.f-smooth(awardDuration-.30f,awardDuration,awardAge));
 float x=uw-width-8,y=bottom+2-(height+10)*appear;
 rect(x+2,y+2,width,height,red);
 rect(x,y,width,height,black);
 rect(x+1,y+1,width-2,1,red);
 rect(x+6,y+6,21,21,paper);
 upgradeIcon(a.icon,x+9,y+9,.9f,black);
 label(x+32,y+7,"ACHIEVEMENT UNLOCKED",.65f,paper);
 label(x+32,y+17,a.name,.91f,paper);
 rect(x+32,y+27,81*(1-awardAge/awardDuration),.85f,red);
}
