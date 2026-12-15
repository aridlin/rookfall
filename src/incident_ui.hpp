#pragma once
static_assert(std::size(lessonTypes)==std::size(enemyEntries));
static const char* contactName(const ContactStamp& hit){
 if(hit.enemy==balance::RecordingEnemy)return "LAST RECORDING";
 for(size_t i=0;i<std::size(lessonTypes);i++)if(lessonTypes[i]==hit.enemy)return enemyEntries[i].name;
 return hit.source==circuitSource?"LIVE RAIL":hit.source==hotPlateSource?"HOT PLATE":hit.source==5?"MINT":hit.source==6?"BLOOD CASTLE":"IMPACT";
}

static void drawTape(){
 const float width=replayWidth(),x=(uw-width)*.5f,y=(uh-240)*.5f;
 const float left=x+11,w=width-22;
 rect(x,y,width,240,paper);matchFrame(x-2,y-2,width+4,244,black);
 label(left,y+10,"REPLAY",1.82f,black);
 const int lesson=replayLesson();
 if(lesson>=0){
  char name[64];snprintf(name,sizeof name,"GUIDE / %s",enemyEntries[lesson].name);
  button(7,left+77,y+5,w-77,name);
 }else{
 const float section=std::min(69.f,(w-82)/2);
 button(0,left+w-2*section-2,y+5,section,"PREV");
 button(1,left+w-section,y+5,section,"NEXT");
 }
 if(!tape.available()){
  fitLabel(left,y+97,w,"NO SOLO FOOTAGE",1.12f,black);
  button(4,left,y+205,w,"BACK");
  return;
 }
 const int frame=tapePlayer.frame();
 const auto& f=tape.at(frame);
 const vec2 center(uw*.5f,y+100);
 const float scale=inPractice()?13.f:16.f;
 const vec2 focus=inPractice()?vec2(0):f.rook;
 const float half=w*.5f;
 auto project=[&](vec2 p){return center+(p-focus)*(scale/Dungeon::tile);};
 auto visible=[&](vec2 p){return std::abs(p.x-center.x)<half-6&&std::abs(p.y-center.y)<55;};
 rect(left,y+36,w,128,black);
 const auto cell=Dungeon::cell(focus.x,focus.y);
 const int across=int(half/scale)+2;
 for(int j=cell.z-5;j<=cell.z+5;j++)for(int i=cell.x-across;i<=cell.x+across;i++){
  if(!dungeon.open(i,j))continue;
  const vec2 p=project({Dungeon::center(i),Dungeon::center(j)});
  const float l=std::max(left+2,p.x-scale*.5f),r=std::min(left+w-2,p.x+scale*.5f);
  const float a=std::max(y+38,p.y-scale*.5f),b=std::min(y+162,p.y+scale*.5f);
  if(l<r&&a<b)rect(l,a,r-l,b-a,paper);
 }
 // The recorded targets survive the simulation clearing a completed attack.
 for(int i=0;i<f.markCount;i++){
  const auto tile=f.marks[i];
  const vec2 p=project({Dungeon::center(tile.x),Dungeon::center(tile.z)});
  if(!visible(p))continue;
  matchFrame(p.x-6,p.y-6,12,12,red);
  for(int row=-1;row<=1;++row)for(int col=-1;col<=1;++col)
   rect(p.x+col*3-.5f,p.y+row*3-.5f,1,1,red);
 }
 auto arc=[&](vec2 origin,float radius,float heading,float extent){
  vec2 prev{};
  bool prior=false;
  for(int n=0;n<=32;n++){
   const float a=heading-extent+n*(extent/16);
   const vec2 world=origin+radius*vec2(cosf(a),sinf(a)),at=project(world);
   const bool clear=visible(at)&&dungeon.clear(origin.x,origin.y,world.x,world.y,.06f);
   if(prior&&clear)mapStroke(prev,at,1.2f,red);
   if((n==0||n==32)&&extent<Pi&&clear&&visible(project(origin)))mapStroke(project(origin),at,1.1f,red);
   prev=at;prior=clear;
  }
 };
 for(int i=std::max(1,frame-12);i<=frame;i++){
  const vec2 a=project(tape.at(i-1).rook),b=project(tape.at(i).rook);
  if(visible(a)&&visible(b))mapStroke(a,b,1.4f,red);
 }
 for(int i=0;i<f.count;i++){
  const auto& piece=f.pieces[i];const vec2 p=project(piece.at);
  if(piece.warning&&!piece.royal){
   const vec2 end=project(piece.mark);
   if(piece.type==balance::BellEnemy)arc(piece.at,bellRadius,0,Pi);
   else if(piece.type==balance::SweeperEnemy){
    const auto dir=piece.mark-piece.at;
    arc(piece.at,sweeperReach,atan2f(dir.y,dir.x),sweeperHalfArc);
   }else if(piece.type==balance::MortarEnemy||piece.type==balance::HopperEnemy){
    arc(piece.mark,piece.type==balance::MortarEnemy?mortarRadius:hopperRadius,0,Pi);
    if(visible(end)){
     mapStroke(end-vec2(2),end+vec2(2),1.2f,red);
     mapStroke(end+vec2(2,-2),end+vec2(-2,2),1.2f,red);
    }
   }else if(visible(p)){
    // Clip long bishop rails at the edge instead of hiding the entire warning.
    const vec2 d=end-p;
    float t=1;
    if(d.x!=0)t=std::min(t,(center.x+std::copysign(half-3,d.x)-p.x)/d.x);
    if(d.y!=0)t=std::min(t,(center.y+std::copysign(60.f,d.y)-p.y)/d.y);
    mapStroke(p,p+d*t,1.5f,red);
   }
  }
  if(!visible(p))continue;
  const float size=piece.royal?5:3;
  rect(p.x-size,p.y-size,2*size,2*size,piece.warning?red:black);
  if(piece.royal){
   for(int tooth=-1;tooth<=1;++tooth)rect(p.x-1+tooth*3,p.y-5,2,2,paper);
  }
  if(piece.warning)rect(p.x-1,p.y-1,2,2,paper);
 }
 int event=frame;
 while(event>std::max(0,frame-6)&&!tape.at(event).check&&tape.at(event).contact.source<0)--event;
 const auto& selected=tape.at(event);
 const auto& hit=selected.contact;
 if(hit.source>=0||selected.check){
  const vec2 from=project(hit.source>=0?hit.origin:selected.impact.at),to=project(selected.rook);
  if(visible(from)&&visible(to)){
   mapStroke(from,to,1.7f,red);
   matchFrame(from.x-5,from.y-5,10,10,red);
  }
 }
 const auto player=project(f.rook);
 rect(player.x-4,player.y-4,8,8,black);rect(player.x-3,player.y-3,6,6,paper);
 rect(player.x-2,player.y-2,4,4,red);
 char text[96];
 snprintf(text,sizeof text,"%.1f S   /   HP %d",.1*(frame+1-tape.count),f.hp);
 fitLabel(left,y+169,w*.35f,text,.85f,black);
 if(hit.guarded)snprintf(text,sizeof text,"GUARD / %s",contactName(hit));
 else if(hit.lost)snprintf(text,sizeof text,"-%d HP / %s",hit.lost,contactName(hit));
 else snprintf(text,sizeof text,"%s",selected.check?(selected.impact.interrupted?"CHECK / INTERRUPT":"CASTLE CHECK"):"");
 if(*text)fitLabel(left+w*.38f,y+169,w*.62f,text,.88f,red);
 rect(left,y+191,w,3,black);
 auto position=[&](int i){return left+2+(w-4)*i/std::max(1,tape.count-1);};
 for(int i=0;i<tape.count;++i){
  const auto& stamp=tape.at(i).contact;
  if(tape.at(i).check)rect(position(i)-1,y+194,2,4,red);
  if(stamp.lost||stamp.guarded)rect(position(i)-1,y+185,2,6,stamp.lost?red:black);
 }
 const float cursor=position(frame);
 rect(left,y+191,cursor-left,3,red);
 rect(cursor-2,y+187,4,12,black);rect(cursor-1,y+188,2,10,paper);
 const bool hitAvailable=tape.lastHit()>=0;
 const float step=(w+2)/(hitAvailable?5:4);
 button(2,left,y+205,step-2,tapePlayer.paused?"PLAY":"PAUSE");
 button(3,left+step,y+205,step-2,tapePlayer.half?"0.5X":"1X");
 button(5,left+2*step,y+205,step-2,w<230?"RESET":"RESTART");
 if(hitAvailable)button(6,left+3*step,y+205,step-2,w<230?"HIT":"LAST HIT");
 button(4,left+w-step+2,y+205,step-2,"BACK");
}
static void drawEvolution(float x,float y,float width){
 const auto& entry=evolutions[indexPage];const int id=weaponUpgradeIds[indexPage];
 rect(x,y,width,32,black);upgradeIcon(id,x+6,y+5,1.3f,paper);
 fitLabel(x+36,y+10,width-40,entry.name,1.45f,paper);
 char text[160];snprintf(text,sizeof text,"%s %s 3 + %s",translated(catalog[id].title),translated("LV"),translated(catalog[entry.support].title));
 fitLabel(x,y+42,width,text,.93f,black);
 readingLine(x,y+60,width,entry.effect,.86f,black);
 const char* link=indexPage==Hammer?"BOMB / BLASTS TRIGGER A FREE ECHO":
                  indexPage==Chair?"CARDS / SWEEP TWO TO FIRE A CROSS":
                  indexPage==ArcSlot?"SPOOL / FIRST RETURN HIT SHOCKS NEARBY PIECES":nullptr;
 if(link)fitLabel(x,y+78,width,link,.78f,red);
 if(indexParent==Screen::Paused){
  snprintf(text,sizeof text,"%s %d/3    %s %d/1    %s",translated("WEAPON"),std::min(rankOf(id),3),translated("SUPPORT"),std::min(rankOf(entry.support),1),evolved(indexPage)?translated("EVOLVED"):"");
  fitLabel(x,y+89,width,text,.86f,red);
 }
}
static void drawIncident(float x,float y,float width){
 const unsigned day=todayUTC();
 const auto& entry=incidents[incidentId(indexPage,day)];
 const auto& journal=profile.journal;
 const auto result=indexPage?journal.floors[entry.slot]:journal.day==day?journal.daily:IncidentResult{};
 char text[192];
 if(indexPage)snprintf(text,sizeof text,"%s / %02d",translated("SEALED FLOOR"),indexPage);
 else{
  const std::time_t time=std::time_t(day)*86400;
  char date[24]="";
  if(auto* utc=std::gmtime(&time))std::strftime(date,sizeof date,"%Y-%m-%d",utc);
  snprintf(text,sizeof text,"%s / %s UTC / %s",translated("DAILY"),date,translated(dailyRule[dailyBonus(day)]));
 }
 fitLabel(x,y,width,text,.82f,red);
 fitLabel(x,y+12,width,entry.name,1.35f,black);
 readingLine(x,y+28,width,entry.rule,.80f,black);
 constexpr const char* bosses[]={"IRON KING","GLASS REGENT","ARBITER","GATEKEEPER","HOLLOW KNIGHT"};
 snprintf(text,sizeof text,"%s %s 3 / %s / %s",translated(catalog[weaponUpgradeIds[entry.slot]].title),translated("LV"),translated(evolutions[entry.slot].name),translated(bosses[entry.boss]));
 fitLabel(x,y+49,width,text,.78f,black);
 if(result.attempts){
  snprintf(text,sizeof text,"%s %u / %u",translated("CLEARS"),result.clears,result.attempts);
  fitLabel(x,y+61,width*.48f,text,.79f,black);
  if(result.bestTicks){
   snprintf(text,sizeof text,"%s %.2f S",translated("BEST"),result.bestTicks/60.);
   fitLabel(x+width*.52f,y+61,width*.48f,text,.79f,red);
  }
 }
 if(indexParent==Screen::Title){
  button(5,x,y+76,width*.62f-2,"ENTER / SEPARATE RUN",true);
  button(6,x+width*.62f+2,y+76,width*.38f-2,"CUSTOM");
 }
 else fitLabel(x,y+82,width,"ENTER FROM THE TITLE SCREEN",.8f,black);
}
