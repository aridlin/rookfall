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
 const float height=debugHelp?73.f:59.f;
 rect(x-1,y-1,w+2,height+2,black);
 rect(x,y,w,height,paper);
 rect(x,y,w,18,black);
 rect(x,y,3,18,red);
 label(x+8,y+5,"DEBUG CONSOLE",1.14f,paper);
 fitLabel(x+8,y+24,w-16,debugStatus,1.f,black);
 char prompt[36];
 snprintf(prompt,sizeof prompt,"> %s",debugInput);
 if(debugHelp)fitLabel(x+8,y+38,w-16,"GIVE <WEAPON>   TRAILER <SHOT>",1.f,black);
 fitLabel(x+8,y+(debugHelp?53:41),w-16,prompt,1.10f,black);
}
