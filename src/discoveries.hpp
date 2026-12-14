#pragma once

// Two different corner rooms per floor. Placement uses the floor seed without
// consuming the combat RNG or altering generated layouts in existing saves.
struct DiscoveryState {
 uint32_t opened=0;
 int brass=0;
};
enum class DiscoveryReward { None, Brass, Health, Experience };
static DiscoveryState discoveries;
// Bits 2 through 5 belong to the chest, contract and overtime.
static constexpr unsigned spillwayPaid=1u<<6;
static std::array<vec2,2> discoveryCenters;
static constexpr int cacheBrass=2;
static constexpr float discoveryReach=1.18f;

static void placeDiscoveries(){
 if(dungeon.authored){
  constexpr Dungeon::Role vaults[]={Dungeon::Role::BrassVault,Dungeon::Role::FieldVault};
  for(int i=0;i<2;++i){
   const auto at=dungeon.roomWith(vaults[i]).center;
   discoveryCenters[i]={Dungeon::center(at.x),Dungeon::center(at.z+2)};
  }
  return;
 }
 static constexpr int corners[]={0,2,8,6};
 unsigned layout=court.seed*0x9e3779b9u;
 int first=int(layout>>30),second=(first+1+int((layout>>19)%3))%4;
 int rooms[]={corners[first],corners[second]};
 for(int i=0;i<2;++i){
  auto center=dungeon.rooms[rooms[i]].center;
  discoveryCenters[i]={Dungeon::center(center.x),Dungeon::center(center.z)+2.70f};
 }
}
static bool discoveryOpened(int i){return (discoveries.opened&(1u<<i))!=0;}
static int nearDiscovery(){
 for(int i=0;i<2;++i)
  if(!discoveryOpened(i)&&glm::distance(discoveryCenters[i],vec2(g.x,g.z))<=discoveryReach)return i;
 return -1;
}
static DiscoveryReward claimDiscovery(){
 if(g.mode!=1)return DiscoveryReward::None;
 int i=nearDiscovery();
 if(i<0)return DiscoveryReward::None;
 discoveries.opened|=1u<<i;
 if(i==0){discoveries.brass+=cacheBrass;return DiscoveryReward::Brass;}
 if(g.hp<court.maxHP()){balance::heal(g.hp,std::min(g.hp+1.f,float(court.maxHP())));return DiscoveryReward::Health;}
 g.xp+=2;balance::gainedXp(2);
 return DiscoveryReward::Experience;
}
