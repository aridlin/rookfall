#pragma once

// The same strip is used at full size on the recovered tape and as a
// still on the results screen, including with reduced motion enabled.
static void drawEndingStrip(float x,float y,float w,float h,float age){
 const float cx=x+w*.5f;
 const float scale=std::min(w/200.f,h/78.f);
 auto box=[&](float a,float b,float width,float height,int ink){
  if(width>0&&height>0)rect(cx+a*scale,y+(h-78*scale)*.5f+b*scale,width*scale,height*scale,ink);
 };
 auto type=[&](float a,float b,float width,const char* text,float size,int ink){
  fitLabel(cx+a*scale,y+(h-78*scale)*.5f+b*scale,width*scale,text,size*scale,ink);
 };
 rect(x,y,w,h,paper);inkMask(x,y,w,h,.28f,39);
 if(lastOperator()){
  // The missing operator's empty station. Two badges and one last shift.
  box(-96,61,192,3,black);
  box(-39,3,78,61,black);box(-35,14,70,47,paper);
  type(-25,5,50,"EXIT   00",.83f,paper);
  const float gap=34*smooth(.42f,1.52f,age);
  for(int sign:{-1,1}){
   const float left=sign<0?-35:gap;
   box(left,14,35-gap,47,black);
   box(left+1,15,33-gap,45,paper);
   if(gap<23)box(left+4,18,26-gap,10,black);
  }
  // White waits at the right jamb. Black crosses behind the empty desk.
  if(age>1.41f){
   const float exit=smooth(2.42f,3.54f,age);
   for(int sign:{1,-1}){
    float px=sign>0?21-11*exit:-63+53*smooth(1.43f,2.77f,age);
    float h=1-.96f*exit;
    auto coat=[&](float a,float b,float w,float t,int ink){box(px+a*h,61+(b-61)*h,w*h,t*h,ink);};
    for(float side:{-5.f,3.f}){
     coat(side,24,2,6,black);coat(side,49,3,12,black);
    }
    coat(-7,28,14,10,black);coat(-6,39,12,13,black);
    if(sign>0){coat(-6,29,12,8,paper);coat(-5,31,3,3,black);}
    else {coat(-6,30,6,6,paper);coat(-1,40,2,8,red);}
   }
  }
  box(-94,33,23,18,black);box(-92,35,19,12,paper);
  box(-87,50,8,6,black);box(-96,55,33,3,black);box(-94,58,3,16,black);
  box(-70,58,3,16,black);box(-91,37,3,3,age<3.36f?red:black);
  type(-86,38,12,"00",.66f,black);
  for(int i=0;i<12;++i){
   const int a=51+i%6*7,b=16+i/6*16;
   box(a,b,5,12,black);box(a+1,b+2,3,8,i==11&&age<3.36f?red:paper);
  }
  if(age>=3.36f){box(-32,30,64,16,black);type(-26,34,52,"06:13",1.01f,paper);}
 }else if(endingEvidence==ShiftRegister){
  // A newspaper rolls out over the original night shift time cards.
  for(int i=0;i<4;i++){
   float left=-97+i*52,top=6+8*(i%2);
   box(left,top,40,56,black);box(left+1,top+1,38,54,paper);
   box(left+3,top+3,34,6,red);
   for(int row=0;row<8;row++)box(left+4,top+13+row*5,31,1,black);
  }
  float top=4+53*(1-smooth(.2f,1.44f,age));
  box(-62,top,124,77-top,black);box(-60,top+2,120,73-top,paper);
  type(-56,top+6,112,"NIGHT SHIFT",1.82f,black);
  if(top<35){
   box(-56,top+22,112,2,black);
   for(int i=0;i<11;++i){
    float row=top+27+(i%6)*6;
    if(row>71)continue;
    float col=i<6?-55:3;
    box(col,row,3,3,red);
    box(col+6,row,10+i%4*2,2,black);box(col+25,row,12+(i*3)%14,2,black);
   }
  }
  if(age>2.58f){box(2,60,55,12,red);type(6,63,47,"06:00",.85f,paper);}
 }else{
  // Lift doors at the service gate. Only a restored register lets the
  // workers through. Otherwise the eleven hooks hold empty uniforms.
  float gap=60*smooth(1.46f,2.52f,age);
  box(-68,5,136,68,black);box(-61,15,122,55,paper);
  box(-64,8,128,4,age>.22f?red:paper);
  for(int i=0;i<11;++i){
   float px=(i-5)*10.4f;
   if(endingEvidence==ReservePower){
    box(px-.5f,20,1,7,black);box(px-4,27,8,14,black);
    box(px-3,36,6,15,black);box(px-2,30,4,2,red);
    box(px-.5f,32,1,19,paper);box(px-2,27,4,2,paper);
   }else{
    float s=23+4*smooth(2.5f,3.55f,age),a=cx+(px-s*.5f)*scale;
    float b=y+(h-78*scale)*.5f+(23+(i%2)*18)*scale;
    s*=scale;
    quad(ui,{a,b,0},{a+s,b,0},{a+s,b+s,0},{a,b+s,0},16,rookMaterial(0));
    const vec2 uv[]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
    for(int k=0;k<6;k++)ui[ui.size()-6+k].setSpriteCorner(uv[k]);
   }
  }
  for(int side:{-1,1}){
   float left=side<0?-61:gap+1;
   box(left,15,60-gap,55,black);
   if(gap<57)box(left+1,16,58-gap,53,paper);
   for(int k=0;k<5;k++)if(10*k+6<58-gap)box(left+4+10*k,18,1,49,black);
  }
  box(-97,29,25,18,black);type(-93,33,17,age<1.46f?"11":"00",1.17f,paper);
  for(int i=0;i<3;i++)box(73+7*i,35,5,5,age>.24f+i*.41f?red:black);
 }
}
static void drawEndingFeed(float age){
 float w=std::min(300.f,uw-24),x=(uw-w)*.5f,h=w*.39f,y=(uh-h)*.5f-4;
 rect(0,0,uw,uh,blackout);
 rect(x,y-20,w,18,black);rect(x+5,y-15,7,7,red);
 fitLabel(x+17,y-15,w-22,lastOperator()?"CAM 00 / CONTROL ROOM":endingEvidence==ShiftRegister?"CAM / PRINT ROOM":"CAM / SERVICE GATE",.97f,paper);
 drawEndingStrip(x,y,w,h,age);
 registrationCorners(x+3,y+3,w-6,h-6,9,black);
 rect(x,y+h+2,w,22,black);
 fitLabel(x+7,y+h+9,w-14,age<1.46f?(lastOperator()?"11 OUT / 1 STILL ON DUTY":"NIGHT SHIFT / 11 IN"):endingCaption(),.94f,paper);
}
