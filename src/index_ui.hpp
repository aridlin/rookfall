#pragma once

static void readingLine(float x,float y,float width,const char* text,float scale,int ink){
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

static void fieldIndex(){
 constexpr const char* tabs[]={"UPGRADES","RELICS","FIELD GUIDE"};
 const float width=std::min(260.f,uw-24),x=(uw-width)*.5f,y=(uh-240)*.5f;
 rect(x-2,y-2,width+4,244,black);rect(x,y,width,240,paper);
 label(x+12,y+10,"INDEX",2.4f,black);
 rect(x+10,y+34,width-20,1,black);
 label(x+12,y+42,tabs[indexTab],1.16f,black);
 float half=(width-22)*.5f;
 button(0,x+10,y+57,half,"PREV SECTION");
 button(1,x+12+half,y+57,half,"NEXT SECTION");
 for(int row=0;row<indexRows;++row){
  int id=indexPage*indexRows+row;
  const char* name=nullptr;
  const char* detail=nullptr;
  if(indexTab==0&&id<UpgradeCount-2){
   name=catalog[id].title;detail=catalog[id].detail;
  }else if(indexTab==1&&id<CounterRatchet+int(std::size(counterOffers))){
   if(id<CounterRatchet){name=relics[id].name;detail=relics[id].detail;}
   else{name=counterOffers[id-CounterRatchet].name;detail=counterOffers[id-CounterRatchet].detail;}
  }else if(indexTab==2&&id<int(std::size(fieldNotes))){
   name=fieldNotes[id].name;detail=fieldNotes[id].detail;
  }
  if(!name)continue;
  float at=y+90+row*27;
  rect(x+12,at,2,18,red);
  label(x+19,at,name,.92f,black);
  readingLine(x+19,at+10,width-33,detail,.72f,black);
 }
 char page[24];snprintf(page,sizeof page,"%d / %d",indexPage+1,indexPages());
 label(x+width-labelWidth(page,.85f)-12,y+45,page,.85f,black);
 float third=(width-24)/3;
 button(2,x+10,y+205,third,"PREV PAGE");
 button(3,x+12+third,y+205,third,"NEXT PAGE");
 button(4,x+14+2*third,y+205,third,"BACK");
}
