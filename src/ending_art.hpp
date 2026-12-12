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
 if(endingEvidence==ShiftRegister){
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
 fitLabel(x+17,y-15,w-22,endingEvidence==ShiftRegister?"CAM / PRINT ROOM":"CAM / SERVICE GATE",.97f,paper);
 drawEndingStrip(x,y,w,h,age);
 registrationCorners(x+3,y+3,w-6,h-6,9,black);
 rect(x,y+h+2,w,22,black);
 fitLabel(x+7,y+h+9,w-14,age<1.46f?"NIGHT SHIFT / 11 IN":endingCaption(),.94f,paper);
}
