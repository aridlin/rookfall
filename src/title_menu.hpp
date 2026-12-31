#pragma once

// A print in the same three inks and screen-space halftones as the dungeon.
// All geometry, including the player's atlas, goes in the normal UI batch.
namespace cover {
constexpr float spot=-1.f;
static void panel(vec2 a,vec2 b,vec2 c,vec2 d,float tone){
 int material=tone==spot?red:tone==0?black:tone==2?paper:15;
 quad(ui,vec3(a,0),vec3(b,0),vec3(c,0),vec3(d,0),tone==spot?1:tone,material);
}
static void box(float x,float y,float w,float h,float tone){
 panel({x,y},{x+w,y},{x+w,y+h},{x,y+h},tone);
}
static void stroke(vec2 a,vec2 b,float width,float tone){
 vec2 n=glm::normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
 panel(a+n,b+n,b-n,a-n,tone);
}
static void oval(vec2 center,vec2 radius,float tone){
 constexpr int n=48;
 const auto& arc=unitCircle(n);
 auto edge=[&](int i){return vec3(center+radius*vec2(arc[i].x,arc[i].y),0);};
 for(int i=0;i<n;++i)tri(ui,vec3(center,0),edge(i),edge(i+1),tone==spot?1:tone,tone==spot?red:15);
}

// Condensed 12 x 20 lettering. The R has a rook's parapet.
static void logotype(float x,float y,float w,float h){
 auto at=[&](float a,float b){return vec2(x+w*a/105,y+h*b/20);};
 auto bar=[&](float a,float b,float c,float d,float ink=0){
  panel(at(a,b),at(c,b),at(c,d),at(a,d),ink);
 };
 auto slant=[&](float a,float b,float c,float d,float width){
  panel(at(a,b),at(a+width,b),at(c+width,d),at(c,d),0);
 };
 bar(0,0,4,20);bar(3,0,9.3f,4);bar(3,9,9.3f,12.5f);
 panel(at(8,0),at(12,2.7f),at(12,10),at(8,12.5f),0);
 slant(5,11,8,20,4.6f);
 bar(2.5f,0,4.5f,1.9f,2);bar(6.7f,0,8.7f,1.9f,2);
 for(float o:{13.5f,27.f}){
  slant(o+2.7f,0,o,2.7f,6);slant(o+3.3f,0,o+6,2.7f,6);
  bar(o,2.7f,o+12,17.3f);
  slant(o,17.3f,o+2.7f,20,6);slant(o+6,17.3f,o+3.3f,20,6);
  bar(o+4,3.8f,o+8,16.2f,2);
 }
 bar(40.5f,0,44.5f,20);
 slant(48.5f,0,43,11,4.7f);slant(43.7f,9,48.5f,20,4.8f);
 bar(54.5f,0,58.7f,20);bar(58,0,65.8f,4);bar(58,8,64.3f,11.8f);
 slant(68.7f,0,65.3f,20,4.3f);slant(70.9f,0,74.3f,20,4.3f);
 bar(69,12.5f,75,16);
 for(float l:{80.f,93.5f}){bar(l,0,l+4.3f,20);bar(l+4,16,l+11.5f,20);}
}
static void skyline(float w,float h){
 const float cx=w*.5f,unit=std::min(w,h)/200.f;
 const float r=std::min(w*.334f,h*.342f),sun=h*.448f;
 box(0,0,w,h,2);
 oval({cx,sun},{r,r},spot);
 if(displayedTheme==FeltTheme||displayedTheme==StainedGlassTheme)oval({cx,sun},{r*.91f,r*.91f},1.88f);
 for(int i=0;i<5;i++)box(cx-r,sun+r*(.26f+.14f*i),r*2,r*(.012f+.008f*i),2);
 // Distant, broken battlements.
 auto tower=[&](float center,float y,float width,float tone,int slots){
  float left=center-width*.5f,d=width/6;
  box(left,y,width,h-y,tone);
  box(left+width*.69f,y,width*.31f,h-y,tone*.68f);
  box(left-1,y,width+2,d*.64f,tone*.53f);
  for(int i=0;i<4;i++)box(left-1+(width+2)*i*2/7,y-d,(width+2)/7,d,tone);
  for(int i=0;i<slots;i++)box(left+width*(.12f+.2f*i),y+d*1.6f,d*.42f,d*1.5f,tone>.8f?.7f:2.f);
 };
 for(float side:{-1.f,1.f}){
  auto along=[&](float t){return cx+side*w*t;};
  for(int i=2;i<7;i++){
   float high=h*(.64f-.032f*i+.024f*((i*11+int(side)+1)%4));
   tower(along(.075f+i*.054f),high,w*.062f,1.75f-.066f*i,2);
  }
  float wide=along(.34f),top=h*(side>0?.395f:.33f);
  tower(wide,top,.111f*w,.64f,3);
  box(wide-1,top-h*.127f,1,h*.14f,0);
  panel({wide,top-h*.122f},{wide+11*unit,top-h*.140f},
        {wide+10*unit,top-h*.102f},{wide,top-h*.077f},spot);
  tower(along(.405f),h*(side>0?.315f:.51f),.105f*w,.29f,2);
 }
 // Elevated rail line with the city visible through the arches.
 const float ledge=h*.626f,arch=w/11.f;
 box(0,ledge,w,h*.047f,1.43f);
 box(0,ledge-h*.017f,w,.85f,.95f);
 for(int i=0;i<33;i++)box(arch*(i+.5f)/3,ledge-h*.017f,.8f,h*.02f,.95f);
 for(int i=0;i<=11;i++){
  float x=i*arch,y=ledge+h*.045f;
  box(x-arch*.11f,y,.22f*arch,h-y,1.32f);
  for(float side:{-1.f,1.f})
   panel({x,y},{x+side*arch*.46f,y},{x+side*arch*.105f,y+arch*.29f},{x,y+arch*.29f},1.32f);
 }
 for(float side:{-1.f,1.f}){
  float edge=cx+side*w*.5f,in=edge-side*w*.105f,cap=side<0?h*.21f:h*.08f;
  panel({edge,0},{in,cap},{in,h},{edge,h},.15f);
  float lip=in-side*unit*6;
  panel({in,cap},{lip,cap+3*unit},{lip,h},{in,h},.56f);
  for(int i=1;i<5;i++){
   float y=cap+h*.13f*i;
   panel({edge,y-h*.06f},{in,y},{in,y+1.5f},{edge,y+1.5f-h*.06f},0);
   box(std::min(in,lip),y,6*unit,1,0);
  }
  float banner=edge-side*w*.051f;
  box(banner-5*unit,cap+h*.05f,10*unit,h*.29f,spot);
  panel({banner-5*unit,cap+h*.34f},{banner+5*unit,cap+h*.34f},
        {banner,cap+h*.34f+6*unit},{banner,cap+h*.34f+6*unit},spot);
  box(banner-unit,cap+h*.085f,2*unit,h*.055f,2);
 }
 for(int i=0;i<2;++i){
  auto point=[&](float t){return vec2(w*t,h*((i?.09f:.057f)*(1-t)-.098f*t+.27f*t*(1-t)));};
  for(int j=0;j<20;j++)stroke(point(j*.05f),point((j+1)*.05f),i?.7f:1.15f,0);
 }
 // A camera pointed at the player.
 float phase=coverScan();
 float sweep=phase<0?0:std::sin(Pi*phase);
 vec2 mount(w*.79f,h*.118f);
 box(mount.x-1,0,2,mount.y,0);
 auto arm=[&](float a,float b){return mount+unit*vec2(a+(.38f+.25f*sweep)*b,b-(.38f+.25f*sweep)*a);};
 panel(arm(-10,0),arm(9,0),arm(9,8),arm(-10,8),0);
 panel(arm(-12,1),arm(-10,1),arm(-10,7),arm(-12,7),spot);
 stroke(arm(-13,-1),arm(9,-1),unit*1.5f,0);
 stroke(arm(-7,1),arm(4,1),unit*.8f,2);
}
static void cameraTag(float top){
 box(9,top,48,13,0);box(13,top+4,5,5,spot);
 label(22,top+3,"CAM 01",.87f,paper);
}
static void scene(float w,float h,bool tag=true){
 skyline(w,h);
 const float cx=w*.5f,edge=h*.764f;
 auto tile=[&](int i,int j){
  float t=j/4.f,z=t*(.39f+.61f*t);
  return vec2(cx+w*std::clamp((i-.5f)*(.102f+.115f*z),-.5f,.5f),edge+(h-edge)*z);
 };
 for(int j=0;j<4;j++)for(int i=-5;i<6;i++)
  panel(tile(i,j),tile(i+1,j),tile(i+1,j+1),tile(i,j+1),(i+j)%2?1.96f:1.47f);
 box(0,edge-2,w,2,0);
 const int actor=playerActor(chosenRole,rookActor(equippedRook()));
 const float size=std::min(w*1.04f,h*(actor==5?.935f:actor==1?.99f:1.04f));
 const float ground=h*.864f;
 panel({cx-size*.17f,ground},{cx+size*.12f,ground},{cx+size*.44f,h},{cx+.07f*size,h},.43f);
 oval({cx,ground},{size*.30f,size*.057f},spot);
 oval({cx,ground},{size*.285f,size*.049f},2);
 oval({cx,ground},{size*.263f,size*.041f},.45f);
 titleRookCenter={cx,ground-size*(float(coverAnchor)/tileSize-.5f)};
 titleRookRadius={size*.435f,std::min(size*.42f,h*.425f)};
 coverPiece(cx,titleRookCenter.y,size,chosenRole,coverView());
 float phase=coverScan();
 if(phase>=0){
  float scan=4+(h-10)*phase;
  box(0,scan,8,1.4f,spot);box(w-8,scan,8,1.4f,spot);
 }
 if(tag&&w>145&&h>125)cameraTag(7);
}
static bool active(int id){return (hovered>=0?hovered:focused)==id;}
static bool pressed(int id){return id==keyPress||(id==pointerPress&&id==hovered);}
static void chevron(float x,float y,float side,float size,float tone){
 stroke({x-side*size*.5f,y-size},{x+side*size*.5f,y},size*.48f,tone);
 stroke({x-side*size*.5f,y+size},{x+side*size*.5f,y},size*.48f,tone);
}
static void rocker(float x,float y,float w,float h){
 const auto& role=roleData(chosenRole);
 buttons.push_back({x,y,w,h,titlePiece});
 const float cx=x+w*.5f,cy=y+h*.38f+(pressed(titlePiece)?1:menuContact.recoil(titlePiece));
 const bool selected=active(titlePiece);
 box(x,y,w,h,0);
 float off=std::min(86.f,w*.5f-12);
 if(selected){
  box(cx-off-9,cy-9,18,18,spot);box(cx+off-9,cy-9,18,18,spot);
  box(x,y,w,1.5f,spot);
 }
 for(float d:{-1.f,1.f})chevron(cx+d*off,cy,d,4,selected?2:spot);
 const bool locked=!pieceUnlocked(profile,chosenRole);
 char name[192];snprintf(name,sizeof name,"%s  /  %s",translated(role.name),translated(locked?lockLabel(chosenRole):role.ability));
 float scale=std::min(1.38f,(off*2-23)/literalWidth(name,1));
 literalLabel(cx-.5f*literalWidth(name,scale),cy-scale*3.8f,name,scale,paper);
 const char* hint=role.hint;
 if(locked&&chosenRole==PieceRole::Fishguy)hint="WORKSHOP / CODE";
 else if(locked){
  const auto& path=piecePaths[int(chosenRole)];
  snprintf(name,sizeof name,"%s  %s  %u/%u %s",translated(awards[path.award].goal),translated("OR"),
           unsigned(profile.lifetime.captures),path.captures,translated("CAPTURES"));
  hint=name;
 }
 const char* detail=translated(hint);
 scale=std::min(.82f,(w-10)/literalWidth(detail,1));
 literalLabel(cx-.5f*literalWidth(detail,scale),y+h*.762f-3.8f*scale,detail,scale,paper);
 for(int i=0;i<roleCount;i++){
  const float a=cx-5+(i-(roleCount-1)*.5f)*12,tone=i==int(chosenRole)?spot:1.2f;
  box(a,y+4,10,1.7f,tone);
  if(profile.crowns&(1u<<i)){
   for(int j:{0,4,8})box(a+j,y+2,2,2,tone);
  }
 }
}
static void glyph(int id,float x,float y,float tone){
 auto bar=[&](float a,float b,float w,float h){box(x+a,y+b,w,h,tone);};
 if(id==2){
  for(int j=0;j<3;j++){
   bar(0,1.5f+4*j,12,1.3f);bar(j==1?7:2,4*j,2.5f,4);
  }
 }else if(id==3){
  stroke({x+1,y+11},{x+9,y+3},2.4f,tone);
  stroke({x+1,y+1},{x+11,y+11},1.7f,tone);
  stroke({x+5,y+1},{x+11,y+7},4,tone);
 }else if(id==titleIndex){
  for(int i:{0,1}){float edge=x+i*12,spine=x+5+i*2;
   panel({edge,y+1},{spine,y+2.5f},{spine,y+11.5f},{edge,y+10},tone);}
 }else if(id==titleRoster){
  for(int i:{0,5,10})bar(i,1,2,6);
  bar(1,5,10,3);bar(1,9.5f,10,1.5f);
 }else if(id==titleMultiplayer){
  bar(1,1,4,4);bar(0,6,6,5);bar(8,2,3.5f,3.5f);bar(7,7,5,4);
 }else if(id==titleIncidents){
  bar(0,2,12,2);bar(1,0,2,2);bar(9,0,2,2);
  bar(0,4,1.5f,8);bar(10.5f,4,1.5f,8);bar(0,10.5f,12,1.5f);bar(4.5f,6,3,3);
 }else if(id==titleSandbox){
  for(int i:{0,1})for(int j:{0,1})bar(7*i,7*j,5,5);
 }else if(id==0){
  bar(5,0,2,12);bar(0,5,12,2);
 }else if(id==4){
  bar(5,0,2,6);bar(0,3,2,8);bar(10,3,2,8);bar(1,10,10,2);
 }
}
static void key(int id,float x,float y,float w,float height,const char* text){
 buttons.push_back({x,y,w,height,id});
 const bool hot=active(id),down=pressed(id),play=id==1,weapon=id==0&&savedRun.empty();
 const float depth=play?2.5f:1.5f,engage=menuContact.engagement(id);
 box(x+1.5f,y+depth,w-1.5f,height-depth,0);
 float lift=down?depth:menuContact.recoil(id)+(hot?0:1);
 x+=lift*.5f;y+=lift;w-=1.5f;height-=depth;
 const float cy=y+height*.5f;
 const bool lightSpot=displayedTheme==StainedGlassTheme||displayedTheme==Theme2011;
 const int ink=play&&!down?(lightSpot?black:paper):hot||down?paper:black;
 box(x,y,w,height,0);
 if((!hot||play)&&!down)box(x+1,y+1,w-2,height-2,play?spot:2);
 float left=x+5,available=w-10;
 const float tone=ink==paper?2:0;
 if(id==titleSlipstream){
  const float mark=hot||down?2:spot;
  const float cx=x+w*.5f;
  label(cx-labelWidth(text,1.14f)*.5f,cy-4.3f,text,1.14f,ink);
  // Swept wings and three staggered speed lines in the cover's spot ink.
  const float tip=x+w-8+(hot?engage:0);
  panel({tip-16,cy-1.3f},{tip-5,cy-1.3f},{tip,cy},{tip-16,cy+1.3f},mark);
  for(float side:{-1.f,1.f}){
   panel({tip-7,cy},{tip-13,cy+side*7},{tip-10,cy+side*7},{tip-3,cy},mark);
   panel({tip-17,cy},{tip-19,cy+side*3},{tip-17,cy+side*3},{tip-13,cy},mark);
  }
  for(int i=0;i<3;i++)box(x+7,cy-4+3*i,18-5*i,1.6f,mark);
 }else if(play){
  if(hot)box(x+4,cy-6,1.75f,12,tone);
  float tip=x+w-11+(down?2:hot?engage:0);
  stroke({tip-6,cy},{tip+3,cy},2,tone);chevron(tip+1,cy,1,4.6f,tone);
  fitLabel(left+6,cy-5.3f,available-23,text,1.39f,ink);
 }else if(weapon){
  upgradeIcon(weaponUpgradeIds[starting],left,cy-8,1,ink);
  fitLabel(left+20,cy-3.95f,available-31,text,1.04f,ink);
  chevron(x+w-9,cy,1,3.3f,hot?2:spot);
 }else{
  bool icon=id!=titleDifficulty&&w>54&&labelWidth(text,.72f)+23<w;
  float scale=std::min(id==2||id==3||id==titleIndex?.88f:1.f,(available-(icon?16:0))/labelWidth(text,1));
  float start=x+(w-labelWidth(text,scale)-(icon?16:0))*.5f;
  if(icon)glyph(id,start,cy-6,tone);
  label(start+(icon?16:0),cy-scale*3.8f,text,scale,ink);
  if(hot)box(x+2,cy-6,1.5f,12*engage,spot);
 }
}

static void actions(float x,float y,float w){
 // Narrow layouts fit the new key by reducing row height instead of
 // removing controls or cropping the artwork.
 const bool flight=flightUnlocked();
 const float fit=flight&&uw<310?.8f:1.f;
 auto row=[&](float offset){return y+11+fit*(offset-11);};
 const float divider=std::min(69.f,w*.35f),third=(w-8)/3;
 const bool resume=!savedRun.empty(),sandbox=sandboxAvailable();
 if(resume){
  fitLabel(x,y,w*.37f,"SAVED RUN",.87f,black);
  if(savedRun.size()>=sizeof(RunSave)){
   RunSave save;
   std::memcpy(&save,savedRun.data(),sizeof save);
   char stats[82];
   snprintf(stats,sizeof stats,"%s %02d   /   %s %d   /   %d HP",translated("FLOOR"),save.courtState.floor,
            translated("LV"),int(save.run.level),int(save.run.hp));
   float width=std::min(literalWidth(stats,.87f),w*.61f);
   fitLiteral(x+w-width,y,width,stats,.87f,black);
  }
  key(0,x,y+11,w,26*fit,pieceUnlocked(profile,chosenRole)?"NEW RUN":"VIEW ROSTER");
 }else{
  fitLabel(x,y,w-divider-6,"STARTING WEAPON",.87f,black);
  fitLabel(x+w-divider,y,divider,"ASCENSION",.87f,black);
  key(0,x,y+11,w-divider-4,26*fit,names[starting]);
  char tier[24];snprintf(tier,sizeof tier,"+%d / %dF",selectedDifficulty,campaignLength(selectedDifficulty));
  key(titleDifficulty,x+w-divider,y+11,divider,26*fit,tier);
 }
 key(1,x,row(41),w-divider-4,32*fit,cloudPlayUntil!=std::chrono::steady_clock::time_point{}?"CHECKING CLOUD SAVE":
  resume?"CONTINUE":pieceUnlocked(profile,chosenRole)?"ENTER DUNGEON":"VIEW ROSTER");
 key(titleIncidents,x+w-divider,row(41),divider,32*fit,"INCIDENTS");
 if(flight){
  key(titleSlipstream,x,row(77),w,23*fit,"SLIPSTREAM");
  y+=27*fit;
 }
 key(2,x,row(77),third,26*fit,"SETTINGS");
 key(3,x+third+4,row(77),third,26*fit,"WORKSHOP");
 key(titleIndex,x+2*third+8,row(77),third,26*fit,"INDEX");
 const int columns=2+int(sandbox)+int(titleButtons>4);
 const float width=(w-4*(columns-1))/columns;
 key(titleRoster,x,row(107),width,26*fit,"ROSTER");
 key(titleMultiplayer,x+width+4,row(107),width,26*fit,"MULTIPLAYER");
 if(sandbox)key(titleSandbox,x+2*(width+4),row(107),width,26*fit,"SANDBOX");
 if(titleButtons>4)key(4,x+w-width,row(107),width,26*fit,"QUIT");
 const float foot=row(145);
 box(x,foot-4,w,.7f,0);
 fitLabel(x,foot,w*.52f,touch?"DRAG TO MOVE":"WASD / ARROWS TO MOVE",.79f,black);
 const char* action=touch?"TAP OR DRAG ABILITY":"LEFT SHIFT FOR ABILITY";
 const float span=std::min(w*.45f,labelWidth(action,.79f));
 fitLabel(x+w-span,foot,span,action,.79f,black);
 if(saveError)fitLabel(x,foot+10,w,"SAVE UNAVAILABLE",.86f,red);
}
}
static void title(){
 using namespace cover;
 rect(0,0,uw,uh,paper);
 // Wide displays have two columns. Portrait gets the whole landing above
 // the controls. Nearly square windows place the name beside the landing.
 const bool wide=uw>=310,stack=!wide&&uh>=368;
 const float w=wide?std::min(211.f,uw*.49f):uw-24;
 const float edge=wide?uw-w-std::max(28.f,(uw-w)*.14f):stack?uw:uw*.436f;
 const float x=wide?edge+(uw-edge-w)*.5f:12;
 const float y=wide?(uh-267)*.5f+(flightUnlocked()?75:83):uh-173;
 const float wordH=std::min(41.f,w*.201f);
 const float artH=wide?uh:stack?y-wordH-23:y-10;
 const float band=std::clamp(artH*.19f,34.f,46.f);
 if(wide||stack){
  float margin=stack?21.f:0.f;
  const auto first=ui.size();
  scene(edge,artH-band-margin,!stack);
  if(stack){
   for(size_t i=first;i<ui.size();++i)ui[i].p.y+=margin;
   titleRookCenter.y+=margin;
   box(0,0,uw,margin,2);cameraTag(4);
  }
  rocker(0,artH-band,edge,band);
  if(wide)rect(edge,0,uw-edge,uh,paper);
  else rect(0,artH,uw,uh-artH,paper);
  logotype(x,y-13-wordH,w,wordH);
 }else{
  scene(edge,artH);
  rect(edge,0,uw-edge,artH,paper);
  rect(0,artH,uw,uh-artH,paper);
  const float half=uw-edge;
  rocker(edge,artH-34,half,34);
  const float height=std::min(artH-65,(half-14)*.23f);
  logotype(edge+7,(artH-14-height)*.5f,half-14,height);
 }
 mast();
 actions(x,y,w);
}
