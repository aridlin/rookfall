#pragma once

// A mechanical key has one moving face and a fixed contact underneath.
// Navigation lives in inputKey/pointer; these clocks never gate an action.
struct MenuContact {
 Screen page=Screen::Play;
 int face=-1,held=-1,released=-1;
 float focusAge=1,releaseAge=1;
 bool advance(float dt){
  const Screen current=roomSettingsOpen()?roomSettingsView:roomDraftVisible()?Screen::Upgrade:screen;
  if(current==Screen::Play||competitive(current)){
   page=current;held=released=face=-1;return false;
  }
  const int focus=roomSettingsOpen()?roomSettingsFocus:focused;
  const int next=hovered>=0?hovered:focus;
  const int press=keyPress>=0?keyPress:pointerPress==hovered?pointerPress:-1;
  focusAge+=dt;releaseAge+=dt;
  if(page!=current){
   page=current;face=next;released=-1;held=press;focusAge=releaseAge=1;
  }else{
   if(next!=face){
    if(sound&&next>=0&&next!=settingsDismiss&&focusAge>.055f)playClip(MenuDetentCue,.26f);
    face=next;focusAge=0;
   }
   if(held>=0&&press<0&&next==held){released=held;releaseAge=0;}
   held=press;
  }
  return !accessibilityMode&&(focusAge<.12f||releaseAge<.13f);
 }
 float recoil(int id)const{
  if(accessibilityMode||id!=released||releaseAge>=.12f)return 0;
  float t=releaseAge/.12f;
  return (1-t)*(1-t)*(2.f-8.f*t);
 }
 float engagement(int id)const{
  return id!=face||accessibilityMode?1.f:smooth(0.f,.11f,focusAge);
 }
};
static MenuContact menuContact;
// A press and release can both arrive between two draws. Sample the contact
// on the input event too, but never carry it to a newly opened page.
static void keyReleased(int id){
 if(menuContact.page==screen&&id>=0&&screen!=Screen::Play){
  menuContact.released=id;
  menuContact.held=-1;
  menuContact.releaseAge=0;
 }
}

static void inkMask(float x,float y,float w,float h,float coverage,int material){
 quad(ui,{x,y,0},{x+w,y,0},{x+w,y+h,0},{x,y+h,0},coverage,material);
}
static void registrationCorners(float x,float y,float w,float h,float arm,int ink){
 for(int i=0;i<4;i++){
  const bool right=i&1,bottom=i&2;
  float left=right?x+w-arm:x,top=bottom?y+h-1.5f:y;
  rect(left,top,arm,1.5f,ink);
  rect(right?x+w-1.5f:x,bottom?y+h-arm:y,1.5f,arm,ink);
 }
}
static void heldFeed(float x,float y,float w,float h){
 const float open=accessibilityMode?1.f:smooth(0,.15f,screenAge);
 // Keep a contact print of the current dungeon visible around the controls.
 if(!accessibilityMode)inkMask(0,0,uw,uh,.065f*open,10);
 float offset=4+(1-open)*8;
 registrationCorners(x-offset-1,y-offset-1,w+2*offset+2,h+2*offset+2,10,paper);
 registrationCorners(x-offset,y-offset,w+2*offset,h+2*offset,10,black);
}
static void royalSeal(float x,float y,float w,float h,float age){
 // The edge is permanently double-struck. A second outline travels into
 // registration once, leaving the glyph and lettering unobstructed.
 // The pressure line starts at the die and runs along the rail as it lands.
 float stamped=accessibilityMode?1.f:smooth(-.04f,.16f,age);
 rect(x+1,y+h-3,23+(w-25)*stamped,2,red);
 inkMask(x+1,y+1,w-2,2,.56f,39);
 if(!accessibilityMode&&age>=0&&age<.17f){
  float t=age/.17f,edge=1.f+5.f*(1.f-t)*(1.f-t);
  registrationCorners(x-edge,y-edge,w+2*edge,h+2*edge,3.f+4.f*(1.f-t),red);
 }
}
