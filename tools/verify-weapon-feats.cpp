#define ROOK_BENCH
#include "../src/app.cpp"
#include "legacy-rank-fixture.hpp"
#include <cassert>

static void arena(int slot){
 start(slot,717);
 for(int x=1;x<Dungeon::side-1;++x)for(int z=1;z<Dungeon::side-1;++z)
  dungeon.floor[Dungeon::index(x,z)]=1;
 dungeon.rebuildClearance();
 g.dirX=1;g.dirZ=0;
}
static Unit& target(int i,float x,float hp=1){
 auto& u=units[i];u={};u.x=x;u.maxHp=u.hp=hp;return u;
}
static void expect(std::initializer_list<WeaponFeat> feats){
 for(auto id:feats){
  if(!(pendingFeats&featBit(id)))fprintf(stderr,"Missing %s\n",awards[weaponAward(id)].name);
  assert(pendingFeats&featBit(id));
 }
 assert(collectWeaponFeats());
}
static void tryFeats(){
 arena(Hammer);
 for(int i=0;i<3;i++)target(i,.8f+i*.53f);
 attack(Hammer,1,0);strikeMelee(1);expect({HammerTriple});
 arena(Hammer);ranks[PileDriver]=1;
 auto& body=target(0,1);target(1,2.1f,20);
 attack(Hammer,1,0);strikeMelee(1);
 for(int i=0;i<30&&driven.slot>=0;++i){
  move(body.x,body.z,body.vx/60.f,0,.28f);stepDrivenPiece(1.f/60);
 }
 expect({Cannonball});
 arena(Hammer);target(kingSlot,1).kind=4;
 attack(Hammer,1,0);strikeMelee(1);expect({RoyalGavel});
 arena(Chair);ranks[WideSweep]=1;
 for(int i=0;i<4;i++)target(i,i-1.2f);
 units[0].kind=1;units[0].phase=-2;
 attack(Chair,1,0);strikeMelee(1);expect({SeatingPlan,BlindSide,FrontRow});
 arena(SpoolSlot);
 target(0,.62f,10).kind=4;units[0].wait=1.f;
 target(1,1.62f,10);target(2,2.62f,10);
 castSpool();stepSpool(spoolLaunch,spoolTurn);stepSpool(spoolReturn,spoolCatch);
 assert(!(pendingFeats&featBit(Trawl)));
 arena(Cards);
 Shot card{};creditCardHit(card,0);creditCardHit(card,5);creditCardHit(card,0);
 assert(!(pendingFeats&featBit(StraightLine)));
 creditCardHit(card,37);assert(pendingFeats&featBit(StraightLine));
 arena(Cards);
 for(int i=0;i<3;i++)target(i,.5f+i);
 shots[0]={0,0,6.6f,0,1,1,2,banked};
 for(int i=0;i<30;i++)stepCards(1.f/60);
 expect({BankJob,StraightLine});
 arena(Cards);target(0,.3f);
 shots[0]={0,0,6.6f,0,1,1,0,secondaryCard};stepCards(1.f/60);
 expect({PartingGift});
 arena(SpoolSlot);
 for(int i=0;i<3;i++)target(i,.62f+i,2);
 castSpool();stepSpool(spoolLaunch,spoolTurn);stepSpool(spoolReturn,spoolCatch);
 expect({Rewind,RoundTrip,Trawl});
 arena(RivetSlot);ranks[BoredBarrel]=1;
 target(0,1);target(1,2);target(2,5.25f);fireRivet();expect({ThreeDeep,LongShot});
 arena(RivetSlot);ranks[PneumaticBolt]=1;
 for(int z=1;z<Dungeon::side-1;z++)dungeon.floor[Dungeon::index(Dungeon::side/2+2,z)]=0;
 dungeon.rebuildClearance();target(0,1.5f*Dungeon::tile-.64f,20);fireRivet();expect({Pinboard});
 arena(ArcSlot);ranks[ArcFocus]=1;
 auto& bishop=target(0,1.4f,20);bishop.kind=1;bishop.wind=.8f;
 for(int i=0;i<62;i++)stepArc(1.f/60);
 expect({CutPower});
 arena(ArcSlot);ranks[ArcBridge]=1;target(0,1,20);target(1,1.6f);
 for(int i=0;i<14;i++)stepArc(1.f/60);
 expect({JumpStart});
 arena(ArcSlot);ranks[LiveWire]=1;target(0,1);captureChain({0,0},ArcSlot);
 expect({LiveChain});
 start(Hammer,717);
 auto bay=wallFixtures().front();vec2 spot=bay.center+bay.inward*.8f;
 ranks[Bomb]=1;bomb={spot,spot,bombFuse-.01f,4};stepBomb(.02f);
 expect({Renovator});
 arena(BombSlot);
 for(int i=0;i<3;i++)target(i,.16f*i).wind=.3f;
 bomb={{0,0},{0,0},bombFuse-.01f,4};stepBomb(.02f);expect({BlastRadius,QuietPlease});
}
static void saveAndEquip(){
 assert(profile.feats==weaponFeatMask&&profile.awards==0);
 assert(runUnlocks.feats==weaponFeatMask);
 prepareUnlockReview();
 assert(unlockCards.size()==WeaponFeatCount);
 profile.awards=0xffffffff;
 weaponStylesPacked=3u<<kikoStyleShift;
 for(int slot=0;slot<weaponKinds;slot++){
  skinCategory=slot+1;
  for(int n=0;n<3;n++){
   int style=weaponSkinCount(slot)-3+n;skinPreview=style;
   assert(previewStyle().award==FirstWeaponAward+3*slot+n);
   assert(equipPreview()&&equippedWeapon(slot)==style);
   loadCosmetics(0,weaponStylesPacked);
   assert(equippedKiko()==3&&equippedWeapon(slot)==style);
  }
 }
 for(int slot=0;slot<weaponKinds;slot++)assert(equippedWeapon(slot)==weaponSkinCount(slot)-1);
 start(Hammer,717);runUnlocks.feats=weaponFeatMask;
 Profile restored;Bytes run;
 decodeProfile(encodeProfile(profile,captureRun()),restored,run);
 assert(restored.feats==weaponFeatMask&&unpack(run,true)&&runUnlocks.feats==weaponFeatMask);
 auto data=encodeProfile(profile,captureV34());
 data.erase(data.begin()+journalHeaderSize,data.begin()+profileHeaderSize);
 uint32_t h[]={profileWithJournal,uint32_t(data.size()),0};
 std::memcpy(data.data(),h,sizeof h);h[2]=digest(data);std::memcpy(data.data(),h,sizeof h);
 decodeProfile(data,restored,run);
 assert(!restored.feats&&restored.awards==profile.awards&&unpack(run,true)&&!runUnlocks.feats);
}
static void brass(){
 for(int tier=0;tier<=maximumDifficulty;tier++){
  start(Hammer,717,tier);
  Profile p;
  for(int i=0;i<runFinalFloor;++i){
   mint.brass+=mintPayout;
   p=bankBrass(p,runBrass());
   discoveries.brass+=cacheBrass;
   p=bankBrass(p,runBrass());p=bankBrass(p,runBrass());
   assert(p.brass==int(std::round(6*(i+1)*(1+tier*.10))));
  }
  int before=p.brass;runWon=true;
  p=bankBrass(p,runBrass());p=bankBrass(p,runBrass());
  assert(p.brass-before==40+tier*4);
  p.brass=brassLimit-1;p.claimed=0;
  assert(bankBrass(p,runBrass()).brass==brassLimit);
 }
}
int main(){
 sound=false;
 sandboxRun=true;performFeat(HammerTriple);assert(!collectWeaponFeats());
 sandboxRun=false;coopActive=true;performFeat(HammerTriple);assert(!collectWeaponFeats());
 coopActive=false;tryFeats();saveAndEquip();brass();
 puts("21 combat triggers, all rewards, slots, Kiko, old and new saves, sandbox/co-op and tiers 0-20 passed.");
}
