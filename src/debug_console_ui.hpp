#pragma once

static void debugConsoleHud(){
 if(trailerTake&&(trailerCountdown>0||trailerRemaining>trailerTakeDuration-.22f)){
  const bool countdown=trailerCountdown>0;
  char slate[32];
  snprintf(slate,sizeof slate,countdown?"TAKE %d / %d":"MARK / TAKE %d OF %d",trailerTake,trailerTakeCount);
  float x=countdown?uw*.5f-54.f:uw-121.f,y=countdown?uh*.5f-33.f:25.f;
  rect(x,y,108,countdown?66:20,black);
  rect(x,y,3,countdown?66:20,red);
  label(x+9,y+7,slate,1.f,paper);
  if(countdown){
   char number[2]={char('0'+std::clamp(int(std::ceil(trailerCountdown)),1,3)),0};
   label(x+43,y+23,number,3.8f,paper);
  }
 }
 if(!debugConsoleOpen)return;
 float w=std::min(242.f,uw-20),x=(uw-w)*.5f,y=16;
 rect(x-1,y-1,w+2,61,black);
 rect(x,y,w,59,paper);
 rect(x,y,w,18,black);
 rect(x,y,3,18,red);
 label(x+8,y+5,"DEBUG CONSOLE",1.14f,paper);
 fitLabel(x+8,y+24,w-16,debugStatus,1.f,black);
 char prompt[36];
 snprintf(prompt,sizeof prompt,"> %s",debugInput);
 fitLabel(x+8,y+41,w-16,prompt,1.10f,black);
}
