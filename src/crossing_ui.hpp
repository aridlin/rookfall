#pragma once
static void visitorPortrait(float,float,float,int,int);
static void codePanel(float x,float y,float w){
 const float half=(w-24)/2;
 if(crossingOwned()){
  rect(x+10,y+41,w-20,16,black);
  fitLabel(x+16,y+45,w-32,"UNLOCKED",1.f,paper);
  for(int n=0;n<2;++n){
   const float left=x+10+n*(half+4);
   visitorPortrait(left+half*.5f,y+100,std::min(86.f,half),8+n,n?views-2:2);
   fitLabel(left+3,y+145,half-5,n?"MR STABILITY":"FISHGUY",1.14f,black);
   fitLabel(left+3,y+161,half-5,n?"KIKO SKIN":"PLAYABLE PIECE",.87f,red);
  }
  button(codeSelect,x+10,y+183,w-20,"SELECT FISHGUY",true);
  button(codeSkin,x+10,y+215,half,"SKINS");
  button(codeBack,x+14+half,y+215,half,"BACK");
  return;
 }
 const float slot=(w-20)/5;
 for(int i=0;i<5;++i){
  float left=x+10+i*slot;
  rect(left+1,y+63,slot-3,2,i==int(codeEntry.size())?red:black);
  if(i<int(codeEntry.size())){
   char name[2]={codeEntry[i],0};
   fitLiteral(left+(slot-labelWidth(name,2.1f))*.5f,y+43,slot-2,name,2.1f,black);
  }
 }
 fitLabel(x+11,y+72,w-22,codeNotice?codeNotice:"ENTER THE CROSSOVER CODE",.88f,codeNotice?red:black);
 const float cell=(w-18)/7;
 for(int i=0;i<26;++i){
  char name[2]={char('A'+i),0};
  button(codeFirst+i,x+10+(i%7)*cell,y+88+(i/7)*30,cell-2,name);
 }
 button(codeDelete,x+10+cell*5,y+178,cell*2-2,"DELETE");
 button(codeRedeem,x+10,y+215,half,"REDEEM",codeEntry.size()==5);
 button(codeBack,x+14+half,y+215,half,"BACK");
}
