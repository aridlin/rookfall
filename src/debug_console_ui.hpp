#pragma once

static void debugConsoleHud(){
 if(trailerTake&&(trailerCountdown>0||trailerRemaining>trailerTakeDuration-.22f)){
  const bool countdown=trailerCountdown>0;
  char slate[44];
  snprintf(slate,sizeof slate,countdown?"SHOT %02d / %02d   TAKE %d / %d":"MARK / %02d-%d",
           trailerShot+1,countdown?trailerShotCount:trailerTake,trailerTake,trailerTakeCount);
  const float width=countdown?166.f:128.f;
  const float x=countdown?(uw-width)*.5f:uw-width-9.f,y=countdown?uh*.5f-42.f:25.f;
  rect(x,y,width,countdown?84:33,black);
  rect(x,y,3,countdown?84:33,red);
  fitLabel(x+9,y+7,width-16,slate,.91f,paper);
  fitLabel(x+9,y+22,width-16,trailerShots[trailerShot].title,1.12f,paper);
  if(countdown){
   char number[2]={char('0'+std::clamp(int(std::ceil(trailerCountdown)),1,3)),0};
   label(x+width*.5f-11.f,y+39,number,3.8f,paper);
  }
 }
 if(!debugConsoleOpen)return;
 float w=std::min(242.f,uw-20),x=(uw-w)*.5f,y=16;
 const float height=debugHelp?98.f:59.f;
 rect(x-1,y-1,w+2,height+2,black);
 rect(x,y,w,height,paper);
 rect(x,y,w,18,black);
 rect(x,y,3,18,red);
 label(x+8,y+5,"DEBUG CONSOLE",1.14f,paper);
 fitLabel(x+8,y+24,w-16,debugStatus,1.f,black);
 char prompt[36]={'>',' '};
 for(unsigned i=0;i<debugInputLength;++i){const char c=debugInput[i];prompt[2+i]=c>='a'&&c<='z'?char(c-'a'+'A'):c;}
 if(debugHelp){
  fitLabel(x+8,y+38,w-16,"GIVE <WEAPON>   TRAILER <SHOT>",1.f,black);
  fitLabel(x+8,y+52,w-16,"SPAWN  CLEAR  REFILL  DRAFT  SEALS",1.f,black);
  fitLabel(x+8,y+65,w-16,"KWIETEK  /  PAPAJ",1.f,black);
 }
 const float inputY=y+(debugHelp?81:41);
 fitLabel(x+8,inputY,w-23,prompt,1.10f,black);
 const float cursor=x+8+std::min(w-23,labelWidth(prompt,1.10f));
 rect(cursor+1,inputY,1.2f,9,red);
 if(!touch)return;
 buttons.clear();
 const char* rows[]={"1234567890","qwertyuiop","asdfghjkl","zxcvbnm"};
 const float keyWidth=(w-14)/10.f;
 const float keyTop=std::min(uh-152.f,y+height+9.f);
 rect(x-1,keyTop-4,w+2,153,black);
 rect(x,keyTop-3,w,151,paper);
 for(int row=0;row<4;++row){
  const float left=x+(w-float(std::strlen(rows[row]))*keyWidth)*.5f;
  for(int i=0;rows[row][i];++i){
   const char c=rows[row][i];
   const char name[]={c>='a'&&c<='z'?char(c-'a'+'A'):c,0};
   const float keyX=left+i*keyWidth,keyY=keyTop+row*28,keyW=keyWidth-2;
   const int keyId=debugKeyBase+c;
   const bool down=pointerPress==keyId&&hovered==keyId;
   buttons.push_back({keyX,keyY,keyW,23,keyId});
   rect(keyX+1,keyY+2,keyW,23,black);
   rect(keyX,keyY,keyW,23,black);
   rect(keyX+1,keyY+1,keyW-2,21,down?red:paper);
   label(keyX+(keyW-labelWidth(name,1.f))*.5f,keyY+7.f,name,1.f,down?paper:black);
  }
 }
 const float bottom=keyTop+113.f;
 button(debugKeyBase+27,x+6,bottom,37,"CLOSE");
 button(debugKeyBase+' ',x+47,bottom,w-137,"SPACE");
 button(debugKeyBase+'\b',x+w-86,bottom,34,"DEL");
 button(debugKeyBase+'\r',x+w-48,bottom,42,"ENTER",true);
}
