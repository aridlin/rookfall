#pragma once

// Pairs derive from the current fighter's gear, including the guest's while
// swapped in. The draft and combat share these requirements.
struct WeaponPair {int a,b;const char *name,*detail;};
enum PairIndex {ReelHammer,WallPin,GuidedBank,BlastGuard};
static constexpr WeaponPair weaponPairs[]={
 {Hammer,SteelSpool,"HAMMER + YO-YO","FIRST RETURN HIT REARMS HAMMER"},
 {Chair,RivetGun,"CHAIR + RIVET","SHOVE FOES INTO WALLS TO PIN THEM"},
 {Cards,ArcLance,"CARDS + ARC","ONE BANKED CARD SEEKS THE BEAM TARGET"},
 {Bomb,Plating,"BOMB + GUARD","BOMB INTERRUPTS CUT GUARD WAIT BY 2S"},
};
static bool pairIngredient(int id){return id==Plating?guardEquipped():rankOf(id)>0;}
static bool pairActive(const WeaponPair& pair){
 return pairIngredient(pair.a)&&pairIngredient(pair.b);
}
static const WeaponPair* pairPreview(int id){
 if(id==GrandArsenal)id=arsenalCommission();
 if(id<0||id>=UpgradeCount||pairIngredient(id)||(id==Plating&&whiteDeal==WhiteDeal::OpenSeason))return nullptr;
 for(const auto& pair:weaponPairs){
  if((id==pair.a&&pairIngredient(pair.b))||(id==pair.b&&pairIngredient(pair.a)))return &pair;
 }
 return nullptr;
}

// Trigger on the original contact, never on a capture effect or another hit
// in the same return/blast. The normal attack queue still orders ready weapons.
static void reelHammer(const Unit& unit,vec2 direction){
 if(!pairActive(weaponPairs[ReelHammer])||cool[Hammer]<=0)return;
 cool[Hammer]=0;
 emitBurst(BurstKind::Ram,unit.x,.45f,unit.z,direction);
}
static void rechargeBlastGuard(){
 if(!pairActive(weaponPairs[BlastGuard])||guardTimer<=0)return;
 guardTimer=std::max(0.f,guardTimer-2.f);
 emitBurst(BurstKind::Check,g.x,.47f,g.z);
}

// Both rivets and chair shoves stop short of the wall. Only a pneumatic
// rivet earns Pinboard, and a chair pin preserves the Ejector's upward throw.
static bool pinAtWall(Unit& unit,vec2 shove,bool pneumatic){
 if(unit.hp<=0||unit.kind==4||dungeon.clear(unit.x,unit.z,unit.x+.90f*shove.x,unit.z+.90f*shove.y,.28f))return false;
 for(int step=0;step<6;++step){
  const float x=unit.x+.15f*shove.x,z=unit.z+.15f*shove.y;
  if(crossesShutter(unit.x,unit.z,x,z)||!dungeon.fits(x,z,.28f))break;
  unit.x=x;unit.z=z;
 }
 unit.wind=unit.burst=unit.vx=unit.vz=0;
 if(pneumatic)unit.vy=unit.y=0;
 unit.stun=std::max(unit.stun,pneumatic?1.45f:1.05f);
 emitBurst(BurstKind::Staple,unit.x,.49f,unit.z,shove);
 return true;
}
static void pinChairShove(Unit& unit,vec2 shove,bool alreadyStunned){
 // No renewed pin while stunned. Braced rooks and echoes shrug off shoves.
 if(alreadyStunned||!pairActive(weaponPairs[WallPin])||unit.wind>0||unit.burst>0||
    night.echoSlot==(&unit-units)+1)return;
 if(glm::dot(vec2(unit.vx,unit.vz),shove)>1.f)pinAtWall(unit,shove,false);
}

// The centre card usually hits before it can bounce and owns Split Deck.
// Send one outside card wide if the fighter can bank it against a nearby
// wall. The other cards retain their normal spread and aim.
static bool arcLocked();
struct GuidedWing {int card=-1;float spread=0;};
static GuidedWing bankWing(int count,float spread){
 if(!pairActive(weaponPairs[GuidedBank]))return {};
 if(arcLocked()){
  for(int side:{-1,1}){
   const float offset=.80f*side,angle=g.heading+offset;
   if(!dungeon.clear(g.x,g.z,g.x+3.6f*sinf(angle),g.z+3.6f*cosf(angle),.07f))return {side<0?0:count-1,offset};
  }
 }
 return {0,-(count/2)*spread};
}
static void guideBank(Shot& card){
 if(!arcLocked()||(card.touched&(uint64_t{1}<<arcTarget)))return;
 const auto& target=units[arcTarget];
 const vec2 gap(target.x-card.x,target.z-card.z);
 if(glm::dot(gap,gap)<.01f||crossesShutter(card.x,card.z,target.x,target.z)||
    !dungeon.clear(card.x,card.z,target.x,target.z,.07f))return;
 const vec2 direction=glm::normalize(gap);
 const float speed=std::hypot(card.vx,card.vz);
 card.vx=direction.x*speed;card.vz=direction.y*speed;
 traceChain({card.x,card.z},{target.x,target.z});
 emitBurst(BurstKind::ShortCircuit,card.x,.67f,card.z,direction);
}
