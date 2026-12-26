#pragma once
#include "crossing_ui.hpp"
static void workshop(float x,float y,float w){
 if(codeOpen){codePanel(x,y,w);return;}
 button(shopCodeButton,x+w-105,y+5,45,"CODE",!crossingOwned());
 button(shopSkinsButton,x+w-58,y+5,48,"SKINS");
 char line[112];
 rect(x+10,y+38,w-20,15,black);
 snprintf(line,sizeof line,"%d %s",profile.brass,translated("BRASS"));fitLabel(x+15,y+42,(w-32)*.56f,line,1,paper);
 snprintf(line,sizeof line,"%s %d / %d",translated("GEAR"),workshopPage+1,shopPageCount);
 const float gearWidth=std::min((w-32)*.44f,labelWidth(line,.76f));
 fitLabel(x+w-15-gearWidth,y+42,gearWidth,line,.76f,paper);
 const int rows=workshopRows(workshopPage);
 for(int row=0;row<rows;++row){
  int i=workshopPage*shopPageSize+row;
  const auto& item=stockItems[i];
  const float top=y+57+35*row;
  const bool owned=ownedStock(i);
  const bool focus=row==(hovered>=0?hovered:focused);
  const bool pressed=(pointerPress==row&&hovered==row)||keyPress==row;
  buttons.push_back({x+10,top,w-20,32,row});
  rect(x+12,top+2,w-22,30,black);
  float face=top+(pressed?2.f:menuContact.recoil(row));
  rect(x+10,face,w-22,30,focus?red:black);
  rect(x+11,face+1,w-24,28,paper);
  rect(x+11,face+1,25,28,black);
  if(focus)rect(x+11,face+1,2,28,red);
  upgradeIcon(item.icon,x+15,face+7,1,paper);
  fitLabel(x+41,face+5,w-107,item.name,.91f,black);
  fitLabel(x+41,face+17,w-57,item.detail,.73f,black);
  if(isKit(i)&&profile.kit==i)snprintf(line,sizeof line,"FITTED");
  else if(owned)snprintf(line,sizeof line,isKit(i)?"EQUIP":"OWNED");
  else snprintf(line,sizeof line,"%d %s",item.cost,translated("BRASS"));
  rect(x+w-61,face+4,47,11,owned?black:red);
  fitLabel(x+w-59,face+6,43,line,.75f,paper);
 }
 if(shopPulse>0&&receipt>=0){
  if(saveError)snprintf(line,sizeof line,"SAVE FAILED / TRY AGAIN");
  else if(ownedStock(receipt))snprintf(line,sizeof line,isKit(receipt)&&profile.kit==0?"KIT REMOVED":"FITTED / AVAILABLE ON NEW RUNS");
  else snprintf(line,sizeof line,"%s %d %s",translated("NEED MORE"),stockItems[receipt].cost-profile.brass,translated("BRASS"));
 }else snprintf(line,sizeof line,"BRASS FROM MINTS AND FINAL VICTORY");
 fitLabel(x+11,y+201,w-22,line,.85f,black);
 float width=(w-29)/4;
 button(shopPageButton,x+10,y+216,width,"NEXT");
 button(shopAwardsButton,x+13+width,y+216,width,"AWARDS");
 button(shopLogButton,x+16+2*width,y+216,width,"STATS");
 button(shopBackButton,x+19+3*width,y+216,width,"BACK");
}
