#pragma once

// The encounter position is reconstructed from the floor seed on resume.
static constexpr int whiteFloor=4;
static bool whitePlaced=false;
static vec2 whiteCenter{};

static uint32_t whiteMix(uint32_t seed){
 seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
 return seed;
}

// One appointment per campaign. Reconstruct the seed at the start of
// the window, so skipping a visit or resuming never rerolls the date.
static int whiteEncounterFloor(uint32_t seed,int floor){
 if(floor<whiteFloor||floor>whiteFloor+2)return 0;
 // Recover the floor-four seed from later floors without changing save data.
 for(int i=whiteFloor;i<floor;++i)seed=(seed-1013904223u)*4276115653u;
 seed=whiteMix(seed);
 // Keep the date of existing appointments across the update.
 return whiteFloor+int((seed/5)%3);
}
static_assert(uint32_t(1664525u*4276115653u)==1);

static bool blackVisitDue(){
 if(court.floor<=runFinalFloor)return whiteDeal==WhiteDeal::None&&
   whiteEncounterFloor(court.seed,court.floor)==court.floor;
 if(!runWon||night.tradedHere)return false;
 // Once per four Endless floors, measured from this campaign's final floor.
 const int offset=(court.floor-runFinalFloor-1)%4;
 uint32_t first=court.seed;
 for(int i=0;i<offset;++i)first=(first-1013904223u)*4276115653u;
 return int(whiteMix(first^0x9521f9a3u)%4)==offset;
}

static void placeWhite(){
 whitePlaced=false;
 if(coopActive||debt.active||!blackVisitDue())return;
 const auto& rooms=dungeon.rooms;
 size_t first=court.seed%rooms.size();
 for(size_t offset=0;offset<rooms.size();++offset){
  const auto& room=rooms[(first+offset)%rooms.size()];
  if(room.role!=Dungeon::Role::Combat&&room.role!=Dungeon::Role::Legacy)continue;
  const vec2 center(Dungeon::center(room.center.x),Dungeon::center(room.center.z));
  if(glm::length(center)<4.f)continue;
  for(vec2 shift:{vec2(0),vec2(1.68f,0),vec2(-1.68f,0),vec2(0,1.68f),vec2(0,-1.68f)}){
   const vec2 spot=center+shift;
   if(overlapsChest(spot))continue;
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

static bool validWhiteDeal(WhiteDeal offer){return offer>=WhiteDeal::ThreeHearts&&offer<=WhiteDeal::BorrowedTime;}

static bool acceptWhiteDeal(WhiteDeal offer){
 if(!nearWhite()||!validWhiteDeal(offer)||offer==whiteDeal)return false;
 // A replacement ends the previous effect. Rewinds already paid for stay paid.
 if(whiteDeal!=WhiteDeal::None){whiteCastlePending=false;night.spent=0;}
 if(court.floor>runFinalFloor)night.tradedHere=true;
 whiteDeal=offer;
 whitePlaced=false;
 g.hp=std::min(g.hp,float(court.maxHP()));
 if(whiteDeal==WhiteDeal::RedLedger)
  drops.erase(std::remove_if(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;}),drops.end());
 emitBurst(BurstKind::Royal,whiteCenter.x,.64f,whiteCenter.y);
 return true;
}
