#pragma once

struct EnemyDoor {
 int cell=0;
 vec2 wall{},inward{};
 float opening=0,delay=0;
 int queued=0;
};
static std::vector<EnemyDoor> enemyDoors;
static unsigned enemyDoorGeneration=0,postedWaves=0;
static int enemyDoorSound=0;
static constexpr float doorLiftTime=.38f,doorReleaseInterval=.30f,doorHoldTime=.27f;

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
 EnemyDoor* choice=nullptr;float best=-1e9f;
 for(auto& door:enemyDoors){
  int steps=range[door.cell];
  if(steps<3)continue;
  float score=12.f-std::abs(steps-5.f)-3*door.queued-(door.opening>0?2.f:0.f)+random01()*1.8f;
  if(coopActive){
   float distanceToRook=std::min(glm::distance(door.wall,vec2(g.x,g.z)),glm::distance(door.wall,partnerPosition()));
   if(distanceToRook<2.1f)score-=8.f;
  }
  if(score>best){best=score;choice=&door;}
 }
 if(!choice)return;
 ++postedWaves;
 if(choice->queued==0){choice->delay=0;++enemyDoorSound;}
 choice->queued=std::min(choice->queued+count,6);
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
   if(!releaseEnemy(door.wall+door.inward*.32f,door.inward)){door.queued=0;door.delay=doorHoldTime;continue;}
   --door.queued;
   door.delay=door.queued?doorReleaseInterval:doorHoldTime;
  }else if(door.delay>0)door.delay=std::max(0.f,door.delay-dt);
  else door.opening=std::max(0.f,door.opening-dt/doorLiftTime);
 }
}
