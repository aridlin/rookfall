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
 rect(p.x-3*size,p.y-size,2.7f*size,4*size,paper);
 for(float side:{-1.f,1.f})
  tri(ui,vec3(p.x+side*4*size,p.y-size,0),vec3(p.x+side*size,p.y-size,0),
         vec3(p.x+side*4*size,p.y-5*size,0),1,black);
 rect(p.x-3*size,p.y,2.7f*size,size,black);
 rect(p.x-.80f*size,p.y+2*size,1.6f*size,2*size,red);
}

static void waypointMapMark(vec2 p,float size){
 const vec2 top=p-vec2(0,5*size),right=p+vec2(4*size,-size),
            bottom=p+vec2(0,5*size),left=p-vec2(4*size,size);
 quad(ui,vec3(top,0),vec3(right,0),vec3(bottom,0),vec3(left,0),1,black);
 rect(p.x-1.5f*size,p.y-2*size,3*size,3*size,red);
}

enum class MapMark { Mint, Trial, BrassStash, FieldCache, Landmark, Repair, Seal, Crown, Boss, White, Chest, Cart, Brake };

static bool mapMintAvailable(){return !debt.active&&!mint.cleared;}
static bool mapTrialAvailable(){return !debt.active&&court.floor>=2&&!court.summoned&&trial.phase==TrialPhase::Ready;}

static void drawMapMark(MapMark kind,vec2 p,float scale){
 const auto block=[&](float x,float y,float width,float height,int ink){
  rect(p.x+x*scale,p.y+y*scale,width*scale,height*scale,ink);
 };
 switch(kind){
 case MapMark::Cart:
  block(-3,-2,7,4,black);block(-2,-1,5,2,red);block(-2,2,1,1,black);block(2,2,1,1,black);break;
 case MapMark::Brake:
  block(-2,1,5,1,black);block(0,-2,1,4,black);block(-1,-3,3,2,red);break;
 case MapMark::Mint:
  block(-2.5f,-2.5f,5,5,red);block(-1.5f,-1.5f,3,3,paper);block(-.5f,-.5f,1,1,black);
  break;
 case MapMark::Trial:
  block(-2.5f,-2.5f,5,5,black);block(-1.5f,-1.5f,3,3,red);
  break;
 case MapMark::Chest:
  block(-3.5f,-2.5f,7,5,black);block(-3.5f,-1,7,1,red);
  block(-1,-1.5f,2,2.6f,paper);break;
 case MapMark::BrassStash:
 case MapMark::FieldCache:
  block(-3,-2.5f,6,5,black);block(-2,-1.5f,4,3,paper);
  block(-1.7f,-.45f,3.4f,.9f,red);
  if(kind==MapMark::FieldCache)block(-.45f,-1.3f,.9f,2.6f,red);
  break;
 case MapMark::Landmark:
  block(-2,-2,4,4,black);block(-1,-1,2,2,paper);block(-.45f,-.45f,.9f,.9f,red);
  break;
 case MapMark::Repair:
  block(-.7f,-2.3f,1.4f,4.6f,black);block(-2.3f,-.7f,4.6f,1.4f,black);
  break;
 case MapMark::Seal:
  block(-2,-2,4,4,red);block(-1,-1,2,2,paper);
  break;
 case MapMark::Crown:
 case MapMark::Boss:
  block(-3,-2,6,5,black);block(-2,-3,1,2,black);block(1,-3,1,2,black);
  block(-1.5f,0,3,1,kind==MapMark::Boss?red:paper);
  break;
 case MapMark::White: whiteMapMark(p,scale);break;
 }
}

struct FloorMapMark { MapMark kind;vec2 world;const char* name; };

template<class Visit> static void visitFloorMapMarks(Visit visit){
 if(!debt.active){
  if(chestPresent()&&!discoveryOpened(chestBit))visit(FloorMapMark{MapMark::Chest,treasure.at,"TREASURE CHEST"});
  if(mapMintAvailable())visit(FloorMapMark{MapMark::Mint,mintCenter,"BRASS MINT"});
  if(mapTrialAvailable()||trial.phase==TrialPhase::Running)
   visit(FloorMapMark{MapMark::Trial,trialCenter,"TIMED CAPTURE"});
  for(int i=0;i<2;++i)if(!discoveryOpened(i))
   visit(i==0?FloorMapMark{MapMark::BrassStash,discoveryCenters[i],"BRASS STASH"}:
              FloorMapMark{MapMark::FieldCache,discoveryCenters[i],"FIELD CACHE"});
  for(unsigned i=0;i<landmarks.size();++i)if(!landmarkUsed(i))
   visit(FloorMapMark{MapMark::Landmark,landmarks[i].center,landmarkNames[landmarks[i].kind]});
  if(boothOpen()&&!night.transmitted)visit(FloorMapMark{MapMark::Landmark,boothCenter,"CAM 00"});
  if(reserveOpen()&&reserveStep<3)visit(FloorMapMark{MapMark::Landmark,reserveContact(reserveStep),"RESERVE LOCK"});
 }
 for(const auto& drop:drops){
  const vec2 p(drop.x,drop.z);
  if(drop.type==Loot::Seal)visit(FloorMapMark{MapMark::Seal,p,"SEAL"});
  if(drop.type==Loot::Crown)visit(FloorMapMark{MapMark::Crown,p,"CROWN"});
  if(drop.type==Loot::Repair&&whiteDeal!=WhiteDeal::RedLedger)
   visit(FloorMapMark{MapMark::Repair,p,"REPAIR PACK"});
 }
 const auto& boss=units[kingSlot];
 if((court.summoned||debt.active)&&!court.defeated&&boss.hp>0)
  visit(FloorMapMark{MapMark::Boss,{boss.x,boss.z},debt.active?"EL LIL KWIETEK":court.bossName()});
 if(whitePresent())visit(FloorMapMark{MapMark::White,whiteCenter,"BUNT BLACK"});
}

static void drawMapEnemy(vec2 at,float radius){
 const auto& circle=unitCircle(8);
 const vec3 center(at,0);
 for(int i=0;i<8;++i){
  const auto point=[&](int side){
   const auto& p=circle[side];
   const float reach=radius*(side%2?.76f:1.f);
   return vec3(at+vec2(p.x,p.y)*reach,0);
  };
  tri(ui,center,point(i),point(i+1),.59f,39);
 }
 rect(at.x-.45f,at.y-.45f,.9f,.9f,red);
}

static bool reachableMapCell(int index){
 return index>=0&&index<Dungeon::area&&dungeon.floor[index]&&dungeon.distance[index]>=0;
}

static void setMapWaypoint(int index){
 if(!reachableMapCell(index))return;
 if(sound&&index!=waypointCell)playClip(BoardMove,.55f);
 mapCursor=waypointCell=index;waypointGeneration=dungeon.generation;
 focused=-1;renderRequested=true;
}

static int mapCellAt(vec2 point){
 int markerCell=-1;
 float markerDistance=6.f;
 visitFloorMapMarks([&](const FloorMapMark& marker){
  const float distance=glm::distance(point,mapLayout.project(marker.world));
  if(distance>=markerDistance)return;
  const auto cell=Dungeon::cell(marker.world.x,marker.world.y);
  if(!dungeon.open(cell.x,cell.z))return;
  const int index=Dungeon::index(cell.x,cell.z);
  if(!reachableMapCell(index))return;
  markerCell=index;markerDistance=distance;
 });
 if(markerCell>=0)return markerCell;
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
 rect(9,8,3,14,red);fitLabel(17,7,uw-90,"FLOOR MAP",1.3f,black);
 char floor[112];
 snprintf(floor,sizeof floor,"%02d / %s",court.floor,translated(currentFloorName()));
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
 if(route==Route::Subbasement&&!debt.active&&!court.defeated){
  for(unsigned i=0;i<landmarks.size();++i)if(!landmarkUsed(i)){
   vec2 c=mapLayout.project(railCenter(i));
   float w=mapLayout.project(railCenter(i)+vec2(railHalfWidth,0)).x-c.x;
   rect(c.x-w,c.y-1,w*2,2,red);
  }
 }
 if(route==Route::Foundry&&consequences.power!=PowerMode::Cut&&!debt.active&&!court.defeated){
  for(const auto& plate:hotPlates()){
   vec2 c=mapLayout.project(plate.center);
   for(int row=-1;row<=1;++row)rect(c.x-step*.6f,c.y+row*step*.4f,step*1.2f,step*.23f,red);
  }
 }
 for(int i=0;i<kingSlot;++i){
  const auto& enemy=units[i];
  const auto cell=Dungeon::cell(enemy.x,enemy.z);
  if(enemy.hp>0&&dungeon.open(cell.x,cell.z))
   drawMapEnemy(mapLayout.project({enemy.x,enemy.z}),i%3==0?3.2f:2.55f);
 }
 if(hasWaypoint()){
  updateLootGuide();
  for(size_t i=1;i<lootGuide.turns.size();++i){
   const vec2 from=mapLayout.project(lootGuide.turns[i-1]);
   const vec2 to=mapLayout.project(lootGuide.turns[i]);
   mapStroke(from,to,2.7f,black);mapStroke(from,to,1.55f,red);
  }
  waypointMapMark(mapLayout.point(waypointCell),1);
 }
 if(delivering()){
  const auto& road=convoyRoad();
  for(size_t j=1;j<road.points.size();j++)if(j*Dungeon::tile>field.travelled)
   mapStroke(mapLayout.project(road.points[j-1]),mapLayout.project(road.points[j]),.95f,red);
  drawMapMark(MapMark::Cart,mapLayout.project(road.at(field.travelled)),1.6f);
  if(canCut())drawMapMark(MapMark::Brake,mapLayout.project(road.lever),1.6f);
 }
 const char* selectedMark=nullptr;
 int selectedPriority=-1;
 const auto drawMarker=[&](const FloorMapMark& marker){
  const auto cell=Dungeon::cell(marker.world.x,marker.world.y);
  if(!dungeon.open(cell.x,cell.z))return;
  drawMapMark(marker.kind,mapLayout.project(marker.world),marker.kind==MapMark::White?1.2f:1.55f);
  if(mapCursor!=Dungeon::index(cell.x,cell.z))return;
  const int priority=marker.kind==MapMark::Landmark?0:1;
  if(priority>=selectedPriority){selectedMark=marker.name;selectedPriority=priority;}
 };
 visitFloorMapMarks(drawMarker);
 if(coopActive&&guestRook.hp>0){
  const vec2 ally=mapLayout.project({guestRook.x,guestRook.z});
  rect(ally.x-2.5f,ally.y-2.5f,5,5,black);rect(ally.x-1.5f,ally.y-1.5f,3,3,paper);
 }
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
  const float x=uw-13-labelWidth("BUNT BLACK",.75f);
  whiteMapMark({x-8,footer+10},.75f);
  label(x,footer+7,"BUNT BLACK",.75f,black);
 }
 const float infoX=hasWaypoint()?109.f:9.f;
 if(hasWaypoint())button(1,8,footer+18,93,"CLEAR PIN");
 if(selectedMark)fitLabel(infoX,footer+27,uw-infoX-9,selectedMark,.9f,black);
 else{
  const auto key=[&](float x,float span,MapMark kind,const char* name){
   drawMapMark(kind,{x+4,footer+30},.9f);
   fitLabel(x+11,footer+27,span-13,name,.65f,black);
  };
  const float width=uw-infoX-9;
  key(infoX,width*.32f,MapMark::Mint,"MINT");
  key(infoX+width*.32f,width*.33f,MapMark::BrassStash,"FINDIES");
  drawMapEnemy({infoX+width*.65f+4,footer+30},3.2f);
  fitLabel(infoX+width*.65f+11,footer+27,width*.35f-11,"FOES",.65f,black);
 }
 fitLabel(9,footer+49,uw-18,touch?"TAP THE MAP TO PIN":"CLICK THE MAP OR USE ARROWS + ENTER",.68f,black);
}
