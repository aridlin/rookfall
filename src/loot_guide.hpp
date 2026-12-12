#pragma once

// Keep the walking route separate from the paint. A wall flourish must never
// turn into a waypoint that asks the player to walk into a wall.
struct GuidePaint {
 vec3 center{};
 float radius=0;
 Mesh mesh;
};
struct LootGuide {
 Loot type=Loot::Shard;
 float age=0;
 int generation=-1;
 vec2 target{},direction{};
 bool teaching=false,waypoint=false;
 std::vector<vec2> turns;
 std::vector<GuidePaint> paint;
};
static LootGuide lootGuide;

static vec2 guideCellCenter(int index){
 return {Dungeon::center(index%Dungeon::side),Dungeon::center(index/Dungeon::side)};
}
static void traceLootGuide(int goal){
 auto& guide=lootGuide;
 guide.turns.clear();guide.paint.clear();
 if(dungeon.source<0||goal<0||goal>=Dungeon::area||dungeon.distance[goal]<0)return;
 // Walk down the existing distance field. Keep a file as long as possible,
 // so long corridors and turns have stable straight runs to paint.
 int at=goal,step=0;
 guide.turns.push_back(guideCellCenter(at));
 while(at!=dungeon.source){
  int next=0;
  if(step&&dungeon.distance[at+step]==dungeon.distance[at]-1)next=step;
  else for(int offset:Dungeon::offsets){
   if(dungeon.distance[at+offset]==dungeon.distance[at]-1){next=offset;break;}
  }
  if(!next){guide.turns.clear();return;}
  if(step&&step!=next)guide.turns.push_back(guideCellCenter(at));
  at+=next;step=next;
 }
 if(at!=goal)guide.turns.push_back(guideCellCenter(at));
 std::reverse(guide.turns.begin(),guide.turns.end());
 if(glm::distance(guide.target,guide.turns.back())>.04f)guide.turns.push_back(guide.target);
}
static bool followGuide(vec2 rook){
 // Measure displacement from the entire original path, including the part
 // already traversed. Crossing a cell boundary or backtracking leaves it intact.
 auto& path=lootGuide.turns;
 if(path.empty())return false;
 float best=Dungeon::tile*1.5f;
 size_t next=0;
 vec2 join{};
 for(size_t i=0;i<path.size();++i){
  const vec2 a=path[i?i-1:0],d=path[i]-a;
  const vec2 p=a+d*glm::clamp(glm::dot(rook-a,d)/std::max(.0001f,glm::dot(d,d)),0.f,1.f);
  const float distance=glm::distance(p,rook);
  if(distance>best||!dungeon.clear(rook.x,rook.y,p.x,p.y,rookFootprint))continue;
  best=distance;join=p;next=i;
 }
 if(best>=Dungeon::tile*1.5f)return false;
 // Advance the HUD direction independently. Respect the rook's full width.
 for(;next<path.size();++next){
  const vec2 p=path[next];
  if(!dungeon.clear(rook.x,rook.y,p.x,p.y,rookFootprint))break;
  join=p;
 }
 lootGuide.direction=join-rook;
 return true;
}
static void updateLootGuide(){
 auto& guide=lootGuide;
 const vec2 rook(g.x,g.z);
 if(hasWaypoint()&&screen==Screen::Play&&glm::distance(rook,guideCellCenter(waypointCell))<.55f)
  waypointCell=-1;
 const bool pin=hasWaypoint();
 const bool same=guide.generation==int(dungeon.generation)&&pin==guide.waypoint;
 const Drop* drop=pin?nullptr:overdueObjective();
 // Prefer the already painted seal when distances to two drops trade places.
 if(drop&&same&&guide.age>=guideLineDelay&&guide.type==drop->type){
  for(const auto& item:drops)if(item.type==guide.type&&vec2(item.x,item.z)==guide.target){drop=&item;break;}
 }
 guide.teaching=false;
 if(!pin&&!drop){drop=firstLessonSeal();guide.teaching=drop!=nullptr;}
 if(!pin&&!drop){guide.age=0;guide.turns.clear();guide.paint.clear();return;}
 const vec2 target=pin?guideCellCenter(waypointCell):vec2(drop->x,drop->z);
 const float age=pin?guideLineDelay:guideClock(drop->age);
 if(!same||guide.target!=target||(guide.age<guideLineDelay&&age>=guideLineDelay)||!followGuide(rook)){
  guide.waypoint=pin;guide.generation=int(dungeon.generation);guide.target=target;
  auto cell=Dungeon::cell(target.x,target.y);
  traceLootGuide(Dungeon::index(cell.x,cell.z));
  if(!followGuide(rook)){guide.age=0;return;}
 }
 guide.age=age;
 guide.type=drop?drop->type:Loot::Shard;
}

#include "guide_paint.hpp"
