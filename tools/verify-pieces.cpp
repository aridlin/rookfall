#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include "legacy-rank-fixture.hpp"

static void fixture(PieceRole role){
 start(Hammer,117);
 roles[0]=role;
 g.freeze=0;
 court.arrival=0;
 for(auto& u:units)u.hp=0;
}

int main(){
 for(int i=0;i<roleCount;++i){
  auto role=PieceRole(i);
  start(Hammer,117);
  roles[0]=role;
  auto checkpoint=captureRun();
  start(Hammer,100);
  assert(activeRole()==PieceRole::Rook);
  assert(unpack(checkpoint,true)&&activeRole()==role);
  auto rewrite=[&](int version){
   RunSave s;
   std::memcpy(&s,checkpoint.data(),sizeof s);
   s.version=version;s.bytes=checkpoint.size();s.checksum=digest(checkpoint);
   std::memcpy(checkpoint.data(),&s,sizeof s);
  };
  checkpoint=captureV27();assert(unpack(checkpoint,true)&&activeRole()==role);
  checkpoint.resize(checkpoint.size()-sizeof(BattleDamage));
  rewrite(25);
  assert(unpack(checkpoint,true)&&activeRole()==role);
  checkpoint.back()=roleCount;
  rewrite(25);
  assert(!unpack(checkpoint,true));
  checkpoint.pop_back();
  rewrite(24);
  assert(unpack(checkpoint,true)&&activeRole()==PieceRole::Rook);

  fixture(role);
  auto& u=units[0];u={};u.hp=10;u.x=g.x+.4f;u.z=g.z;
  assert(launchCastle({1,0}));
  moveFighter(.01f,0,0);
  assert(castleChecks==1&&u.hp==(role==PieceRole::Pawn?7:9));
  assert((castleCooldown==0)==(role==PieceRole::Bishop));

  fixture(role);
  vec2 origin(g.x,g.z);
  assert(launchCastle({1,0}));
  for(int j=0;j<60&&(castleTime>0||knightHop.air>0);++j){
   if(std::max(castleTime,knightHop.air)<=.011f){
    u={};u.hp=10;u.x=g.x-.95f;u.z=g.z;
   }
   moveFighter(.01f,role==PieceRole::Knight?1:0,role==PieceRole::Queen?1:0);
  }
  assert(castleTime==0&&g.x>origin.x);
  if(role==PieceRole::Knight)assert(g.z==origin.y&&u.stun>.5f&&knightHop.streak==1);
  if(role==PieceRole::Queen)assert(g.z>origin.y+.2f&&u.vx<0);
 }
 assert(rolePace(PieceRole::Bishop,{1,1})>rolePace(PieceRole::Bishop,{1,0}));
 coopActive=true;onlineSeat=1;
 applyRoomAction(1,7,0,int(PieceRole::Pawn));
 applyRoomAction(1,7,0,roleCount);
 assert(snapshotLocalRook().role==PieceRole::Pawn&&roles[0]==PieceRole::Queen);
 puts("Five roles, checks, landing effects, save migration and guest selection passed.");
}
