#pragma once

static void readingLine(float x,float y,float width,const char* text,float scale,int ink){
 text=translated(text);
 std::string line;
 while(*text){
  const char* end=text;
  while(*end&&*end!=' ')++end;
  std::string next=line.empty()?std::string(text,end):line+' '+std::string(text,end);
  if(!line.empty()&&labelWidth(next.c_str(),scale)>width){
   label(x,y,line.c_str(),scale,ink);y+=10*scale+1;
   line.assign(text,end);
  }else line=std::move(next);
  text=*end?end+1:end;
 }
 if(!line.empty())label(x,y,line.c_str(),scale,ink);
}

#include "enemy_index.hpp"
#include "incident_ui.hpp"
static int indexPages(){
 if(indexTab==4)return weaponKinds;
 if(indexTab==5)return 1+std::size(incidents);
 if(indexTab==6)return 1;
 if(indexTab==3)return std::size(enemyEntries);
 int entries=indexTab==0?int(UpgradeCount):indexTab==1?int(CounterRatchet)+int(std::size(counterOffers)):int(std::size(fieldNotes));
 return (entries+indexRows-1)/indexRows;
}
static void fieldIndex(){
 if(indexTab==6){drawTape();return;}
 constexpr const char* tabs[]={"UPGRADES","RELICS","FIELD GUIDE","BESTIARY","EVOLUTIONS","INCIDENTS","REPLAY"};
 const float width=std::min(260.f,uw-24),x=(uw-width)*.5f,y=(uh-240)*.5f;
 if(indexTab==5&&editingChallenge){
  rect(x,y,width,240,paper);matchFrame(x-2,y-2,width+4,244,black);
  fitLabel(x+10,y+9,width-20,"CUSTOM INCIDENT",1.65f,black);
  rect(x+10,y+29,width-20,1,red);
  button(0,x+10,y+35,width-20,incidents[indexPage-1].name);
  constexpr const char* rules[]={"WAVE INTERVAL -40%","REINFORCEMENTS +50% HP","MAX HEALTH 2","CASTLE COOLDOWN X2"};
  for(int i=0;i<4;i++)button(i==3?6:i+1,x+10,y+66+i*29,width-20,rules[i],false,(selectedRules>>i)&1);
  char prize[80];snprintf(prize,sizeof prize,"%s   /   +%d %s",translated("CLEAR"),challengePrize(selectedRules),translated("BRASS"));
  fitLabel(x+11,y+185,width-22,selectedRules?prize:"SELECT A RULE",.97f,red);
  button(4,x+10,y+205,width*.34f-12,"BACK");
  if(selectedRules)button(5,x+width*.34f+2,y+205,width*.66f-12,"ENTER / SEPARATE RUN",true);
  return;
 }
 if(indexTab==3)attackPreview(x+10,y+89,width-20,73);
 else rect(x,y,width,240,paper);
 matchFrame(x-2,y-2,width+4,244,black);
 if(indexTab==3){
  rect(x,y,width,89,paper);rect(x,y+163,width,77,paper);
  rect(x,y+89,10,74,paper);rect(x+width-10,y+89,10,74,paper);
 }
 label(x+12,y+10,"INDEX",2.4f,black);
 rect(x+10,y+34,width-20,1,black);
 label(x+12,y+42,tabs[indexTab],1.16f,black);
 float half=(width-22)*.5f;
 button(0,x+10,y+57,half,"PREV SECTION");
 button(1,x+12+half,y+57,half,"NEXT SECTION");
 if(indexTab==3){
  const auto& enemy=enemyEntries[indexPage];
  matchFrame(x+10,y+89,width-20,74,black);
  fitLabel(x+12,y+166,width-88,enemy.name,1.05f,black);
  if(indexPage!=PawnLesson&&indexPage!=ArbiterLesson){
   char tell[22];snprintf(tell,sizeof tell,"%.2f S TELL",enemy.tell);
   fitLabel(x+width-68,y+167,56,tell,.78f,red);
  }
  readingLine(x+12,y+177,width-24,enemy.lesson,.72f,black);
  const bool career=!sandboxRun&&!coopActive;
  Encounter stats=career?careerEntry(lessonTypes[indexPage]):encounters[lessonTypes[indexPage]];
  char line[128];
  snprintf(line,sizeof line,"%s / %u CAPTURES   %u DEALT   %u LOST",career?"CAREER":"SESSION",stats.captures,stats.damage,stats.lost);
  fitLabel(x+12,y+196,width-24,line,.73f,red);
 }
 if(indexTab==4)drawEvolution(x+12,y+91,width-24);
 if(indexTab==5)drawIncident(x+12,y+91,width-24);

 for(int row=0;row<indexRows&&indexTab<3;++row){
  int id=indexPage*indexRows+row;
  const char* name=nullptr;
  const char* detail=nullptr;
  if(indexTab==0&&id<UpgradeCount){
   name=catalog[id].title;detail=catalog[id].detail;
  }else if(indexTab==1&&id<CounterRatchet+int(std::size(counterOffers))){
   if(id<CounterRatchet){name=relics[id].name;detail=relics[id].detail;}
   else{name=counterOffers[id-CounterRatchet].name;detail=counterOffers[id-CounterRatchet].detail;}
  }else if(indexTab==2&&id<int(std::size(fieldNotes))){
   name=fieldNotes[id].name;detail=fieldNotes[id].detail;
  }
  if(!name)continue;
  float at=y+90+row*27;
  if(indexTab==0||(indexTab==1&&id<CounterRatchet)){
   rect(x+12,at-2,21,21,black);
   upgradeIcon(indexTab==0?id:UpgradeCount+id,x+15,at+.5f,.95f,paper);
   fitLabel(x+38,at,width-50,name,.92f,black);
   readingLine(x+38,at+10,width-49,detail,.72f,black);
   continue;
  }
  rect(x+12,at,2,18,red);
  label(x+19,at,name,.92f,black);
  readingLine(x+19,at+10,width-33,detail,.72f,black);
 }
 char page[24];snprintf(page,sizeof page,"%d / %d",indexPage+1,indexPages());
 label(x+width-labelWidth(page,.85f)-12,y+45,page,.85f,black);
 if(indexTab==3&&indexParent==Screen::Title){
  const float step=(width-20)/4.5f;
  button(2,x+10,y+205,step-2,"PREV");
  button(3,x+10+step,y+205,step-2,"NEXT");
  button(5,x+10+step*2,y+205,step*1.5f-2,"PRACTICE",true);
  button(4,x+10+step*3.5f,y+205,step,"BACK");
  return;
 }
 float third=(width-24)/3;
 button(2,x+10,y+205,third,"PREV PAGE");
 button(3,x+12+third,y+205,third,"NEXT PAGE");
 button(4,x+14+2*third,y+205,third,indexTab==3&&tapePlayer.reading?"REPLAY":"BACK");
}
