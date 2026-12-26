#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void tap(int key){inputKey(key,true,false);inputKey(key,false,false);}
static void startFromMenu(int preset){
 show(Screen::Title,1);savedRun.clear();tap(4);
 assert(screen==Screen::RunSetup&&focused==3);
 tap(6+preset);
 assert(previewPreset==RunPreset(preset)&&screen==Screen::RunSetup);
 tap(4);assert(screen==Screen::Play&&runPreset==RunPreset(preset));
}
int main(){
 sound=false;accessibilityMode=true;profile.awards=introSeen|brassPartySeen;
 profile.highestDifficulty=selectedDifficulty=3;
 profile.crowns=1;profile.heirloom=1;
 const int workshop=(1<<StockCount)-1;
 profile.stock=workshop;profile.kit=VanguardKit;
 for(int i=0;i<3;i++){
  startFromMenu(i);
  assert(runDifficulty==3&&runFinalFloor==campaignLength(3));
  assert(profile.stock==workshop&&profile.kit==VanguardKit&&profile.heirloom==1);
  assert((court.vitality>0)==(i==0));
  for(int id:{QuickCastle,FieldCoil,Boots,Spring,PatchKit,CrownBreaker})
   assert(ranks[id]==(i==0));
  assert(ranks[Plating]==(i<2)&&ranks[Pomeranian]==(i<2));
  assert(hasRelic(CounterDeadbolt)==(i<2));
  assert(scaledBrass(40)==52+i*10);
  assert(waveRate()==1.f+.25f*i);
  const auto checkpointBytes=savedRun;
  assert(!checkpointBytes.empty());
  show(Screen::Title,1);invoke(0);assert(screen==Screen::Replace);
  invoke(0);assert(screen==Screen::RunSetup);
  tap(6+(i+1)%3);tap(5);assert(screen==Screen::Replace&&savedRun==checkpointBytes);
  invoke(1);assert(screen==Screen::Title&&savedRun==checkpointBytes);
  start(Hammer,901);assert(runPreset==RunPreset::Classic);
  assert(unpack(checkpointBytes,false)&&runPreset==RunPreset::Classic);
  invoke(1);assert(screen==Screen::Play&&runPreset==RunPreset(i)&&night.tape.activePreset==0);
  assert(runDifficulty==3&&scaledBrass(40)==52+i*10);
  Bytes bad=checkpointBytes;
  auto marker=bad.size()-sizeof(FieldState)-sizeof(Consequences)-sizeof(Mastery)-sizeof(NightShift)
             +offsetof(NightShift,tape)+offsetof(LostBuild,activePreset);
  assert(bad[marker]==i);bad[marker]=9;
  uint32_t sum=digest(bad);std::memcpy(bad.data()+offsetof(RunSave,checksum),&sum,sizeof sum);
  assert(!unpack(bad,true)&&runPreset==RunPreset(i));
  g.hp=2;advanceFloor();assert(g.hp==(i==2?2:3));
  carriedRelics|=1u<<AmberVial;g.hp=2;advanceFloor();assert(g.hp==5);
 }
 // Verify the actual incoming pieces, not just the preset labels.
 for(int i=0;i<3;i++){
  start(Chair,179,0,RunPreset(i));spawnCount=0;
  bool variant=false,bossGuard=false;
  for(int n=0;n<16;n++){
   const auto u=makeReinforcement({1,0});
   variant|=variantKind(u.kind);bossGuard|=elite(u);
  }
  assert(variant==(i>0)&&bossGuard==(i==2));
  court.floor=2;spawnCount=0;bossGuard=false;
  for(int n=0;n<16;n++)bossGuard|=elite(makeReinforcement({0,1}));
  assert(bossGuard==(i>0));
 }
 auto solo=savedRun;
 show(Screen::Multiplayer);invoke(0);tap(5);
 assert(screen==Screen::Multiplayer&&!coopActive);
 invoke(0);invoke(2);invoke(3);
 assert(coopActive&&runPreset==RunPreset::Brutal&&!ranks[Plating]&&savedRun==solo);
 {GuestFighter fighter;assert(!ranks[Plating]&&!ranks[Boots]);g.hp=0;}
 g.hp=2;advanceFloor();assert(g.hp==2);
 {GuestFighter fighter;assert(g.hp>0);}
 leaveCoop();sandboxRun=true;beginRun();
 assert(runPreset==RunPreset::Classic&&savedRun==solo);
}
