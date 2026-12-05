#pragma once

// The item age already follows play time and is stored with each drop.
static constexpr float guideArrowDelay=30.f, guideLineDelay=60.f;
struct LootGuide {
 Loot type=Loot::Shard;
 float age=0;
 int source=-1,generation=-1;
 vec2 target{},direction{};
 vec2 placardNdc{};
 bool placardVisible=false;
 std::vector<vec2> turns;
 size_t firstVisible=0;
};
static LootGuide lootGuide;

static const Drop* overdueObjective(){
 const Drop* best=nullptr;
 int bestDistance=0,bestPriority=-1;
 for(const auto& drop:drops){
  if(drop.age<guideArrowDelay||(drop.type!=Loot::Seal&&drop.type!=Loot::Crown))continue;
  auto at=Dungeon::cell(drop.x,drop.z);
  if(!dungeon.open(at.x,at.z))continue;
  int distance=dungeon.distance[Dungeon::index(at.x,at.z)];
  if(distance<0)continue;
  int priority=(drop.type==Loot::Crown?2:0)+int(drop.age>=guideLineDelay);
  if(priority>bestPriority||(priority==bestPriority&&distance<bestDistance)){
   best=&drop;bestPriority=priority;bestDistance=distance;
  }
 }
 return best;
}

static vec2 guideCellCenter(int index){
 return {Dungeon::center(index%Dungeon::side),Dungeon::center(index/Dungeon::side)};
}
static void traceLootGuide(int goal){
 auto& guide=lootGuide;
 guide.turns.clear();
 // Reuse the flow field that already measures distance from the rook.
 static std::vector<vec2> reversed;
 reversed.clear();reversed.push_back(guide.target);
 for(int at=goal;;){
  reversed.push_back(guideCellCenter(at));
  if(at==dungeon.source)break;
  int next=at;
  for(int offset:Dungeon::offsets){
   int neighbor=at+offset;
   if(dungeon.distance[neighbor]==dungeon.distance[at]-1){next=neighbor;break;}
  }
  if(next==at){guide.turns.clear();return;}
  at=next;
 }
 // Cut through open rooms, keeping a clearance margin around corners.
 guide.turns.push_back(reversed.back());
 for(int i=int(reversed.size())-1;i>0;){
  int next=i-1;
  for(int test=next-1;test>=0;--test){
   vec2 a=reversed[i],b=reversed[test];
   if(!dungeon.clear(a.x,a.y,b.x,b.y,.24f))break;
   next=test;
  }
  guide.turns.push_back(reversed[next]);i=next;
 }
}
static void updateLootGuide(const mat4& vp){
 auto& guide=lootGuide;
 guide.placardVisible=false;
 const Drop* drop=overdueObjective();
 if(!drop){guide.age=0;return;}
 const vec2 target(drop->x,drop->z),rook(g.x,g.z);
 if(guide.source!=dungeon.source||guide.generation!=int(dungeon.generation)||guide.target!=target){
  guide.source=dungeon.source;guide.generation=int(dungeon.generation);guide.target=target;
  auto cell=Dungeon::cell(target.x,target.y);
  traceLootGuide(Dungeon::index(cell.x,cell.z));
 }
 guide.age=drop->age;guide.type=drop->type;guide.firstVisible=0;
 if(guide.turns.empty()){guide.age=0;return;}
 // Aim through the next walkable turn rather than through the nearest wall.
 while(guide.firstVisible+1<guide.turns.size()){
  vec2 next=guide.turns[guide.firstVisible+1];
  if(!dungeon.clear(rook.x,rook.y,next.x,next.y,.23f))break;
  ++guide.firstVisible;
 }
 guide.direction=guide.turns[guide.firstVisible]-rook;
 if(guide.age>=guideLineDelay){
  float length=glm::length(guide.direction);
  if(length>.025f){
   vec2 start=rook+guide.direction*(std::min(.82f,length)/length);
   glm::vec4 clip=vp*glm::vec4(start.x,.04f,start.y,1);
   if(clip.w>0){guide.placardNdc=vec2(clip)/clip.w;guide.placardVisible=true;}
  }
 }
}

struct GuideWall {
 vec2 entry{},exit{},face{};
};
static bool findGuideWall(vec2 from,vec2 to,GuideWall& detour){
 vec2 delta=to-from;
 float length=glm::length(delta);
 if(length<2.f)return false;
 vec2 along=delta/length;
 if(std::abs(along.x)>.04f&&std::abs(along.y)>.04f)return false;
 vec2 side(-along.y,along.x);
 for(float step=.5f;step<length-.5f;step+=Dungeon::tile){
  auto cell=Dungeon::cell(from.x+along.x*step,from.y+along.y*step);
  if(!dungeon.open(cell.x,cell.z))continue;
  unsigned index=Dungeon::index(cell.x,cell.z);
  unsigned hash=(index*747796405u)^(court.seed>>3);
  if((hash>>16)%5!=0)continue;
  vec2 center=guideCellCenter(index);
  float projection=glm::dot(center-from,along);
  if(projection<.51f||projection>length-.51f)continue;
  vec2 mid=from+along*projection;
  if(glm::length(mid-center)>.27f)continue;
  for(float sign:{-1.f,1.f}){
   vec2 normal=side*sign;
   if(dungeon.open(cell.x+int(std::round(normal.x)),cell.z+int(std::round(normal.y))))continue;
   detour={mid-along*.46f,mid+along*.46f,center+normal*(Dungeon::tile*.5f-.019f)};
   return true;
  }
 }
 return false;
}

static void guideStripe(Mesh& mesh,vec3 from,vec3 to,vec3 normal){
 vec3 delta=to-from;
 if(glm::dot(delta,delta)<.0006f)return;
 vec3 side=glm::normalize(glm::cross(delta,normal));
 auto stroke=[&](float width,float lift,int ink){
  vec3 bend=side*width,a=from+normal*lift,b=to+normal*lift;
  quad(mesh,a+bend,a-bend,b-bend,b+bend,1,ink);
 };
 stroke(.112f,0,7);stroke(.077f,.004f,6);
}
static vec3 guideFloor(vec2 p){return {p.x,.014f,p.y};}
static void drawGuideSegment(Mesh& mesh,vec2 from,vec2 to){
 const vec3 up(0,1,0);
 GuideWall detour;
 if(findGuideWall(from,to,detour)){
  vec2 along=glm::normalize(detour.exit-detour.entry);
  vec2 openSide=glm::normalize((detour.entry+detour.exit)*.5f-detour.face);
  // Snap the face normal to the tile grid, in case the floor strip is offset.
  vec3 normal=std::abs(along.x)>std::abs(along.y)?vec3(0,0,openSide.y>0?1:-1)
                                                   :vec3(openSide.x>0?1:-1,0,0);
  vec3 wallA=guideFloor(detour.face-along*.46f),wallB=guideFloor(detour.face+along*.46f);
  vec3 topA=wallA+vec3(0,.83f,0),topB=wallB+vec3(0,.96f,0);
  guideStripe(mesh,guideFloor(from),guideFloor(detour.entry),up);
  guideStripe(mesh,guideFloor(detour.entry),wallA,up);
  guideStripe(mesh,wallA,topA,normal);
  guideStripe(mesh,topA,topB,normal);
  guideStripe(mesh,topB,wallB,normal);
  guideStripe(mesh,wallB,guideFloor(detour.exit),up);
  guideStripe(mesh,guideFloor(detour.exit),guideFloor(to),up);
  return;
 }
 guideStripe(mesh,guideFloor(from),guideFloor(to),up);
}
static void drawLootGuide(Mesh& mesh,const ViewVolume& view){
 const auto& guide=lootGuide;
 if(guide.age<guideLineDelay)return;
 vec2 start(g.x,g.z);
 for(size_t i=guide.firstVisible;i<guide.turns.size();++i){
  vec2 end=guide.turns[i],delta=end-start;
  float length=glm::length(delta);
  if(length>.025f){
   vec2 mid=(start+end)*.5f;
   if(view.containsSphere({mid.x,.25f,mid.y},length*.5f+1.f)){
    drawGuideSegment(mesh,start,end);
    vec2 side(delta.y/length,-delta.x/length);
    vec2 tip=end-std::min(.39f,length*.18f)*delta/length;
    vec2 tail=tip-std::min(.26f,length*.2f)*delta/length;
    tri(mesh,{tip.x,.020f,tip.y},
        {tail.x+.065f*side.x,.020f,tail.y+.065f*side.y},
        {tail.x-.065f*side.x,.020f,tail.y-.065f*side.y},1,5);
   }
  }
  start=end;
 }
 if(view.containsSphere({guide.target.x,.02f,guide.target.y},.56f))
  ring(mesh,{guide.target.x,.02f,guide.target.y},.34f,.064f,0,2*Pi,1,6);
}
