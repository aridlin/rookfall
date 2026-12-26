#pragma once
// Ink is printed first. The same meshes and materials used in combat are
// then projected over each plate, leaving the two silhouettes side by side.
static void choiceScreen(){
 const bool weapon=screen==Screen::Evolution;
 const bool tape=!weapon&&landmarks[decisionIndex].kind==LostRecording;
 const bool wide=uw>=342;
 const bool waiting=weapon&&onlineMatch()&&onlineSeat!=evolutionSeat;
 const float width=std::min(uw-24,wide?486.f:284.f);
 const float height=std::min(uh-20,wide?256.f:320.f);
 const float start=(uw-width)*.5f,y=(uh-height)*.5f;
 const int slot=evolutionSlot;
 const char* heading=weapon?"EVOLUTION":tape?"LAST RECORDING":"FOUNDRY MAINS";
 char info[96],prize[96];
 if(weapon){
  const int count=(evolutionSeat?guestBuild.mastery:mastery).kills[slot];
  snprintf(info,sizeof info,"%s  /  %d %s",translated(catalog[weaponUpgradeIds[slot]].title),count,translated("KILLS"));
 }else if(tape){
  const int id=recordingPrize();
  snprintf(prize,sizeof prize,"DEFEAT YOUR OLD BUILD TO CLAIM %s.",id<0?"25 ZŁ":translated(catalog[id].title));
  snprintf(info,sizeof info,"%s  /  LV %d  /  %s",roleInfo[night.tape.role].name,night.tape.level,catalog[weaponUpgradeIds[night.tape.primary]].title);
 }else snprintf(info,sizeof info,"FLOOR  %02d",court.floor);
 const float header=wide?40:43;
 const float dw=wide?(width-10)*.5f:width;
 const float dh=(height-header-27-(wide?0:8))/(wide?1:2);
 const float t=accessibilityMode?1:smooth(0.f,.22f,screenAge);
 const float top=y+header;
 const float end=y+height;
 cover::box(0,0,uw,uh,1.66f);
 rect(start-6,y-5,width+12,height+10,paper);
 rect(start,y,4,wide?26:31,red);
 fitLabel(start+10,y+1,wide?width*.55f:width-16,heading,wide?2.7f:1.9f,black);
 if(wide){
  const float right=std::min(width*.40f,labelWidth(info,1.11f)+16);
  rect(start+width-right,y+5,right,19,black);
  fitLabel(start+width-right+7,y+10,right-12,info,1.11f,paper);
 }else fitLabel(start+10,y+22,width-16,info,1,black);
 rect(start,y+header-7,width,1,black);
 rect(start,y+header-7,width*std::min(1.f,screenAge/choiceDelay),2,red);
 struct Stage{float x,y,s;};
 Stage stages[2]{};
 for(int i=0;i<2;i++){
  const float x=start+(wide?i*(dw+10):0),base=top+(wide?0:i*(dh+8));
  const bool hot=!waiting&&cover::active(i);
  const float down=cover::pressed(i)?2.f:hot?-1.5f*menuContact.engagement(i):0.f;
  const float a=base+down+(1-t)*(i?8.f:4.f);
  if(!waiting)buttons.push_back({x,base,dw,dh,i});
  const float size=wide?dh-63:std::min(dw*.43f,dh-7);
  const float cx=wide?x+dw*.5f:x+size*.5f+3;
  const float cy=wide?a+size*.5f+3:a+dh*.5f;
  stages[i]={cx-size*.5f,cy-size*.5f,size};
  const float division=wide?a+dh-56:a+2;
  const float copy=wide?x+2:x+size+5;
  const float lineWidth=x+dw-copy-10;
  rect(x+2,base+3,dw,dh,hot?red:black);
  rect(x,a,dw,dh,hot?red:black);rect(x+1.5f,a+1.5f,dw-3,dh-3,paper);
  for(int j=0;j<4;j++){
   const float span=(wide?dw-3:size+4);
   cover::box(x+1.5f,a+1.5f+j*3,span,3,1.67f+j*.08f);
  }
  cover::oval({cx,cy+size*.36f},{size*.39f,size*.061f},hot?cover::spot:.34f);
  cover::oval({cx,cy+size*.36f},{size*.36f,size*.045f},1.42f);
  if(wide)for(float s:{-1.f,1.f})for(int tick=-4;tick<=4;tick++){
   float w=tick==0?10:tick%2==0?6:3;
   rect(x+dw*.5f+(dw*.5f-8)*s-(s>0?w:0),cy+tick*6,w,.8f,tick?black:red);
  }
  rect(copy,division,x+dw-copy-2,dh-(division-a)-2,hot?black:paper);
  rect(copy,division,x+dw-copy-2,1.3f,hot?red:black);
  const int ink=hot?paper:black;
  const char* title=weapon?formName(slot,i+1):tape?(i?"RECRUIT":"FIGHT"):(i?"OVERDRIVE":"CUT POWER");
  const char* effect=weapon?formDetail(slot,i+1):tape?(i?"YOUR LAST BUILD FIGHTS BESIDE YOU FOR THIS FLOOR.":prize):
   (i?"PRESSES RUN 50% FASTER. EARN +1 XP PER KILL.":"STOP THE PRESSES. THE NEXT FLOOR GOES DARK.");
  const float inset=wide?7:5,dy=wide?8:std::max(7.f,(dh-51)*.46f);
  rect(copy+inset,division+dy,14,14,hot?red:black);
  label(copy+inset+4,division+dy+3,i?"2":"1",1,paper);
  fitLabel(copy+inset+19,division+dy+1,lineWidth-20-inset,title,wide?1.52f:1.35f,ink);
  readingLine(copy+inset,division+dy+20,lineWidth-inset,effect,wide?.96f:.93f,ink);
  if(!weapon&&!tape){
   const float r=size*.34f;
   for(float s:{-1.f,1.f}){
    float px=cx+s*r*.69f;
    rect(px-r*.12f,cy-r*.78f,r*.24f,1.56f*r,black);
    rect(px-r*.065f,cy-r*.69f,r*.13f,1.38f*r,red);
   }
   const float level=cy+r*(i?-.45f:.45f);
   rect(cx-r,level-r*.24f,2*r,.48f*r,black);
   cover::box(cx-r*.95f,level-r*.17f,1.9f*r,r*.29f,.59f);
   rect(cx-r*.6f,level-r*.15f,r*1.2f,.27f*r,red);
   for(int j=0;j<3;j++){
    const vec2 p(cx+(j-1)*r*.35f,cy+r*(i?.33f:-.33f));
    cover::stroke(p-vec2(.09f*r,0),p+vec2(0,i?-.1f*r:.1f*r),.058f*r,0);
    cover::stroke(p+vec2(.09f*r,0),p+vec2(0,i?-.1f*r:.1f*r),.058f*r,0);
   }
  }
 }
 if(!weapon)button(2,start+width-75,end-21,75,"LEAVE");
 if(waiting)fitLabel(start,end-13,width,evolutionSeat?"PLAYER 2 IS CHOOSING":"PLAYER 1 IS CHOOSING",1,black);
 else if(!touch)fitLabel(start,end-13,width-(weapon?0:79),wide?"1 / 2   CHOOSE     ARROWS + ENTER   CONFIRM":"1 / 2   OR   ENTER",.87f,black);
 if(!weapon&&!tape)return;
 glDisable(GL_DEPTH_TEST);
 useFlatInk(glm::ortho(0.f,uw,uh,0.f));drawIndexedUi(2,uploadUi(2));clearUi();
 for(int i=0;i<2;i++){
  const auto& stage=stages[i];
  const float anim=accessibilityMode?0:.19f+screenAge*.57f;
  if(weapon)skinStage(stage.x,stage.y,stage.s,stage.s,slot+1,equippedWeapon(slot),anim,i+1);
  else{
   const int skin=night.tape.skin,actor=playerActor(PieceRole(night.tape.role),rookActor(skin));
   if(actor==visitor::fish){
    visitorPortrait(stage.x+stage.s*.5f,stage.y+stage.s*.5f,stage.s,actor,i?views-2:2);
    continue;
   }
   const int cell=coverBase+coverSlot[actor]*views+(i?views-2:2);
   const float x=stage.x,y=stage.y,w=stage.s;
   quad(ui,{x,y,0},{x+w,y,0},{x+w,y+w,0},{x,y+w,0},cell,rookMaterial(skin));
   const vec2 uv[6]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
   for(int j=0;j<6;j++)ui[ui.size()-6+j].setSpriteCorner(uv[j]);
  }
 }
}
