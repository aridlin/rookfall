#pragma once

#include "match_art.hpp"

static void matchFrame(float x,float y,float w,float h,int ink){
 rect(x,y,w,1,ink);rect(x,y+h-1,w,1,ink);
 rect(x,y,1,h,ink);rect(x+w-1,y,1,h,ink);
}

static const Mesh& duelRoomMesh(){
 static const Mesh room=[]{
  Mesh mesh;
  const float x=duelLimit.x+.38f,z=duelLimit.y+.38f;
  constexpr float ceiling=3.55f;
  quad(mesh,{-x,0,-z},{-x,0,z},{x,0,z},{x,0,-z},1,12);
  quad(mesh,{-x,0,-z},{-x,ceiling,-z},{x,ceiling,-z},{x,0,-z},1,11);
  for(float side:{-1.f,1.f}){
   quad(mesh,{side*x,0,-z},{side*x,ceiling,-z},{side*x,ceiling,z},{side*x,0,z},0,11);
   box(mesh,{side*(x-.016f),.14f,0},{.045f,.085f,z*2},.44f,8);
   box(mesh,{side*(x-.016f),ceiling-.19f,0},{.045f,.073f,z*2},.65f,8);
   for(float dz:{-1.6f,1.3f}){
    box(mesh,{side*(x-.035f),1.04f,dz},{.085f,1.98f,1.08f},1,7);
    box(mesh,{side*(x-.085f),1.03f,dz},{.026f,1.83f,.92f},.84f,8);
    box(mesh,{side*(x-.11f),1.05f,dz+.28f},{.025f,.075f,.13f},1,6);
   }
  }
  box(mesh,{0,1.10f,-z+.042f},{1.55f,2.2f,.085f},1,7);
  box(mesh,{0,1.06f,-z+.094f},{1.37f,2.03f,.025f},.91f,8);
  box(mesh,{0,1.04f,-z+.116f},{.028f,1.99f,.02f},1,7);
  box(mesh,{0,2.14f,-z+.13f},{.32f,.074f,.03f},1,6);
  for(float px:{-3.1f,3.1f}){
   box(mesh,{px,.013f,-z+.33f},{.57f,.016f,.085f},1,6);
   box(mesh,{px,.015f,z-.33f},{.57f,.018f,.085f},1,6);
  }
  return mesh;
 }();
 return room;
}

static void duelStage(float x,float y,float w,float h){
 const float aspect=w/h;
 const vec2 center=duel.running?glm::clamp((duel.players[0].position+duel.players[1].position)*.12f,vec2(-.55f),vec2(.55f)):vec2(0);
 const float zoom=std::max(1.f,1.35f/aspect);
 const vec3 look(center.x,.34f,center.y-.12f);
 const vec3 eye(center.x,7.8f*zoom,center.y+5.85f*zoom);
 mat4 vp=glm::perspective(glm::radians(59.f),aspect,.07f,65.f)*glm::lookAt(eye,look,vec3(0,1,0));
 Mesh flat=duelRoomMesh();
 for(int side=0;side<2;++side){
  const auto& player=duel.players[side];
  vec2 position=duel.running?player.position:vec2(side?2.45f:-2.45f,0);
  vec2 facing=duel.running?player.facing:vec2(side?-1:1,0);
  vec3 center(position.x,.022f,position.y);
  int ink=side?6:7;
  ring(flat,center,.52f,.06f,0,2*Pi,1,ink);
  if(player.wind>0||player.strike>0){
   const bool active=player.strike>0;
   vec3 base(player.origin.x,.030f,player.origin.y),end(player.target.x,.030f,player.target.y);
   vec3 aim(player.attackDirection.x,0,player.attackDirection.y),across(-aim.z,0,aim.x);
   if(player.role==DuelKing){
    for(int z=-1;z<=1;++z)for(int col=-1;col<=1;++col){
     if(!duelKingMark({float(col),float(z)},player.diagonal))continue;
     vec3 tile=end+vec3(float(col),0,float(z));
     if(std::abs(tile.x)>4.f||std::abs(tile.z)>2.f)continue;
     box(flat,tile,{.94f,.012f,.94f},active?1.f:.29f,active?6:10);
     if(!active)ring(flat,tile+vec3(0,.01f,0),.24f,.027f,0,2*Pi,1,6);
    }
   }else if(player.role==DuelHopper){
    ring(flat,end,.56f,active?.085f:.04f,0,2*Pi,1,6);
   }else{
    if(player.role==DuelPin){
     float width=active?.18f:.037f;
     int segments=active?1:12;
     for(int i=0;i<segments;++i){
      vec3 a=glm::mix(base,end,float(i)/segments),b=glm::mix(base,end,(i+(active?1.f:.61f))/segments);
      quad(flat,a-across*width,a+across*width,b+across*width,b-across*width,1,6);
     }
    }else if(player.role==DuelPawn){
     ring(flat,base,.86f,.046f,atan2f(aim.z,aim.x)-.58f,1.16f,1,6);
    }else{
     float width=player.role==DuelSentry?.31f:.10f;
     for(int i=1;i<=6;++i){
      vec3 mark=glm::mix(base,end,float(i)/7);
      tri(flat,mark+aim*.15f,mark-across*width-aim*.10f,mark+across*width-aim*.10f,1,6);
     }
    }
   }
  }
  if(player.role==DuelHopper&&player.strike>0){
   float t=duelStrike(player.role)-player.strike;
   center.y+=std::max(0.f,2.65f*t-5.5f*t*t);
  }
  if(player.wind>0||player.strike>0)facing=player.attackDirection;
  constexpr int model[]={2,1,1,3,0,5};
  if(player.role==DuelKing){
   static const Mesh king=makeIronKing();
   auto pose=glm::rotate(glm::translate(mat4(1),center),atan2f(facing.x,facing.y),vec3(0,1,0));
   pose=glm::scale(pose,vec3(.83f));
   appendPosedWeapon(flat,king,pose);
  }else{
   if(player.role==DuelSentry){
    Unit frame{};frame.kind=2;frame.hp=1;frame.heading=atan2f(facing.x,facing.y);
    enemyTell(flat,frame,center);
   }
   matchPiece(flat,center,model[player.role],side,atan2f(facing.x,facing.y),1.25f,player.hit>0);
  }
 }
 drawMatchScene(vp,flat,x,y,w,h);
}

static void duelScreen(){
 duelStage(0,0,uw,uh);
 float edge=9,bar=std::min(106.f,(uw-68)*.46f);
 rect(0,0,uw,34,paper);rect(0,33,uw,1,black);
 char line[52];
 snprintf(line,sizeof line,"%02d / %d-%d",int(std::ceil(duel.time)),duel.players[0].rounds,duel.players[1].rounds);
 label((uw-labelWidth(line,1.2f))*.5f,11,line,1.2f,black);
 for(int side=0;side<2;++side){
  const auto& player=duel.players[side];const auto& role=duelRoles[player.role];
  float at=side?uw-bar-edge:edge;
  snprintf(line,sizeof line,"%s / %s",roomPlayerLabel(side),role.name);
  fitLabel(at,7,bar,line,1.02f,side?red:black);
  if(!duel.running)fitLabel(at,20,bar,player.ready?"READY":role.attack,.79f,black);
  else{
   float segment=std::min(12.f,bar*.165f);
   for(int i=0;i<5;++i){
    rect(at+i*segment,21,segment-2,5,black);
    rect(at+i*segment+.7f,21.7f,segment-3.4f,3.6f,i<player.hp?red:paper);
   }
   rect(at,27,segment*5-2,2,black);
   rect(at,27,(segment*5-2)*std::clamp(1-player.cooldown/role.wait,0.f,1.f),2,red);
  }
 }
 if(touch){
  float controls=std::min(61.f,uw*.26f);
  button(30,edge,uh-28,controls,duel.running?"STRIKE":"READY");
  button(31,edge+controls+4,uh-28,controls,duel.running?"DODGE":"PIECE");
 }else if(!duel.running){
  float w=uw-88;
  rect(edge,uh-26,w,15,paper);
  fitLabel(edge+4,uh-22,w-8,onlineMatch()?"E: PIECE / SPACE: READY":"P1   E: PIECE / SPACE: READY     P2   L: PIECE / R SHIFT: READY",.83f,black);
 }
 if(duel.winner>=0||duel.between>0){
  if(duel.winner>=0)snprintf(line,sizeof line,"%s WINS",roomPlayerLabel(duel.winner));
  else snprintf(line,sizeof line,"NEXT ROUND");
  float width=std::min(uw-16.f,labelWidth(line,1.7f)+25);
  rect((uw-width)/2,uh*.49f-9,width,28,black);fitLabel((uw-width)/2+12,uh*.49f,width-24,line,1.7f,paper);
 }
 button(0,uw-64,uh-28,54,"LEAVE");
 if(duel.winner>=0)button(1,(uw-74)*.5f,uh*.49f+25,74,"REMATCH",true);
}

struct CheckerView {
 float x=0,y=0,w=0,h=0;
 mat4 unproject{1.f};
};
static CheckerView checkerViews[2];
static int checkerTileAt(vec2 pointer){
 for(int side=0;side<2;++side){
  const auto& view=checkerViews[side];
  if(view.w<=0||view.h<=0||pointer.x<view.x||pointer.y<view.y||
     pointer.x>=view.x+view.w||pointer.y>=view.y+view.h)continue;
  vec2 clip((pointer.x-view.x)/view.w*2-1,1-(pointer.y-view.y)/view.h*2);
  vec3 a(view.unproject*glm::vec4(clip,-1,1)),b(view.unproject*glm::vec4(clip,1,1));
  vec3 ground=a+(b-a)*((.10f-a.y)/(b.y-a.y));
  int x=int(std::floor(ground.x+.5f)),z=int(std::floor(ground.z+.5f));
  if(x>=0&&x<boardWidth&&z>=0&&z<boardHeight)return 100+side*boardWidth*boardHeight+z*boardWidth+x;
 }
 return -1;
}

static void checkerBoardStage(int side,float x,float y,float w,float h){
 const auto& lane=checkerBattle.lane[side];
 const float aspect=w/h,scale=std::max(3.92f,4.77f/aspect);
 const vec3 center((boardWidth-1)*.5f,.14f,(boardHeight-1)*.5f);
 mat4 vp=glm::ortho(-scale*aspect,scale*aspect,-scale,scale,.1f,30.f)*
  glm::lookAt(center+vec3(1.86f,8.65f,5.45f),center,vec3(0,1,0));
 checkerViews[side]={x,y,w,h,glm::inverse(vp)};
 Mesh mesh;
 box(mesh,{center.x,-.24f,center.z},{boardWidth+.08f,.51f,boardHeight+.08f},.44f,8);
 for(int z=0;z<boardHeight;++z)for(int slot=0;slot<boardWidth;++slot){
  bool track=checkerRoad(slot,z);
  float level=track?.06f:.13f;
  vec3 at(slot,level,z);
  box(mesh,{at.x,level*.5f,at.z},{.975f,level,.975f},track?.24f:.91f,8);
  if(track){
   for(float sign:{-1.f,1.f}){
    if(!checkerRoad(slot+int(sign),z))
     box(mesh,{at.x+sign*.465f,level+.012f,at.z},{.025f,.021f,.975f},.58f,8);
    if(!checkerRoad(slot,z+int(sign)))
     box(mesh,{at.x,level+.012f,at.z+sign*.465f},{.975f,.021f,.025f},.58f,8);
   }
  }
  if(lane.x==slot&&lane.y==z){
   for(float sign:{-1.f,1.f}){
    box(mesh,{at.x+sign*.45f,level+.026f,at.z},{.043f,.022f,.92f},1,6);
    box(mesh,{at.x,level+.026f,at.z+sign*.45f},{.92f,.022f,.043f},1,6);
   }
  }
  const auto& tower=lane.tower[z*boardWidth+slot];
  if(!tower.level)continue;
  float yaw=atan2f(tower.target.x-at.x,tower.target.y-at.z);
  matchPiece(mesh,at,tower.kind,side,yaw,.78f+.07f*tower.level);
  if(tower.fire>0){
   vec3 target(tower.target.x,.19f,tower.target.y);
   tube(mesh,at+vec3(0,.60f,0),target,.012f,.031f,5,1,6);
  }
  for(int pip=0;pip<tower.level;++pip)
   box(mesh,{at.x-.14f+pip*.13f,level+.025f,at.z+.38f},{.085f,.033f,.11f},1,6);
 }
 for(const auto& unit:lane.checker){
  if(unit.along<.48f||unit.along>pathLength-.48f)continue;
  vec2 pos=checkerPosition(unit.along);
  float size=.24f+.028f*unit.kind;
  for(int step=0;step<=unit.kind;++step){
   vec3 base(pos.x,.075f+step*.071f,pos.y);
   int top=unit.slow>0||unit.kind==2?6:8;
   tube(mesh,base,base+vec3(0,.054f,0),size+.021f,size,12,.87f,top);
  }
 }
 drawMatchScene(vp,mesh,x,y,w,h);
}

static void checkerLaneScreen(int side,float x,float y,float tile){
 const auto& lane=checkerBattle.lane[side];
 const float w=boardWidth*tile,h=boardHeight*tile;
 const int playerInk=side?red:black;
 char line[100];
 snprintf(line,sizeof line,"%s / %d LIVES    %d M    +%d",roomPlayerLabel(side),lane.lives,lane.cash,lane.income);
 fitLabel(x,y-14,w,line,1.06f,playerInk);
 checkerBoardStage(side,x,y,w,h);
 matchFrame(x-1,y-1,w+2,h+2,black);
 float third=(w-4)/3,at=y+h+4;
 snprintf(line,sizeof line,"%s / %d",towers[lane.style].name,towers[lane.style].price);
 button(10+side*4,x,at,third,line);
 const auto& selected=lane.tower[lane.y*boardWidth+lane.x];
 if(selected.level>0&&selected.level<3)snprintf(line,sizeof line,"UP %d",towers[selected.kind].price*selected.level);
 else snprintf(line,sizeof line,selected.level?"MAX":"BUILD");
 button(11+side*4,x+third+2,at,third,line);
 snprintf(line,sizeof line,"SEND %d",checkers[lane.send].price);
 button(12+side*4,x+2*third+4,at,third,line);
 const char* detail=lane.notice>0?lane.message:towers[lane.style].ability;
 fitLabel(x,at+30,w,detail,.72f,lane.notice>0?red:black);
 snprintf(line,sizeof line,"SEND: %s",checkers[lane.send].name);
 fitLabel(x,at+42,w,line,.79f,black);
 buttons.push_back({x,at+38,w,15,13+side*4});
}
static void checkerScreen(){
 bool stacked=uw<325;
 const float cell=stacked?std::min((uh-184)/12,(uw-22)/7):std::min({(uw-28)/14,(uh-117)/6,33.f});
 const float boardW=cell*boardWidth;
 const float left=stacked?(uw-boardW)/2:(uw-(2*boardW+12))/2,top=46;
 label(left,16,"CHECKER SIEGE",1.58f,black);
 button(0,uw-64,4,54,"LEAVE");
 for(int side=0;side<2;++side)checkerLaneScreen(side,left+(stacked?0:side*(boardW+12)),top+(stacked?side*(cell*boardHeight+74):0),cell);
 char line[64];
 if(checkerBattle.winner<0){
  snprintf(line,sizeof line,"WAVE %d     INCOME IN %d",checkerBattle.round+1,int(std::ceil(checkerBattle.payout)));
  fitLabel(left,stacked?29:top+cell*boardHeight+64,boardW,line,.83f,black);
 }else{
  int winner=checkerBattle.winner;
  if(winner==2)snprintf(line,sizeof line,"DRAW");else snprintf(line,sizeof line,"%s WINS",roomPlayerLabel(winner));
  float w=std::min(164.f,uw-30),x=(uw-w)/2,y=(uh-70)/2;
  rect(x,y,w,70,black);rect(x+1,y+1,w-2,68,paper);
  fitLabel(x+12,y+11,w-24,line,1.48f,red);
  buttons.erase(std::remove_if(buttons.begin(),buttons.end(),[](const auto& item){return item.id!=0;}),buttons.end());
  button(1,x+10,y+35,w-20,"REMATCH",true);
 }
}
