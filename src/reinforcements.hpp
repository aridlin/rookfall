#pragma once

struct EnemyDoor {
 int cell=0;
 vec2 wall{},inward{};
 float opening=0,delay=0;
 int queued=0;
 Unit entrant{};
 float entry=0;
};
static std::vector<EnemyDoor> enemyDoors;
static unsigned enemyDoorGeneration=0,postedWaves=0;
static int enemyDoorSound=0;
static constexpr float doorLiftTime=.38f,doorHoldTime=.27f;
static constexpr float doorHalfWidth=.54f,doorHeight=2.13f,doorDepth=.65f;
static constexpr float doorEntryTime=.45f;
static vec2 doorEntryPosition(const EnemyDoor& door,float progress){
 return door.wall+door.inward*glm::mix(-.54f,.46f,progress);
}

static void resetEnemyDoors(){
 enemyDoorGeneration=dungeon.generation;postedWaves=0;enemyDoorSound=0;
 enemyDoors.clear();
 // Choose two wall faces per room. Back walls take priority, so the
 // counterweight and pieces are readable from the ceiling camera.
 for(const auto& room:dungeon.rooms){
  if(room.role==Dungeon::Role::BrassVault||room.role==Dungeon::Role::FieldVault)continue;
  for(const vec2 normal:{vec2(0,1),vec2(room.center.x<Dungeon::side/2?1:-1,0)}){
   vec2 best{};int bestScore=-100;
   for(int z=room.center.z-room.rz;z<=room.center.z+room.rz;++z)
   for(int x=room.center.x-room.rx;x<=room.center.x+room.rx;++x){
    if(!dungeon.open(x,z)||dungeon.open(x-int(normal.x),z-int(normal.y))||
       !dungeon.open(x+int(normal.x),z+int(normal.y)))continue;
    int score=10-std::abs(x-room.center.x)-std::abs(z-room.center.z);
    if(score>bestScore){bestScore=score;best={x,z};}
   }
   if(bestScore==-100)continue;
   vec2 wall(Dungeon::center(int(best.x)),Dungeon::center(int(best.y)));
   wall-=normal*(Dungeon::tile*.5f);
   auto duplicate=std::find_if(enemyDoors.begin(),enemyDoors.end(),[&](const EnemyDoor& door){return door.wall==wall;});
   if(duplicate==enemyDoors.end())enemyDoors.push_back({Dungeon::index(int(best.x),int(best.y)),wall,normal});
  }
 }
}

static void queueEnemyWave(int count){
 if(enemyDoorGeneration!=dungeon.generation)resetEnemyDoors();
 const bool forGuest=coopActive&&guestRook.hp>0&&(g.hp<=0||
    glm::distance(partnerPosition(),vec2(g.x,g.z))>5.f&&postedWaves%2==1);
 const auto& range=forGuest?guestFlow.distance:dungeon.distance;
 const int lanes=std::min(3,(count+2)/2);
 std::array<EnemyDoor*,3> chosen{};
 int remaining=count;
 for(int lane=0;lane<lanes&&remaining>0;++lane){
  EnemyDoor* choice=nullptr;float best=-1e9f;
  for(auto& door:enemyDoors){
   const int steps=range[door.cell];
   if(steps<3||door.queued>=6||std::find(chosen.begin(),chosen.begin()+lane,&door)!=chosen.begin()+lane)continue;
   float score=12.f-std::abs(steps-5.f)-3*door.queued-(door.opening>0?2.f:0.f)+random01()*1.8f;
   if(coopActive){
    const float distanceToRook=std::min(glm::distance(door.wall,vec2(g.x,g.z)),glm::distance(door.wall,partnerPosition()));
    if(distanceToRook<2.1f)score-=8.f;
   }
   for(int earlier=0;earlier<lane;++earlier)
    score-=std::max(0.f,5.f-glm::distance(door.wall,chosen[earlier]->wall));
   if(score>best){best=score;choice=&door;}
  }
  if(!choice)break;
  chosen[lane]=choice;
  const int portion=(remaining+lanes-lane-1)/(lanes-lane);
  const int accepted=std::min(portion,6-choice->queued);
  if(choice->queued==0){choice->delay=0;++enemyDoorSound;}
  choice->queued+=accepted;
  remaining-=accepted;
 }
 if(remaining<count)++postedWaves;
 // Keep the entire wave in small layouts with fewer eligible entrances.
 for(auto* door:chosen){
  if(!door||!remaining)break;
  const int extra=std::min(remaining,6-door->queued);
  door->queued+=extra;
  remaining-=extra;
 }
}
static void addUnit(){queueEnemyWave(1);}

static void stepEnemyDoors(float dt){
 if(enemyDoorGeneration!=dungeon.generation)resetEnemyDoors();
 for(auto& door:enemyDoors){
  if(door.queued){
   door.opening=std::min(1.f,door.opening+dt/doorLiftTime);
   if(door.opening<1.f)continue;
   door.delay-=dt;
   if(door.delay>0)continue;
   auto* slot=std::find_if(units,units+kingSlot,[](const Unit& unit){return unit.hp<=0&&unit.dead<=0;});
   if(door.entrant.hp<=0){
    if(slot==units+kingSlot){door.queued=0;door.delay=doorHoldTime;continue;}
    door.entrant=makeReinforcement(door.inward);
    door.entry=0;
   }
   door.entry=std::min(1.f,door.entry+dt/doorEntryTime);
   if(door.entry<1.f||slot==units+kingSlot)continue;
   const vec2 position=doorEntryPosition(door,1.f);
   *slot=door.entrant;slot->x=position.x;slot->z=position.y;
   door.entrant={};
   --door.queued;
   door.delay=door.queued?.06f:doorHoldTime;
  }else if(door.delay>0)door.delay=std::max(0.f,door.delay-dt);
  else door.opening=std::max(0.f,door.opening-dt/doorLiftTime);
 }
}
