#pragma once

struct WallBay {
 vec2 center{},inward{};
 int score=-1000;
 float widthScale=1.f;
};

static std::array<WallBay,4> floorWallBays(const Dungeon::Room& room){
 std::array<WallBay,4> best{};
 const Dungeon::Cell normals[]={{0,1},{1,0},{-1,0},{0,-1}};
 for(int face=0;face<4;++face){
  auto n=normals[face];
  for(int extra:{1,0}){
   if(best[face].score!=-1000)break;
   const int tx=std::abs(n.z)*extra,tz=std::abs(n.x)*extra;
   const float scale=extra?1.f:.54f;
   for(int z=room.center.z-room.rz;z<=room.center.z+room.rz-tz;++z)
    for(int x=room.center.x-room.rx;x<=room.center.x+room.rx-tx;++x){
     auto exposed=[&](int a,int b){
      return dungeon.open(a,b)&&dungeon.open(a+n.x,b+n.z)&&!dungeon.open(a-n.x,b-n.z);
     };
     if(!exposed(x,z)||!exposed(x+tx,z+tz))continue;
     int score=2*(std::abs(x-room.center.x)*std::abs(n.x)+std::abs(z-room.center.z)*std::abs(n.z))
       -std::abs(2*(x-room.center.x)*std::abs(n.z)+tx+2*(z-room.center.z)*std::abs(n.x)+tz);
     if(score<=best[face].score)continue;
     vec2 inward(n.x,n.z);
     vec2 center=vec2(Dungeon::center(x)+tx*Dungeon::tile*.5f,
                      Dungeon::center(z)+tz*Dungeon::tile*.5f)-inward*(Dungeon::tile*.5f);
     if(enemyDoorGeneration==dungeon.generation&&std::any_of(enemyDoors.begin(),enemyDoors.end(),[&](const EnemyDoor& door){
      vec2 offset=door.wall-center;
      return std::abs(glm::dot(offset,inward))<.08f&&
             std::abs(glm::dot(offset,vec2(inward.y,-inward.x)))<.52f+1.13f*scale;
     }))continue;
     best[face]={center,inward,score,scale};
    }
  }
 }
 return best;
}

// Two fixtures per room in deterministic camera-facing order. Both the
// renderer and the simulation use the same positions, even without a frame.
static constexpr size_t fixtureCount=2*std::size(dungeon.rooms);
static_assert(fixtureCount<32);
static const auto& wallFixtures(){
 static std::array<WallBay,fixtureCount> fixtures{};
 static unsigned generation=~0u;
 if(generation==dungeon.generation)return fixtures;
 if(enemyDoorGeneration!=dungeon.generation)resetEnemyDoors();
 generation=dungeon.generation;
 fixtures={};
 for(size_t i=0;i<dungeon.rooms.size();++i){
  auto bays=floorWallBays(dungeon.rooms[i]);
  bool wide=std::any_of(bays.begin(),bays.end(),[](auto b){return b.score!=-1000&&b.widthScale==1.f;});
  int fitted=0;
  for(const auto& bay:bays){
   if(bay.score==-1000||(wide&&bay.widthScale<1.f))continue;
   fixtures[i*2+fitted++]=bay;
   if(fitted==2)break;
  }
 }
 return fixtures;
}
struct BattleDamage {
 uint32_t broken=0,next=0;
 std::array<uint32_t,12> marks{};
 bool valid()const{
  if(next>=marks.size()||broken>>fixtureCount)return false;
  for(auto m:marks)if(m&&((m>>16)>2240||(m&65535)>2240))return false;
  return true;
 }
};
static BattleDamage battleDamage;
#include "field_state.hpp"
static unsigned damageRevision=0;
static vec2 lastFixtureBreak{};
static vec2 blastCenter(uint32_t m){return vec2(m>>16,m&65535)/32.f-vec2(35);}
static void hitScenery(vec2 origin,float radius,bool blast){
 if(debt.active||dungeon.generation==0)return;
 strikeFloor(origin,radius,blast);
 if(blast&&fieldEnabled())strikeSwitch(origin,radius);
 if(blast){
  bool duplicate=false;
  for(auto m:battleDamage.marks)if(m&&glm::distance(blastCenter(m),origin)<.5f)duplicate=true;
  if(!duplicate){
   auto pack=[](float v){return uint32_t(std::clamp((v+35.f)*32.f+.5f,0.f,2240.f));};
   battleDamage.marks[battleDamage.next]=(pack(origin.x)<<16)|pack(origin.y);
   battleDamage.next=(battleDamage.next+1)%battleDamage.marks.size();
   ++damageRevision;
  }
 }
 const auto& fixtures=wallFixtures();
 for(size_t i=0;i<fixtures.size();++i){
  const auto& bay=fixtures[i];
  if(bay.score==-1000||(battleDamage.broken&(1u<<i)))continue;
  vec2 hit=bay.center+bay.inward*.18f;
  if(glm::dot(origin-bay.center,bay.inward)<0||glm::distance(hit,origin)>radius||
     !dungeon.clear(origin.x,origin.y,hit.x,hit.y,.04f))continue;
  battleDamage.broken|=1u<<i;
  if(fieldEnabled())field.fall[i]=.64f;
  lastFixtureBreak=hit;
  ++damageRevision;
  emitBurst(BurstKind::Shatter,hit.x,1.48f,hit.y,bay.inward);
  emitBurst(BurstKind::Dust,hit.x,.15f,hit.y,bay.inward);
 }
}
