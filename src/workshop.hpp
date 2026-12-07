#pragma once
static void workshop(float x,float y,float w){
 button(shopSkinsButton,x+w-68,y+7,58,"SKINS");
 char line[64];
 rect(x+10,y+38,w-20,15,black);
 snprintf(line,sizeof line,"%d BRASS",profile.brass);label(x+15,y+42,line,1,paper);
 snprintf(line,sizeof line,"GEAR %d / %d",workshopPage+1,shopPageCount);label(x+w-58,y+42,line,.76f,paper);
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
  fitLabel(x+41,face+5,w-87,item.name,.91f,black);
  fitLabel(x+41,face+17,w-57,item.detail,.73f,black);
  if(isKit(i)&&profile.kit==i)snprintf(line,sizeof line,"FITTED");
  else if(owned)snprintf(line,sizeof line,isKit(i)?"EQUIP":"OWNED");
  else snprintf(line,sizeof line,"%d BRASS",item.cost);
  rect(x+w-42,face+5,28,9,owned?black:red);
  fitLabel(x+w-40,face+6,24,line,.53f,paper);
 }
 if(shopPulse>0&&receipt>=0){
  if(saveError)snprintf(line,sizeof line,"SAVE FAILED / TRY AGAIN");
  else if(ownedStock(receipt))snprintf(line,sizeof line,isKit(receipt)&&profile.kit==0?"KIT REMOVED":"FITTED / AVAILABLE ON NEW RUNS");
  else snprintf(line,sizeof line,"NEED %d MORE BRASS",stockItems[receipt].cost-profile.brass);
 }else snprintf(line,sizeof line,"BRASS FROM MINTS AND FINAL VICTORY");
 label(x+11,y+201,line,.85f,black);
 float width=(w-29)/4;
 button(shopPageButton,x+10,y+216,width,"NEXT");
 button(shopAwardsButton,x+13+width,y+216,width,"AWARDS");
 button(shopLogButton,x+16+2*width,y+216,width,"RUN LOG");
 button(shopBackButton,x+19+3*width,y+216,width,"BACK");
}
