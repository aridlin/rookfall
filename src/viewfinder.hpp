#pragma once
static void shutterDisc(float x,float y,float radius,int ink){
 for(int i=0;i<32;i++){
  float a=2*Pi*i/32,b=2*Pi*(i+1)/32;
  tri(ui,{x,y,0},{x+radius*cosf(a),y+radius*sinf(a),0},
      {x+radius*cosf(b),y+radius*sinf(b),0},1,ink);
 }
}
static void selfieControls(){
 float safeBottom=uh-uh*bottomInsetPx/fh,center=uw*.5f;
 float rail=std::max(62.f,std::min(124.f,center-40));
 const char* poses[]={"LEAN IN","PEACE SIGN","LENS CHECK"};
 rect(8,8,66,14,black);rect(12,12,4,5,red);label(21,11,"STICK CAM",.94f,paper);
 float meter=std::min(shutterAge*4.f,1.f);
 for(float side:{-1.f,1.f})for(float edge:{-1.f,1.f}){
  float x=center+side*(center-10-2*(1-meter)),y=edge<0?27:safeBottom-51;
  rect(side<0?x:x-10,y,10,1.5f,black);rect(x,edge<0?y:y-7,1.5f,8,black);
 }
 float cy=safeBottom-24;
 char pose[24];snprintf(pose,sizeof pose,"%s",poses[selfiePose]);
 button(1,center-rail-22,cy-12,rail-2,pose);
 button(2,center+24,cy-12,rail-2,"BACK");
 const bool active=(hovered>=0?hovered:focused)==0;
 const bool pressed=(pointerPress==0&&hovered==0)||keyPress==0;
 buttons.push_back({center-20,cy-20,40,40,0});
 shutterDisc(center,cy,19,black);shutterDisc(center,cy,17,active?red:paper);
 shutterDisc(center,cy,13,pressed?black:paper);label(center-9,cy-3,"SNAP",.84f,pressed?paper:black);
 if(photoStatus&&shutterAge<2.8f){
  float w=12+strlen(photoStatus)*5.5f;
  rect(center-w*.5f,safeBottom-63,w,13,black);label(center-w*.5f+6,safeBottom-60,photoStatus,.86f,paper);
 }
}
