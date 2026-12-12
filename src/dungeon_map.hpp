#pragma once

struct MapLayout {
 vec2 origin{};
 float cell=1,footer=0;
 vec2 project(vec2 world)const{return origin+(world/Dungeon::tile+vec2(Dungeon::side/2))*cell;}
 vec2 point(int index)const{return project(guideCellCenter(index));}
};
static MapLayout mapLayout;

static void mapStroke(vec2 a,vec2 b,float width,int ink){
 const vec2 delta=b-a;
 if(glm::dot(delta,delta)<.0001f)return;
 const vec2 side=glm::normalize(vec2(-delta.y,delta.x))*width*.5f;
 quad(ui,vec3(a-side,0),vec3(b-side,0),vec3(b+side,0),vec3(a+side,0),1,ink);
}

static void whiteMapMark(vec2 p,float size){
 rect(p.x-4*size,p.y-2*size,8*size,6*size,black);
 rect(p.x-3*size,p.y-size,6*size,4*size,paper);
 for(float side:{-1.f,1.f})
  tri(ui,vec3(p.x+side*4*size,p.y-size,0),vec3(p.x+side*size,p.y-size,0),
         vec3(p.x+side*4*size,p.y-5*size,0),1,black);
 rect(p.x-size,p.y,2*size,2*size,red);
}

static void waypointMapMark(vec2 p,float size){
 const vec2 top=p-vec2(0,5*size),right=p+vec2(4*size,-size),
            bottom=p+vec2(0,5*size),left=p-vec2(4*size,size);
 quad(ui,vec3(top,0),vec3(right,0),vec3(bottom,0),vec3(left,0),1,black);
 rect(p.x-1.5f*size,p.y-2*size,3*size,3*size,red);
}

static bool reachableMapCell(int index){
 return index>=0&&index<Dungeon::area&&dungeon.floor[index]&&dungeon.distance[index]>=0;
}

static void setMapWaypoint(int index){
 if(!reachableMapCell(index))return;
 mapCursor=waypointCell=index;waypointGeneration=dungeon.generation;
 focused=-1;renderRequested=true;
}

static int mapCellAt(vec2 point){
 if(whitePresent()&&glm::distance(point,mapLayout.project(whiteCenter))<7.f){
  const auto cell=Dungeon::cell(whiteCenter.x,whiteCenter.y);
  return Dungeon::index(cell.x,cell.z);
 }
 const auto coord=(point-mapLayout.origin)/mapLayout.cell;
 const int x=int(std::round(coord.x)),z=int(std::round(coord.y));
 int best=-1;
 float score=2.3f;
 for(int row=z-1;row<=z+1;++row)for(int col=x-1;col<=x+1;++col){
  if(!dungeon.open(col,row))continue;
  const int at=Dungeon::index(col,row);
  const vec2 difference=coord-vec2(col,row);
  const float distance=glm::dot(difference,difference);
  if(distance<score&&reachableMapCell(at)){best=at;score=distance;}
 }
 return best;
}

static bool dungeonMapPointer(int phase,vec2 point,bool finger){
 if(phase==0){
  mapPointerHeld=false;
  for(const auto& b:buttons)if(point.x>=b.x&&point.x<b.x+b.w&&point.y>=b.y&&point.y<b.y+b.h)return false;
  mapPointerHeld=point.y>=29&&point.y<mapLayout.footer;
  return mapPointerHeld;
 }
 if(!mapPointerHeld&&phase!=1)return false;
 if(phase==1){
  if(!finger&&point.y>=29&&point.y<mapLayout.footer){
   const int at=mapCellAt(point);
   if(at>=0&&at!=mapCursor){mapCursor=at;focused=-1;renderRequested=true;}
  }
  return mapPointerHeld;
 }
 mapPointerHeld=false;
 if(phase==2&&point.y>=29&&point.y<mapLayout.footer)setMapWaypoint(mapCellAt(point));
 return true;
}

static void dungeonMapKey(int key,bool repeat){
 if(key==5||key==mapKey){if(!repeat)closeDungeonMap();return;}
 if(key==4){if(!repeat)setMapWaypoint(mapCursor);return;}
 if(key==12||key==18){if(!repeat)invoke(1);return;}
 if(key<0||key>=4)return;
 const auto base=reachableMapCell(mapCursor)?mapCursor:dungeon.source;
 if(!reachableMapCell(base))return;
 const vec2 from(base%Dungeon::side,base/Dungeon::side);
 const vec2 directions[]={{-1,0},{1,0},{0,-1},{0,1}};
 const vec2 heading=directions[key];
 float best=1.e6f;
 int nearest=base;
 for(int at=0;at<Dungeon::area;++at){
  if(!reachableMapCell(at))continue;
  const vec2 diff=vec2(at%Dungeon::side,at/Dungeon::side)-from;
  const float forward=glm::dot(diff,heading);
  if(forward<=0)continue;
  const float score=forward+2.2f*std::abs(diff.x*heading.y-diff.y*heading.x);
  if(score<best){nearest=at;best=score;}
 }
 mapCursor=nearest;renderRequested=true;
}

static void renderDungeonMap(){
 const float bottom=uh-uh*bottomInsetPx/fh,footer=bottom-59;
 rect(0,0,uw,uh,paper);
 rect(9,8,3,14,red);label(17,7,"FLOOR MAP",1.3f,black);
 char floor[48];
 snprintf(floor,sizeof floor,"%02d / %s",court.floor,floorNames[floorThemeIndex(court.floor)]);
 fitLabel(17,19,uw-100,floor,.76f,black);
 button(0,uw-65,4,56,"BACK");
 rect(8,29,uw-16,footer-29,black);
 for(int x=18;x<uw-10;x+=12)for(int y=39;y<footer-2;y+=12)rect(x,y,.75f,.75f,paper);
 int minX=Dungeon::side,minZ=Dungeon::side,maxX=0,maxZ=0;
 for(int z=0;z<Dungeon::side;++z)for(int x=0;x<Dungeon::side;++x)if(dungeon.open(x,z)){
  minX=std::min(minX,x);maxX=std::max(maxX,x);minZ=std::min(minZ,z);maxZ=std::max(maxZ,z);
 }
 const float step=std::min((uw-44)/(maxX-minX+1.f),(footer-48)/(maxZ-minZ+1.f));
 mapLayout={vec2(uw*.5f,(footer+29)*.5f)-vec2(minX+maxX,minZ+maxZ)*(step*.5f),step,footer};
 for(int z=minZ;z<=maxZ;++z)for(int x=minX;x<=maxX;){
  if(!dungeon.open(x,z)){++x;continue;}
  int end=x+1;
  while(end<=maxX&&dungeon.open(end,z))++end;
  const vec2 p=mapLayout.origin+vec2(x-.5f,z-.5f)*step;
  rect(p.x,p.y,(end-x)*step,step+.03f,paper);
  x=end;
 }
 // Draw only the edges that border solid walls.
 for(int z=minZ;z<=maxZ;++z)for(int x=minX;x<=maxX;++x)if(dungeon.open(x,z)){
  const vec2 p=mapLayout.origin+vec2(x-.5f,z-.5f)*step;
  if(!dungeon.open(x-1,z))rect(p.x,p.y,.55f,step,red);
  if(!dungeon.open(x+1,z))rect(p.x+step-.55f,p.y,.55f,step,red);
  if(!dungeon.open(x,z-1))rect(p.x,p.y,step,.55f,red);
  if(!dungeon.open(x,z+1))rect(p.x,p.y+step-.55f,step,.55f,red);
 }
 if(hasWaypoint()){
  updateLootGuide(mat4(1));
  vec2 from=mapLayout.project({g.x,g.z});
  for(size_t i=lootGuide.firstVisible;i<lootGuide.turns.size();++i){
   const vec2 to=mapLayout.project(lootGuide.turns[i]);
   mapStroke(from,to,2.7f,black);mapStroke(from,to,1.55f,red);from=to;
  }
  waypointMapMark(mapLayout.point(waypointCell),1);
 }
 for(const auto& drop:drops)if(drop.type==Loot::Seal||drop.type==Loot::Crown){
  const vec2 p=mapLayout.project({drop.x,drop.z});
  rect(p.x-2,p.y-2,4,4,black);rect(p.x-1,p.y-1,2,2,paper);
 }
 const auto& boss=units[kingSlot];
 if(court.summoned&&!court.defeated&&boss.hp>0){
  const vec2 p=mapLayout.project({boss.x,boss.z});
  rect(p.x-3,p.y-2,6,5,black);rect(p.x-2,p.y-3,1,2,black);
  rect(p.x+1,p.y-3,1,2,black);rect(p.x-1.5f,p.y,3,1,red);
 }
 if(whitePresent())whiteMapMark(mapLayout.project(whiteCenter),1.2f);
 const vec2 rook=mapLayout.project({g.x,g.z});
 rect(rook.x-3,rook.y-3,6,6,black);rect(rook.x-2,rook.y-2,4,4,red);
 if(reachableMapCell(mapCursor)&&mapCursor!=waypointCell){
  const vec2 p=mapLayout.point(mapCursor);
  const float r=std::max(3.5f,step*.56f);
  rect(p.x-r,p.y-r,2*r,1.1f,black);rect(p.x-r,p.y+r-1,2*r,1.1f,black);
  rect(p.x-r,p.y-r,1.1f,2*r,black);rect(p.x+r-1,p.y-r,1.1f,2*r,black);
 }
 rect(11,footer+8,5,5,red);label(20,footer+7,"YOU",.75f,black);
 if(hasWaypoint()){waypointMapMark({60,footer+10},.75f);label(67,footer+7,"WAYPOINT",.75f,black);}
 if(whitePresent()){
  const float x=uw-13-labelWidth("BUNT WHITE",.75f);
  whiteMapMark({x-8,footer+10},.75f);
  label(x,footer+7,"BUNT WHITE",.75f,black);
 }
 if(hasWaypoint())button(1,8,footer+18,93,"CLEAR PIN");
 label(9,footer+49,touch?"TAP THE MAP TO PIN":"CLICK THE MAP OR USE ARROWS + ENTER",.68f,black);
}
