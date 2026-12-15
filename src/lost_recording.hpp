#pragma once

// A lost loadout is an enemy, not a second local controller. Reuse an
// ordinary sentry slot so checks, knockback, aim and the map keep working.
static bool recordedRelic(Relic id){return (night.tape.relics&(1u<<id))!=0;}
static int recordingPrize(){
 int best=-1,score=-1;
 for(int id=0;id<UpgradeCount;id++){
  if(!night.tape.rank[id]||id==Recovery||id==GrandArsenal||!rankAvailable(id))continue;
  const int value=int(catalog[id].rarity)*8+int(!isWeaponUpgrade(id))*4+int(!rankOf(id));
  if(value>score){best=id;score=value;}
 }
 return best;
}
static bool startRecordingFight(vec2 site){
 if(!night.tape.floor||night.played||coopActive||debt.active)return false;
 auto slot=std::find_if(units,units+kingSlot,[](const Unit& u){return u.hp<=0&&u.dead<=0;});
 if(slot==units+kingSlot)return false;
 night.played=1;night.echoSlot=uint8_t(slot-units+1);night.weapon=night.tape.primary;
 *slot={};slot->kind=2;
 // Keep the first strike clear of both the projector and the player.
 vec2 spawn=site;
 for(float sign:{-1.f,1.f}){
  const vec2 p=site+vec2(sign*1.83f,-.15f);
  if(glm::distance(p,vec2(g.x,g.z))>glm::distance(spawn,vec2(g.x,g.z))&&
     dungeon.clear(site.x,site.y,p.x,p.y,.34f))spawn=p;
 }
 slot->x=spawn.x;slot->z=spawn.y;
 slot->hp=slot->maxHp=8+court.floor*2+std::min(16,int(night.tape.level)/3)+2*night.tape.rank[Plating]+2*recordedRelic(Heartwood);
 slot->wait=1.1f;
 return true;
}
static float recordingRadius(){
 switch(night.weapon){
  case Hammer:return 1.24f+.14f*std::min(3,int(night.tape.rank[Aftershock]));
  case Chair:return 1.67f+.12f*night.tape.rank[WideSweep];
  case BombSlot:return 1.56f+.13f*night.tape.rank[BellowsBomb];
  case Cards:return .42f;
  case SpoolSlot:return .50f;
  case RivetSlot:return .28f;
  default:return .39f;
 }
}
static float recordingRange(){
 constexpr float reach[]={1.75f,1.9f,4.7f,3.8f,6.1f,4.8f,4.3f};
 return reach[night.weapon];
}
static bool recordingCircle(){return night.weapon==Hammer||night.weapon==Chair||night.weapon==BombSlot;}
static vec2 recordingLine(const Unit& u,vec2 aim,float angle){
 vec2 start(u.x,u.z),delta=aim-start;
 vec2 dir=delta/std::max(.001f,glm::length(delta));
 dir=vec2(dir.x*cosf(angle)-dir.y*sinf(angle),dir.y*cosf(angle)+dir.x*sinf(angle));
 float d=recordingRange();
 while(d>.10f&&!dungeon.clear(u.x,u.z,u.x+dir.x*d,u.z+dir.y*d,.05f))d-=.10f;
 return start+dir*d;
}
template<class F>static void recordingLanes(const Unit& u,F emit){
 vec2 aim(u.ax,u.az);
 emit(recordingLine(u,aim,0));
 if(night.weapon==Cards){
  float spread=night.tape.rank[SplitDeck]?.39f:.28f;
  emit(recordingLine(u,aim,-spread));emit(recordingLine(u,aim,spread));
 }
}
static void stepRecordingFight(Unit& u,float dt,vec2 player,vec2 target,float d,bool sight){
 const vec2 at(u.x,u.z);
 const auto& gear=night.tape;
 if(u.burst>0){
  u.burst=std::max(0.f,u.burst-dt);
  if(!u.burst)for(int j=1;j<=weaponKinds;j++){
   const int next=(night.weapon+j)%weaponKinds;
   if(gear.rank[weaponUpgradeIds[next]]){night.weapon=next;break;}
  }
  return;
 }
 if(u.wind>0){
  u.wind=std::max(0.f,u.wind-dt);
  if(u.wind>0)return;
  bool hit=false;
  vec2 aim(u.ax,u.az);
  if(recordingCircle())hit=glm::distance(player,aim)<recordingRadius();
  else recordingLanes(u,[&](vec2 end){
   vec2 segment=end-at;
   float t=clamp(glm::dot(player-at,segment)/std::max(.001f,glm::dot(segment,segment)),0,1);
   hit|=glm::distance(player,at+segment*t)<recordingRadius();
  });
  const bool heavy=recordedRelic(IronSigil)||night.weapon==BombSlot||gear.rank[weaponUpgradeIds[night.weapon]]>=3;
  if(hit&&dungeon.clear(u.x,u.z,g.x,g.z,.05f))hurtRook(u.x,u.z,heavy?2:1,2,false,balance::RecordingEnemy);
  emitBurst(heavy?BurstKind::Heavy:BurstKind::Steel,aim.x,.32f,aim.y);
  u.burst=.21f;u.wait=std::max(.56f,1.12f-.09f*gear.rank[Spring]-.18f*recordedRelic(ClockSpring));
  return;
 }
 u.wait-=dt;
 if(sight&&u.wait<=0&&d<=recordingRange()){
  const vec2 aim=night.weapon==Chair?at:player;
  u.ax=aim.x;u.az=aim.y;u.wind=night.weapon==BombSlot?1.12f:.79f;
  u.heading=atan2f(player.x-u.x,player.y-u.z);
  u.vx=u.vz=0;
  return;
 }
 vec2 dir=target-at;
 dir/=std::max(.001f,glm::length(dir));
 u.heading=atan2f(dir.x,dir.y);
 if(sight&&d<recordingRange()*.72f)dir=vec2(-dir.y,dir.x)*.68f;
 const float pace=1.48f+std::min(.75f,gear.rank[Boots]*.15f)+.22f*(gear.role==1);
 move(u.x,u.z,dir.x*pace*dt,dir.y*pace*dt,.28f);
}
