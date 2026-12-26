#pragma once

struct PomeranianState {
 vec2 position{},target{};
 float yaw=0,search=0,stride=0,speed=0,fetchFlash=0;
};
static PomeranianState dog;
static constexpr float dogRadius=.15f;
static constexpr int dogRange=6;
static void callPomeranian(){dog={};dog.position=dog.target={g.x,g.z};dog.yaw=g.heading;}

static bool dogCanFetch(const Drop& drop){
 return drop.age>=.20f&&(drop.type==Loot::Shard||drop.type==Loot::Seal||
  (drop.type==Loot::Repair&&whiteDeal!=WhiteDeal::RedLedger&&g.hp<court.maxHP()));
}
static vec2 dogDestination(){
 vec2 player(g.x,g.z);
 const auto start=Dungeon::cell(dog.position.x,dog.position.y);
 const int origin=Dungeon::index(start.x,start.z);
 const auto& distance=fighterDistance();
 if(distance[origin]<0||distance[origin]>dogRange+2)return Dungeon::next(dog.position.x,dog.position.y,distance);
 // Search only the tiles within the dog's leash. Keep the first step of
 // each route so it can head around a corner without ignoring collision.
 struct Route {int cell,first,depth;};
 std::array<Route,1+2*dogRange*(dogRange+1)> queue{};
 queue[0]={origin,origin,0};
 std::bitset<Dungeon::area> visited;
 visited[origin]=true;
 for(size_t head=0,end=1;head<end;++head){
  const auto route=queue[head];
  const int flow=distance[route.cell];
  if(flow>=0&&flow<=dogRange){
   for(const auto& drop:drops){
    if(!dogCanFetch(drop))continue;
    auto cell=Dungeon::cell(drop.x,drop.z);
    if(Dungeon::index(cell.x,cell.z)!=route.cell)continue;
    vec2 destination(drop.x,drop.z);
    if(!dungeon.fits(drop.x,drop.z,dogRadius)){
     vec2 center(Dungeon::center(cell.x),Dungeon::center(cell.z));
     float inset=Dungeon::tile*.5f-dogRadius-.025f;
     destination=center+glm::clamp(destination-center,vec2(-inset),vec2(inset));
    }
    if(dungeon.clear(dog.position.x,dog.position.y,destination.x,destination.y,dogRadius))return destination;
    const int next=route.first;
    return {Dungeon::center(next%Dungeon::side),Dungeon::center(next/Dungeon::side)};
   }
  }
  if(route.depth==dogRange)continue;
  for(int offset:Dungeon::offsets){
   int next=route.cell+offset;
   if(!dungeon.floor[next]||visited[next])continue;
   visited[next]=true;
   queue[end++]={next,route.depth==0?next:route.first,route.depth+1};
  }
 }
 if(!dungeon.clear(dog.position.x,dog.position.y,g.x,g.z,dogRadius))return Dungeon::next(dog.position.x,dog.position.y,distance);
 vec2 heel=player+vec2(cosf(g.heading)*.72f-sinf(g.heading)*.60f,-sinf(g.heading)*.72f-cosf(g.heading)*.60f);
 return dungeon.clear(dog.position.x,dog.position.y,heel.x,heel.y,dogRadius)?heel:player;
}
static void stepPomeranian(float dt){
 if(!kikoActive())return;
 dog.fetchFlash=std::max(0.f,dog.fetchFlash-dt);
 if((dog.search-=dt)<=0){dog.search=.13f;dog.target=dogDestination();}
 vec2 offset=dog.target-dog.position;
 float length=glm::length(offset),travel=std::min(length,7.3f*dt);
 if(length>.06f){
  dog.yaw=atan2f(offset.x,offset.y);
  vec2 step=offset*(travel/length),before=dog.position;
  move(dog.position.x,dog.position.y,step.x,step.y,dogRadius);
  dog.speed=glm::length(dog.position-before)/dt;
 }else dog.speed=0;
 // One adult stride spans three Kiko cycles. Preserve the phase at the wrap.
 dog.stride=std::fmod(dog.stride+dog.speed*dt*9.f,6*Pi);
 for(size_t i=0;i<drops.size();){
  const auto& drop=drops[i];
  vec2 delta=vec2(drop.x,drop.z)-dog.position;
  if(!dogCanFetch(drop)||glm::dot(delta,delta)>.39f*.39f||
     !dungeon.clear(drop.x,drop.z,dog.position.x,dog.position.y,.025f)){++i;continue;}
  bool seal=drop.type==Loot::Seal,repair=drop.type==Loot::Repair;
  if(seal)emitBurst(BurstKind::Royal,drop.x,.28f,drop.z);
  else if(repair){applyRepair();emitBurst(BurstKind::Repair,g.x,.34f,g.z);}
  else {g.xp+=drop.value;balance::gainedXp(drop.value);}
  drops[i]=drops.back();drops.pop_back();
  dog.fetchFlash=.24f;dog.search=0;
  if(seal)creditSeal();
  if(g.mode!=1)return;
 }
}
