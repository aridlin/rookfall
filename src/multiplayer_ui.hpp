#pragma once

#include "match_art.hpp"

static void matchFrame(float x,float y,float w,float h,int ink){
 rect(x,y,w,1,ink);rect(x,y+h-1,w,1,ink);
 rect(x,y,1,h,ink);rect(x+w-1,y,1,h,ink);
}

static void duelStage(float x,float y,float w,float h){
 const vec3 eye(0,8.2f,5.6f);
 mat4 vp=glm::ortho(-5.4f,5.4f,-3.15f,3.15f,.1f,20.f)*glm::lookAt(eye,vec3(0,.35f,0),vec3(0,1,0));
 Mesh flat;
 box(flat,{0,-.17f,0},{10.12f,.34f,5.82f},.46f,8);
 quad(flat,{-5,.003f,-2.86f},{5,.003f,-2.86f},{5,.003f,2.86f},{-5,.003f,2.86f},1,5);
 for(int i=-4;i<=4;++i){
  float offset=float(i);
  box(flat,{offset,.012f,0},{.018f,.004f,5.70f},.65f,10);
 }
 for(int i=-2;i<=2;++i)box(flat,{0,.013f,float(i)},{10.f,.006f,.018f},.65f,10);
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
 const float w=std::min({uw-24,uh*1.50f,(uh-99)/.59f}),h=w*.59f,x=(uw-w)/2,y=(uh-h-25)/2;
 duelStage(x,y,w,h);
 matchFrame(x,y,w,h,black);
 label(x,18,"PIECE DUEL",2,black);
 char line[52];
 snprintf(line,sizeof line,"%02d     %d : %d",int(std::ceil(duel.time)),duel.players[0].rounds,duel.players[1].rounds);
 label((uw-labelWidth(line,1.12f))/2,y-19,line,1.12f,black);
 for(int side=0;side<2;++side){
  const auto& player=duel.players[side];const auto& role=duelRoles[player.role];
  float at=side?x+w*.53f:x;
  snprintf(line,sizeof line,"P%d / %s",side+1,role.name);fitLabel(at,y+h+9,w*.46f,line,1.1f,side?red:black);
  if(!duel.running)fitLabel(at,y+h+27,w*.46f,player.ready?"READY":role.attack,.83f,black);
  else{
   for(int i=0;i<5;++i){
    rect(at+i*12,y+h+25,10,5,black);
    rect(at+i*12+.7f,y+h+25.7f,8.6f,3.6f,i<player.hp?red:paper);
   }
   rect(at,y+h+34,58,2,black);
   rect(at,y+h+34,58*(1-player.cooldown/role.wait),2,red);
  }
 }
 if(touch){
  float controls=std::min(58.f,w*.29f);
  float row=y+h+42;
  button(30,x,row,controls,duel.running?"STRIKE":"READY");
  button(31,x+controls+4,row,controls,duel.running?"DODGE":"PIECE");
 }else if(!duel.running){
  fitLabel(x,y+h+46,w,onlineMatch()?"E: PIECE / SPACE: READY":"P1   E: PIECE / SPACE: READY     P2   L: PIECE / R SHIFT: READY",.83f,black);
 }
 if(duel.winner>=0||duel.between>0){
  if(duel.winner>=0)snprintf(line,sizeof line,"P%d WINS",duel.winner+1);
  else snprintf(line,sizeof line,"NEXT ROUND");
  float width=labelWidth(line,1.7f)+25;
  rect((uw-width)/2,y+h*.49f-9,width,28,black);label((uw-width)/2+12,y+h*.49f,line,1.7f,paper);
 }
 button(0,uw-64,9,54,"LEAVE");
 if(duel.winner>=0)button(1,x+std::max(80.f,w-74),y+h+38,74,"REMATCH",true);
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
 snprintf(line,sizeof line,"P%d / %d LIVES    %d M    +%d",side+1,lane.lives,lane.cash,lane.income);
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
  if(winner==2)snprintf(line,sizeof line,"DRAW");else snprintf(line,sizeof line,"P%d WINS",winner+1);
  float w=std::min(164.f,uw-30),x=(uw-w)/2,y=(uh-70)/2;
  rect(x,y,w,70,black);rect(x+1,y+1,w-2,68,paper);
  label(x+12,y+11,line,1.48f,red);
  buttons.erase(std::remove_if(buttons.begin(),buttons.end(),[](const auto& item){return item.id!=0;}),buttons.end());
  button(1,x+10,y+35,w-20,"REMATCH",true);
 }
}
