#pragma once
// Compute once per layout. Adjacent pairs fire together so a safe lane
// stays open past the machine even when the room has a narrow exit.
struct HotPlate {vec2 center;float offset;};
static constexpr float platePeriod=4.f,plateHalf=.91f;
static const std::vector<HotPlate>& hotPlates(){
 static unsigned layout=~0u;
 static std::vector<HotPlate> plates;
 if(layout==dungeon.generation)return plates;
 layout=dungeon.generation;plates.clear();
 for(auto& room:dungeon.rooms){
  using Role=Dungeon::Role;
  if(room.role!=Role::Combat&&room.role!=Role::Junction&&room.role!=Role::Arena)continue;
  const float offset=float((room.center.x+room.center.z)%4);
  for(int side:{-1,1}){
   for(auto d:{vec2(2,0),vec2(0,2),vec2(2,1),vec2(1,2),vec2(2,-1),vec2(1,-2)}){
    const vec2 p(Dungeon::center(room.center.x+side*int(d.x)),Dungeon::center(room.center.z+side*int(d.y)));
    if(!dungeon.fits(p.x,p.y,plateHalf))continue;
    plates.push_back({p,offset});break;
   }
  }
 }
 return plates;
}
static float factoryTime(float t){
 const float at=consequences.changedAt;
 if(consequences.power==PowerMode::Cut)return at;
 if(consequences.power==PowerMode::Overdrive)return t+(t-at)*.5f;
 return t;
}
static float platePhase(const HotPlate& p){return fmodf(factoryTime(g.clock)+p.offset,platePeriod);}
static void stepHotPlates(float previousClock){
 if(route!=Route::Foundry||consequences.power==PowerMode::Cut||court.defeated||court.arrival>0)return;
 for(auto& plate:hotPlates()){
  if(floorf((factoryTime(previousClock)+plate.offset)/platePeriod)==floorf((factoryTime(g.clock)+plate.offset)/platePeriod))continue;
  auto p=plate.center;
  auto onPlate=[&](float x,float z){return fabsf(x-p.x)<=plateHalf&&fabsf(z-p.y)<=plateHalf;};
  if(onPlate(g.x,g.z))hurtRook(p.x,p.y,1,hotPlateSource);
  if(coopActive&&onPlate(guestRook.x,guestRook.z))hurtPartner(p.x,p.y,1,hotPlateSource);
  for(auto& u:units){
   if(u.hp<=0||u.kind==4||u.y>.4f||!onPlate(u.x,u.z))continue;
   if(fieldEnabled())conduct(u,p,false);
   damage(u,4,0,0,0,1.8f,true);
  }
  emitBurst(BurstKind::Bellows,p.x,.06f,p.y);
 }
}

// The breaker at the back of each bay isolates only its own bus.
static constexpr float railPeriod=4.8f,railHalfWidth=1.65f,railHalfDepth=.38f;
static vec2 railCenter(unsigned i){return landmarks[i].center+vec2(0,1.26f);}
static float railOffset(unsigned i){return i*railPeriod*.25f;}
static float railPhase(unsigned i){return fmodf(g.clock+railOffset(i),railPeriod);}
static void stepRails(float previousClock){
 if(route!=Route::Subbasement||court.defeated||court.arrival>0||debt.active)return;
 for(unsigned i=0;i<landmarks.size();++i){
  if(landmarkUsed(i)||floorf((previousClock+railOffset(i))/railPeriod)==floorf((g.clock+railOffset(i))/railPeriod))continue;
  vec2 p=railCenter(i);
  auto onRail=[&](float x,float z){return fabsf(x-p.x)<=railHalfWidth&&fabsf(z-p.y)<=railHalfDepth;};
  if(onRail(g.x,g.z))hurtRook(p.x,p.y,1,circuitSource);
  if(coopActive&&onRail(guestRook.x,guestRook.z))hurtPartner(p.x,p.y,1,circuitSource);
  for(auto& u:units)if(u.hp>0&&u.kind!=4&&u.y<=.4f&&onRail(u.x,u.z)){
   if(fieldEnabled())conduct(u,p,true);
   damage(u,4,0,0,0,1.8f,true);
  }
  emitBurst(BurstKind::Check,p.x,.14f,p.y);
 }
}
