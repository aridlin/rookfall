#pragma once

// The encounter position is reconstructed from the floor seed on resume.
static constexpr int whiteFloor=4;
static bool whitePlaced=false;
static vec2 whiteCenter{};

static void placeWhite(){
 whitePlaced=false;
 if(coopActive||debt.active||court.floor!=whiteFloor||whiteDeal!=WhiteDeal::None)return;
 const auto& rooms=dungeon.rooms;
 size_t first=court.seed%rooms.size();
 for(size_t offset=0;offset<rooms.size();++offset){
  const auto& room=rooms[(first+offset)%rooms.size()];
  if(room.role!=Dungeon::Role::Combat&&room.role!=Dungeon::Role::Legacy)continue;
  const vec2 center(Dungeon::center(room.center.x),Dungeon::center(room.center.z));
  if(glm::length(center)<4.f)continue;
  for(vec2 shift:{vec2(0),vec2(1.68f,0),vec2(-1.68f,0),vec2(0,1.68f),vec2(0,-1.68f)}){
   const vec2 spot=center+shift;
   if(!dungeon.fits(spot.x,spot.y,.52f)||!dungeon.clear(center.x,center.y,spot.x,spot.y,.32f))continue;
   if(glm::distance(spot,mintCenter)<1.70f||glm::distance(spot,trialCenter)<1.70f)continue;
   if(std::any_of(landmarks.begin(),landmarks.end(),[&](const Landmark& mark){return glm::distance(spot,mark.center)<1.55f;}))continue;
   if(std::any_of(discoveryCenters.begin(),discoveryCenters.end(),[&](vec2 stash){return glm::distance(spot,stash)<1.55f;}))continue;
   whiteCenter=spot;
   whitePlaced=true;
   return;
  }
 }
}

static bool whitePresent(){return whitePlaced&&!coopActive&&!debt.active;}
static bool nearWhite(){
 return whitePresent()&&g.hp>0&&g.mode==1&&glm::distance(vec2(g.x,g.z),whiteCenter)<=1.24f&&
  dungeon.clear(g.x,g.z,whiteCenter.x,whiteCenter.y,.06f);
}

static bool validWhiteDeal(WhiteDeal offer){return offer>=WhiteDeal::ThreeHearts&&offer<=WhiteDeal::RedLedger;}

static bool acceptWhiteDeal(WhiteDeal offer){
 if(!nearWhite()||!validWhiteDeal(offer))return false;
 whiteDeal=offer;
 whitePlaced=false;
 if(whiteDeal==WhiteDeal::ThreeHearts)g.hp=std::min(g.hp,float(court.maxHP()));
 if(whiteDeal==WhiteDeal::RedLedger)
  drops.erase(std::remove_if(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;}),drops.end());
 emitBurst(BurstKind::Royal,whiteCenter.x,.64f,whiteCenter.y);
 return true;
}
