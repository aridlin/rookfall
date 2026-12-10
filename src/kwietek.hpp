#pragma once

struct CounterDebt {
 int marks=0,due=0,active=0;
};
static CounterDebt debt;
static unsigned kwietekMusicSerial=0;
static constexpr int counterCreditLimit=20;
static constexpr float kwietekIntroTime=6.65f;
static constexpr float kwietekWinTime=2.35f,kwietekStampAt=.62f,kwietekIrisTime=.24f;
static constexpr float kwietekTell=.66f,kwietekCadence=.14f,kwietekBurstGap=.90f,kwietekReload=4.2f;
static constexpr int kwietekBurstsPerReload=3;
static constexpr float kwietekAimLock=.22f;

static bool counterCreditAvailable(int gap){
 const int delay=3+int((court.seed>>7)&1u);
 return !coopActive&&!debt.marks&&gap>0&&gap<=counterCreditLimit&&
        (runWon||court.floor+delay<=runFinalFloor);
}

static void setCollectionLayout(){
 constexpr int mid=Dungeon::side/2;
 dungeon.authored=false;dungeon.floor.fill(0);dungeon.roomAt.fill(-1);
 dungeon.encounterAt.fill(0);dungeon.source=-1;++dungeon.generation;
 dungeon.rooms.fill({{mid,mid},0,0,Dungeon::Role::Legacy});
 for(int z=-4;z<=4;++z)for(int x=-5;x<=5;++x)dungeon.carve(mid+x,mid+z);
 for(int x:{-2,2})
  dungeon.floor[Dungeon::index(mid+x,mid)]=0;
 dungeon.rebuildClearance();
 dungeon.updateFlow(g.x,g.z);
}

static void startCollection(){
 debt.active=1;
 ++kwietekMusicSerial;
 drops.clear();court.target.clear();court.summoned=court.defeated=false;
 court.warning=court.strike=court.hurt=court.block=court.arrival=0;
 for(auto& unit:units)unit={};
 for(auto& shot:shots)shot={};
 g.x=0;g.z=3.35f;g.mode=1;g.phase=5;g.freeze=0;g.inv=0;g.dirX=0;g.dirZ=-1;
 resetCastle();resetBursts();scooterContact=false;
 if(ridingScooter())mountScooter();
 guardTimer=recoil=0;driven={};rivetShot={};spool={};bomb={};arcTarget=-1;arcAge=0;echoAt=-1;
 for(float& remaining:cool)remaining=0;
 setCollectionLayout();
 auto& boss=units[kingSlot];
 boss.kind=4;boss.z=-3.40f;boss.hp=boss.maxHp=72.f+8.f*court.floor+6.f*runDifficulty;
 boss.wait=kwietekIntroTime;boss.wind=.48f;boss.az=1;
 court.kingHealth=int(boss.maxHp);
 callPomeranian();
}
