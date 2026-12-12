#pragma once

// Bit two of the floor's discovery mask is the paid chest. Its contents are
// granted immediately so the reveal can be interrupted without losing loot.
struct Treasure {
 vec2 at{};
 bool placed=false,prize=false;
 int reward=-1,seat=0;
 float age=3;
};
static Treasure treasure;
static constexpr int chestBit=2;
static constexpr float chestStop=.067f,chestFlash=.28f,chestDuration=2.1f;
static int chestPrice(){return 8+std::min(22,2*(court.floor-1));}
static bool overlapsChest(vec2 spot){return treasure.placed&&glm::distance(spot,treasure.at)<2.85f;}
static bool chestPresent(){return treasure.placed&&!debt.active&&!featuredKind;}
static bool nearChest(){
 return chestPresent()&&!discoveryOpened(chestBit)&&glm::distance(treasure.at,vec2(g.x,g.z))<=1.55f&&
        dungeon.clear(g.x,g.z,treasure.at.x,treasure.at.y,.08f);
}
static void placeChest(){
 treasure={};
 const auto& rooms=dungeon.rooms;
 for(bool fallback:{false,true})for(size_t n=0;n<rooms.size();++n){
  const auto& room=rooms[((court.seed>>9)+n)%rooms.size()];
  if(fallback?room.role!=Dungeon::Role::Junction:room.role!=Dungeon::Role::Combat&&room.role!=Dungeon::Role::Legacy)continue;
  vec2 center(Dungeon::center(room.center.x),Dungeon::center(room.center.z));
  for(float depth:{0.f,1.35f,-1.35f})for(float side:{1.f,-1.f}){
   vec2 p=center+vec2(side*2.7f,depth);
   if(glm::length(p)<4||!dungeon.fits(p.x,p.y,.64f)||!dungeon.fits(p.x,p.y+1.16f,.4f)||!dungeon.clear(p.x,p.y,center.x,center.y,.35f))continue;
   if(glm::distance(p,mintCenter)<3.2f||glm::distance(p,trialCenter)<3.2f)continue;
   if(std::any_of(landmarks.begin(),landmarks.end(),[&](const Landmark& l){return glm::distance(p,l.center)<2.6f;}))continue;
   if(std::any_of(discoveryCenters.begin(),discoveryCenters.end(),[&](vec2 d){return glm::distance(p,d)<3.f;}))continue;
   treasure.at=p;treasure.placed=true;return;
  }
 }
}
static int treasureReward(bool guaranteedRare=false){
 // Seed the roll separately from combat so waiting a frame cannot reroll a box.
 uint32_t seed=court.seed^0xb5941e37u;
 auto roll=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;};
 const float chance=roll();
 int tier=chance<.08f+.5f*luckBonus()?2:guaranteedRare||chance<.48f+luckBonus()?1:0;
 int pool[UpgradeCount],size=0;
 for(int rarity:{tier,1,2,0}){
  if(guaranteedRare&&rarity==0)continue;
  for(int id=0;id<UpgradeCount;++id){
   if(id==Recovery||!keepsWeaponCount(id)||!rankAvailable(id)||int(catalog[id].rarity)!=rarity)continue;
   if(stackingRank(id)&&rankOf(id)>=catalog[id].cap&&g.level<24)continue;
   pool[size++]=id;
  }
  if(size)return pool[int(roll()*size)];
 }
 return -1;
}
static bool buyChest(){
 if(g.mode!=1||g.hp<=0||!nearChest()||marks<chestPrice())return false;
 const int id=treasureReward();
 if(id<0)return false;
 discoveries.opened|=1u<<chestBit;
 marks-=chestPrice();
 applyLevelReward(id);
 treasure.reward=id;treasure.age=0;treasure.seat=guestFighterActive?1:0;
 return true;
}

// A floor offers one of two contracts. Store the choice with the floor, and
// leave the attack warning window untouched even under the faster curse.
static constexpr unsigned curseMask=8u, overtimeMask=16u,guestContract=32u;
static bool bossCursed(){return (discoveries.opened&curseMask)!=0;}
static bool armoredCourt(){return ((court.seed>>11)&1)!=0;}
static bool nearContract(){
 return chestPresent()&&discoveryOpened(chestBit)&&treasure.age>=chestDuration&&
        !court.summoned&&!court.arbiter()&&!bossCursed()&&g.hp>0&&
        glm::distance(treasure.at,vec2(g.x,g.z))<=1.55f&&dungeon.clear(g.x,g.z,treasure.at.x,treasure.at.y,.08f);
}
static bool signContract(){
 if(g.mode!=1||!nearContract())return false;
 discoveries.opened|=curseMask|(guestFighterActive?guestContract:0u);
 emitBurst(BurstKind::CrownBreak,treasure.at.x,.58f,treasure.at.y);
 return true;
}
static void payContract(){
 if(!bossCursed())return;
 // Called once from the living-to-defeated transition, regardless of last hit.
 bool guest=coopActive&&(discoveries.opened&guestContract);
 GuestFighter owner(guest!=guestFighterActive);
 int id=treasureReward(true);
 if(id<0){
  // If every eligible rare is capped or banished, issue the repeatable
  // crown relic instead. No forced weapon slots or unbanishing.
  applyRoyalRelic(IronSigil);
  id=UpgradeCount+IronSigil;
 }else applyLevelReward(id);
 treasure.prize=true;treasure.reward=id;treasure.seat=guest;treasure.age=chestFlash-.01f;
}
static bool overtime(){return (discoveries.opened&overtimeMask)!=0;}
static int overtimeTier(){return overtime()?1+int(std::clamp(court.timer,0.f,60.f)/15):0;}
static bool nearOvertime(){
 if(!court.defeated||overtime()||!chestPresent()||g.hp<=0||treasure.age<chestDuration)return false;
 for(const auto& d:drops)if(d.type==Loot::Crown&&d.age>=crownSettleTime){
  float range=glm::distance(vec2(d.x,d.z),vec2(g.x,g.z));
  return range>.9f&&range<=3.5f&&dungeon.clear(g.x,g.z,d.x,d.z,.08f);
 }
 return false;
}
static bool startOvertime(){
 if(g.mode!=1||!nearOvertime())return false;
 discoveries.opened|=overtimeMask;
 // The attack timer is idle after defeat and already persists in checkpoints.
 court.timer=0;spawn=.65f;
 emitBurst(BurstKind::BellRelease,g.x,.5f,g.z);
 return true;
}
