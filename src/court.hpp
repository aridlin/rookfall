#pragma once
enum class Loot { Shard, Repair, Seal, Crown };
struct Drop { Loot type; float x,z,age; int value; };
static std::vector<Drop> drops;
constexpr int kingSlot=N-1;
struct CourtState {
 int floor=1,captures=0,seals=0,issued=0,kingHealth=0,beat=0,hits=0,blocked=0;
 int temper=0,vitality=0,magnet=0;
 bool summoned=false,defeated=false;
 float hurt=0,block=0,bearingX=0,bearingZ=0,arrival=0,timer=0,warning=0,strike=0;
 int lastLoss=0;
 unsigned seed=0;
};
struct Court : CourtState {
 std::vector<Dungeon::Cell> target;
 int quota()const{return std::min(4,1+floor);}
 int maxHP()const{return 6+2*vitality;}
};
static Court court;

static void leaveDrop(Loot type,float x,float z,int value=1){
 // Combine old shards if players leave a full trail. Seals and the crown
 // always get their own position and never expire.
 if(type==Loot::Shard&&drops.size()>=64){
  Drop* nearest=nullptr;float best=1e20f;
  for(auto &d:drops)if(d.type==type){
   float ds=(d.x-x)*(d.x-x)+(d.z-z)*(d.z-z);
   if(ds<best){nearest=&d;best=ds;}
  }
  if(nearest){nearest->value+=value;return;}
 }
 if(type==Loot::Repair&&std::count_if(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;})>=4)return;
 drops.push_back({type,x,z,0,value});
}
static void hurtRook(float x,float z,int amount){
 if(g.inv>0||g.hp<=0)return;
 g.inv=1.1f;
 if(ranks[Plating]&&guardTimer<=0){guardTimer=9;court.block=.52f;++court.blocked;return;}
 court.lastLoss=std::min(amount,int(g.hp));
 g.hp-=court.lastLoss;court.hurt=.74f;++court.hits;
 vec2 delta(x-g.x,z-g.z);float d=glm::length(delta);
 court.bearingX=d>.01f?delta.x/d:0;court.bearingZ=d>.01f?delta.y/d:1;
 if(g.hp<=0)g.mode=3;
}
static void summonKing(){
 // Choose an accessible tile a few steps away, preferring a clear entrance.
 int spawnCell=dungeon.source,best=-100;
 for(int i=1;i<dungeon.reachable;i++){
  int cell=dungeon.queue[i],dist=dungeon.distance[cell];if(dist>6)break;
  if(dist<3)continue;
  float x=Dungeon::center(cell%Dungeon::side),z=Dungeon::center(cell/Dungeon::side);
  int score=10-std::abs(dist-4)+(dungeon.clear(g.x,g.z,x,z,.30f)?20:0)+(z<g.z?2:0);
  if(score>best){best=score;spawnCell=cell;}
 }
 auto &king=units[kingSlot];king={};king.kind=4;king.x=Dungeon::center(spawnCell%Dungeon::side);
 king.z=Dungeon::center(spawnCell/Dungeon::side);court.kingHealth=9+court.floor*3;
 king.hp=court.kingHealth;court.summoned=true;court.timer=1.6f;
}
static void gather(float dt){
 for(size_t i=0;i<drops.size();){
  auto &d=drops[i];d.age+=dt;
  float dx=g.x-d.x,dz=g.z-d.z,dist=std::hypot(dx,dz);
  bool special=d.type==Loot::Crown;
  float radius=special?.86f:(d.type==Loot::Seal?2.45f:2.f)+.7f*court.magnet;
  if(d.age<(special?.65f:.20f)||dist>radius||
     (d.type==Loot::Repair&&g.hp>=court.maxHP())||!dungeon.clear(d.x,d.z,g.x,g.z,.03f)){++i;continue;}
  if(!special&&dist>.48f){
   float step=std::min(dist,dt*7);d.x+=dx*step/dist;d.z+=dz*step/dist;++i;continue;
  }
  switch(d.type){
   case Loot::Shard:g.xp+=d.value;break;
   case Loot::Repair:g.hp=std::min(float(court.maxHP()),g.hp+2);break;
   case Loot::Seal:if(++court.seals==court.quota())summonKing();break;
   case Loot::Crown:g.mode=5;break;
  }
  drops[i]=drops.back();drops.pop_back();
  if(g.mode==5)return;
 }
}
static void markBoard(const Unit& king){
 auto c=Dungeon::cell(g.x,g.z);court.target.clear();++court.beat;
 bool diagonal=court.beat%2==0;int reach=king.hp<=court.kingHealth*.5f?2:1;
 for(int z=-reach;z<=reach;z++)for(int x=-reach;x<=reach;x++){
  if(diagonal?std::abs(x)!=std::abs(z):x!=0&&z!=0)continue;
  int X=c.x+x,Z=c.z+z;
  if(dungeon.open(X,Z)&&dungeon.clear(g.x,g.z,Dungeon::center(X),Dungeon::center(Z),.03f))
   court.target.push_back({X,Z});
 }
 court.warning=reach==2?.82f:1.04f;
}
static void stepKing(Unit &king,float dt,bool sight,float dist){
 bool resting=court.warning>0||court.strike>0;
 if(court.warning>0){
  court.warning-=dt;if(court.warning<=0)court.strike=.26f;
 }
 if(court.strike>0){
  auto at=Dungeon::cell(g.x,g.z);
  for(auto cell:court.target)if(at.x==cell.x&&at.z==cell.z){hurtRook(king.x,king.z,2);break;}
  court.strike-=dt;
  if(court.strike<=0){court.target.clear();court.timer=king.hp<=court.kingHealth*.5f?1.25f:1.8f;}
 }
 if(resting)return;
 court.timer-=dt;
 if(sight&&dist<5.3f&&court.timer<=0){markBoard(king);return;}
 vec2 target=sight&&dungeon.clear(king.x,king.z,g.x,g.z,.32f)?vec2(g.x,g.z):dungeon.next(king.x,king.z);
 vec2 delta=target-vec2(king.x,king.z);float d=glm::length(delta);
 if(d>.04f&&dist>.85f){float speed=king.hp<=court.kingHealth*.5f?1.35f:1.10f;
  move(king.x,king.z,delta.x/d*speed*dt,delta.y/d*speed*dt,.30f);}
 if(sight&&dist<.95f)hurtRook(king.x,king.z,1);
}
