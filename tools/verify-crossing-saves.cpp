// Build twice: with -DROOK_PRIOR -I<0.23.4 root> -I<0.23.4 root>/include
// for the unchanged reader, and as a normal verifier for the release.
// Run updated write, prior exchange, updated read in an empty scratch dir.
#define ROOK_BENCH
#ifdef ROOK_PRIOR
#include <src/app.cpp>
#else
#include "../src/app.cpp"
#endif
#include <cassert>
#include <fstream>
#include <string>

using Role=PieceRole;
static void store(const std::string& path){
 const auto record=encodeProfile(profile,captureRun());
 std::ofstream out(path,std::ios::binary);
 out.write(reinterpret_cast<const char*>(record.data()),record.size());
 assert(out);
}
static void read(const std::string& path){
 std::ifstream input(path,std::ios::binary|std::ios::ate);assert(input);
 loadedRecord.resize(size_t(input.tellg()));input.seekg(0);
 input.read(reinterpret_cast<char*>(loadedRecord.data()),loadedRecord.size());assert(input);
 decodeProfile(loadedRecord,profile,savedRun);
 assert(!savedRun.empty());
 show(Screen::Title);resumeRun();
 assert(screen==Screen::Play&&night.campaign);
}
static void fresh(Role role){
 show(Screen::Title);chosenRole=role;beginRun();
 assert(screen==Screen::Play&&activeRole()==role);
}
static std::string path(int role,int ghost){return "pair-"+std::to_string(role)+"-"+std::to_string(ghost);}
static void defeat(){
 g.inv=g.freeze=court.arrival=0;runIris=false;
 hurtRook(g.x+1,g.z,99,6,true);tickFrame(.02f); // Ignore any carried guard.
 assert(screen==Screen::Over&&savedRun.empty());
}
int main(int argc,char** argv){
 sound=false;accessibilityMode=true;
 if(argc==1){
  for(int i=0;i<roleCount;++i)for(int j=0;j<roleCount;++j){
   start(Hammer,117);roles[0]=Role(i);night.tape.role=j;
   auto prior=captureRun();start(Hammer,301);
   assert(unpack(prior,true)&&activeRole()==Role(i)&&night.tape.role==j);
  }
  puts("All player and ghost combinations round-tripped locally.");
  return 0;
 }
 assert(argc==2);
 const std::string mode(argv[1]);
#ifdef ROOK_PRIOR
 static_assert(roleCount==5);
 assert(mode=="exchange");
 for(int i=0;i<6;i++)for(int j=0;j<6;j++){
  const auto file=path(i,j);read(file);
  assert(activeRole()==Role(i%5)&&night.tape.role==j%5&&profile.black.lost.role==j%5);
  assert(g.kills==7&&profile.brass==91&&night.tape.rank[Boots]==2);
  assert(night.tape.level==11&&night.tape.trace[0].x==-30);
  assert(!profile.heirloom&&profile.crowns==31);
  assert((profile.black.clues&Named)&&!(profile.black.clues&Released));
  ++g.kills;profile.black.clues|=WhiteHeard;
  checkpoint(true);store(file+"-back");
 }
 // Clearing an old save, picking another piece and starting again must
 // never propagate the previous run's marker to the new player.
 for(int i=0;i<5;i++){
  read(path(5,5));fresh(Role(i));store("new-"+std::to_string(i));
 }
 read(path(5,5));profile.heirloom=2;store("changed-heirloom");
 read(path(5,5));defeat();
 assert(profile.black.lost.role==0);
 fresh(Role::Rook);store("post-loss");
 read(path(5,5));advanceFloor();store("next-floor");
 read("unwon");assert(activeRole()==Role::Rook&&!profile.crowns&&!profile.heirloom);
 while(court.floor<runFinalFloor)advanceFloor();
 court.summoned=court.defeated=true;
 court.seals=court.issued=court.quota();
 drops.clear();leaveDrop(Loot::Crown,g.x,g.z);g.freeze=0;g.mode=1;
 tickFrame(crownSettleTime+.02f);
 for(int i=0;i<60&&screen==Screen::Play;++i)tickFrame(.02f);
 assert(screen==Screen::Victory&&runWon&&profile.crowns==1);
 fresh(Role::Rook);store("post-win");
 // Ordinary pre-crossover profile and a pending legacy crown.
 profile={};profile.awards=introSeen|brassPartySeen;fresh(Role::Rook);
 awardPieceCrown(profile,Role::Rook);store("normal");
 puts("0.23.4 resumed and saved 36 pairs, five replacement runs, one loss, a floor change and a vanilla run.");
#else
 static_assert(roleCount==6);
 if(mode=="write"){
  for(int i=0;i<6;i++)for(int j=0;j<6;j++){
   profile={};profile.awards=introSeen|brassPartySeen;
   profile.feats=crossingBit;profile.stock=1<<KikoStock;
   profile.brass=91;profile.crowns=63;profile.heirloom=6;
   profile.black.clues=Named;auto& ghost=profile.black.lost;
   ghost.floor=1;ghost.role=j;ghost.level=11;ghost.primary=Hammer;
   ghost.rank[Hammer]=1;ghost.rank[Boots]=2;ghost.frames=1;ghost.trace[0].x=-30;
   fresh(Role(i));g.kills=7;
   store(path(i,j));
   assert(ghost.role==j&&night.tape.role==j&&activeRole()==Role(i));
   assert(!ghost.recordedVisitor&&!night.tape.activeVisitor);
  }
  profile.crowns=0;profile.heirloom=0;
  fresh(Role::Fishguy);store("unwon");
  puts("Wrote 36 combinations of current piece and previous recording.");
  return 0;
 }
 assert(mode=="read");
 for(int i=0;i<6;i++)for(int j=0;j<6;j++){
  read(path(i,j)+"-back");
  assert(activeRole()==Role(i)&&night.tape.role==j&&profile.black.lost.role==j);
  assert(!night.tape.activeVisitor&&!night.tape.recordedVisitor);
  assert(!profile.black.lost.activeVisitor&&!profile.black.lost.recordedVisitor);
  assert(g.kills==8&&profile.brass==91&&night.tape.rank[Boots]==2);
  assert(night.tape.level==11&&night.tape.trace[0].x==-30);
  assert(crossingOwned()&&profile.crowns==63&&profile.heirloom==6);
  assert(profile.black.clues==(Named|WhiteHeard));
  assert(profile.rosterAtStart==63&&kikoActive());
 }
 for(int i=0;i<5;i++){
  read("new-"+std::to_string(i));
  assert(activeRole()==Role(i)&&night.tape.role==5&&crossingOwned());
  assert(profile.black.lost.role==5&&!g.kills);
 }
 read("changed-heirloom");assert(profile.heirloom==2&&profile.crowns==63);
 read("post-loss");assert(activeRole()==Role::Rook&&!night.tape.role&&!profile.black.lost.role&&crossingOwned());
 read("next-floor");assert(activeRole()==Role::Fishguy&&night.tape.role==5&&court.floor==2);
 read("post-win");assert(activeRole()==Role::Rook&&profile.crowns==1&&crossingOwned()&&night.tape.role==5);
 read("normal");assert(activeRole()==Role::Rook&&!crossingOwned()&&profile.crowns==1&&profile.rosterAtStart==(newCrown|1));
 puts("All active and recorded roles, new runs, loss, legacy crown, progression, gear and entitlement round trips passed.");
#endif
}
