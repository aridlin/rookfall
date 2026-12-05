#pragma once
static void workshop(float x,float y,float w){
 char line[64];
 rect(x+10,y+38,w-20,15,black);
 snprintf(line,sizeof line,"%d BRASS",profile.brass);label(x+15,y+42,line,1,paper);
 label(x+w-95,y+42,"1 PER 4 CAPTURES",.76f,paper);
 static constexpr const char* stockNames[]={"STEEL YO-YO","REINFORCED BASE"};
 static constexpr const char* detail[]={"REEL IN A SECOND HIT","+2 HEALTH ON NEW RUNS"};
 for(int i=0;i<2;i++){
  float top=y+57+46*i;bool owned=ownedStock(i);
  bool focus=i==(hovered>=0?hovered:focused);
  bool pressed=(pointerPress==i&&hovered==i)||keyPress==i;
  buttons.push_back({x+10,top,w-20,42,i});
  rect(x+12,top+2,w-22,40,black);
  float face=top+(pressed?2:0);
  rect(x+10,face,w-22,40,focus?red:black);rect(x+11,face+1,w-24,38,paper);
  rect(x+11,face+1,33,38,black);
  if(i==0){
   // Section through the two cheeks and axle of the spool.
   for(int offset:{0,11}){
    rect(x+18+offset,face+11,6,17,paper);rect(x+19+offset,face+9,4,21,paper);
    rect(x+20+offset,face+14,2,11,red);
   }
   rect(x+24,face+18,5,3,paper);
  }else{
   rect(x+18,face+25,20,3,paper);rect(x+21,face+20,14,4,paper);
   rect(x+24,face+14,8,6,paper);rect(x+26,face+10,4,5,red);
  }
  label(x+49,face+5,stockNames[i],1,black);label(x+49,face+17,detail[i],.77f,black);
  if(owned)snprintf(line,sizeof line,"OWNED");
  else snprintf(line,sizeof line,"%d BRASS",stockCost[i]);
  label(x+49,face+28,line,.80f,red);
 }
 if(shopPulse>0&&receipt>=0){
  if(saveError)snprintf(line,sizeof line,"SAVE FAILED / TRY AGAIN");
  else if(ownedStock(receipt))snprintf(line,sizeof line,"FITTED / AVAILABLE ON NEW RUNS");
  else snprintf(line,sizeof line,"NEED %d MORE BRASS",stockCost[receipt]-profile.brass);
 }else snprintf(line,sizeof line,"BOSS CAPTURE / +6 BRASS");
 label(x+11,y+152,line,.85f,black);button(2,x+10,y+166,w-20,"BACK");
}
