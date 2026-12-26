#pragma once

static void rosterGoalAt(float x,float y,float width,PieceRole role){
 if(role==PieceRole::Fishguy){
  fitLabel(x,y,width,"ENTER THE CROSSOVER CODE",.92f,red);
  fitLabel(x,y+12,width,"WORKSHOP / CODE",.92f,black);
  return;
 }
 const auto& path=piecePaths[int(role)];
 char line[192];
 const char* goal=awards[path.award].goal;
 if(screen==Screen::Roster)fitLabel(x,y,width,goal,.92f,red);
 else{
  snprintf(line,sizeof line,"%s  /  %s",translated(roleData(role).name),translated(goal));
  fitLiteral(x,y,width,line,.88f,red);
 }
 y+=11;
 snprintf(line,sizeof line,"%s  %u / %u  %s",translated("OR"),unsigned(profile.lifetime.captures),path.captures,translated("LIFETIME CAPTURES"));
 fitLiteral(x,y,width,line,.92f,black);
 rect(x,y+11,width,3,black);
 rect(x,y+11,width*float(profile.lifetime.captures)/path.captures,3,red);
}
static void rosterGoal(float x,float y,float width){
 for(int i=1;i<coreRoleCount;++i){
  auto role=PieceRole(i);
  if(!pieceUnlocked(profile,role)){
   rosterGoalAt(x,y,width,role);
   return;
  }
 }
 char line[128];
 snprintf(line,sizeof line,"%s   %d / %d",translated("CROWNS"),crownCount(),crownGoal());
 fitLiteral(x,y,width,line,1.f,red);
 fitLabel(x,y+13,width,crownCount()==crownGoal()?"ALL HEIRLOOMS UNLOCKED":"WIN WITH EACH PIECE TO EARN ITS HEIRLOOM",.85f,black);
}
static void rosterStamp(float x,float y,bool crowned){
 rect(x,y,13,13,crowned?red:black);
 if(crowned){
  for(int j:{2,6,10})rect(x+j-1,y+3,2,4,paper);
  rect(x+2,y+5,9,3,paper);rect(x+2,y+9,9,1,paper);
 }else{
  rect(x+4,y+2,5,5,paper);rect(x+5,y+3,3,4,black);
  rect(x+3,y+6,7,5,paper);rect(x+6,y+7,1,2,black);
 }
}
// Break long shop descriptions on a space, keeping both lines legible at
// the narrowest portrait width. Avoid cutting UTF-8 in the middle of a glyph.
static void rosterDescription(float x,float y,float width,const char* key){
 const char* text=translated(key);
 const float size=.85f,total=literalWidth(text,size);
 if(total<=width){literalLabel(x,y+5,text,size,paper);return;}
 char first[208];
 snprintf(first,sizeof first,"%s",text);
 char* split=nullptr;
 float best=total;
 for(char* p=first;*p;++p)if(*p==' '){
  *p=0;
  float diff=std::abs(literalWidth(first,size)-total*.5f);
  if(diff<best){split=p;best=diff;}
  *p=' ';
 }
 if(split)*split=0;
 fitLiteral(x,y,width,first,size,paper);
 if(split)fitLiteral(x,y+9,width,split+1,size,paper);
}
static void drawRoster(float x,float y,float w){
 const float left=x+10,width=w-20,tile=(width-3*(roleCount-1))/roleCount;
 const int index=int(rosterRole);
 const bool unlocked=pieceUnlocked(profile,rosterRole),won=unlocked&&(profile.crowns&pieceBit(rosterRole));
 const bool equipped=profile.heirloom==index+1;
 const auto& info=roleData(rosterRole);
 const auto& reward=heirloomFor(rosterRole);
 char line[192];
 snprintf(line,sizeof line,"%s  %d / %d",translated("CROWNS"),crownCount(),crownGoal());
 const float size=std::min(width*.40f,literalWidth(line,1));
 fitLiteral(left+width-size,y+15,size,line,1,red);
 for(int i=0;i<roleCount;++i){
  const float a=left+i*(tile+3),b=y+41;
  const auto role=PieceRole(i);
  const bool locked=!pieceUnlocked(profile,role);
  buttons.push_back({a,b,tile,51,i});
  rect(a,b,tile,51,i==index?red:black);
  float inset=i==index?2.f:1.f;
  rect(a+inset,b+inset,tile-2*inset,51-2*inset,paper);
  inkMask(a+inset,b+34,tile-2*inset,17-inset,.23f,39);
  coverPiece(a+tile*.5f,b+25,std::min(tile+2,52.f),role,2);
  if(locked&&i!=index)inkMask(a+inset,b+inset,tile-2*inset,51-2*inset,.24f,39);
  if(locked||(profile.crowns&pieceBit(role)))rosterStamp(a+tile-13,b,!locked);
  if(i==index||i==hovered||i==focused)rect(a,b+48,tile,3,red);
  if(i+1==profile.heirloom)rect(a+3,b+3,5,5,red);
 }
 snprintf(line,sizeof line,"%s   /   %s",translated(info.name),translated(info.ability));
 fitLiteral(left,y+99,width,line,1.35f,black);
 fitLabel(left,y+114,width,info.hint,.91f,black);
 if(!unlocked)rosterGoalAt(left,y+129,width,rosterRole);
 else{
  snprintf(line,sizeof line,"%s   /   %s",translated("EQUIPPED"),profile.heirloom?
    translated(heirloomFor(PieceRole(profile.heirloom-1)).name):translated("NONE"));
  fitLiteral(left,y+131,width,line,.93f,red);
  fitLabel(left,y+144,width,"ONE HEIRLOOM PER SOLO RUN",.82f,black);
 }
 rect(left,y+160,width,45,black);
 inkMask(left+width-32,y+160,32,45,.43f,39);
 fitLabel(left+6,y+163,width-38,won?"HEIRLOOM":"WIN WITH THIS PIECE TO UNLOCK",.78f,paper);
 fitLabel(left+6,y+173,width-38,reward.name,1.14f,paper);
 rosterDescription(left+6,y+185,width-38,reward.detail);
 const float gap=5,col=(width-2*gap)/3;
 if(unlocked)button(rosterSelect,left,y+212,won?col:col*2+gap,"SELECT",true);
 else fitLabel(left,y+220,2*col,lockLabel(rosterRole),1.01f,red);
 if(won)button(rosterEquip,left+col+gap,y+212,col,equipped?"REMOVE":"EQUIP");
 button(rosterBack,left+2*(col+gap),y+212,col,"BACK");
 if(saveError)fitLabel(left,y+239,width,"SAVE UNAVAILABLE",.78f,red);
}
