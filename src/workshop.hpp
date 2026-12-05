#pragma once
static void workshop(float x,float y,float w){
 char line[64];
 rect(x+10,y+38,w-20,15,black);
 snprintf(line,sizeof line,"%d BRASS",profile.brass);label(x+15,y+42,line,1,paper);
 label(x+w-95,y+42,"1 PER 4 CAPTURES",.76f,paper);
 for(int i=0;i<StockCount;i++){
  const auto& item=stockItems[i];
  const float top=y+57+35*i;
  const bool owned=ownedStock(i);
  const bool focus=i==(hovered>=0?hovered:focused);
  const bool pressed=(pointerPress==i&&hovered==i)||keyPress==i;
  buttons.push_back({x+10,top,w-20,32,i});
  rect(x+12,top+2,w-22,30,black);
  float face=top+(pressed?2:0);
  rect(x+10,face,w-22,30,focus?red:black);
  rect(x+11,face+1,w-24,28,paper);
  rect(x+11,face+1,25,28,black);
  upgradeIcon(item.icon,x+15,face+7,1,paper);
  label(x+41,face+5,item.name,.91f,black);
  label(x+41,face+17,item.detail,.73f,black);
  if(owned)snprintf(line,sizeof line,"OWNED");
  else snprintf(line,sizeof line,"%d BRASS",item.cost);
  rect(x+w-42,face+5,28,9,owned?black:red);
  label(x+w-40,face+6,line,.53f,paper);
 }
 if(shopPulse>0&&receipt>=0){
  if(saveError)snprintf(line,sizeof line,"SAVE FAILED / TRY AGAIN");
  else if(ownedStock(receipt))snprintf(line,sizeof line,"FITTED / AVAILABLE ON NEW RUNS");
  else snprintf(line,sizeof line,"NEED %d MORE BRASS",stockItems[receipt].cost-profile.brass);
 }else snprintf(line,sizeof line,"BOSS CAPTURE / +6 BRASS");
 label(x+11,y+201,line,.85f,black);button(StockCount,x+10,y+216,w-20,"BACK");
}
