#pragma once

// The checkpoint contains the board, build, RNG and pickups. Keep transient
// motion and door queues in RAM as well so a rewind doesn't empty the room.
namespace borrowedTime {
struct Frame {
 Bytes state;
 std::vector<EnemyDoor> doors;
 unsigned waves;
 PieceMove skill;
 KnightHop hop;
 HammerWave wave;
 CastleChain chain;
 vec2 velocity,direction,travel;
 float dash;
 bool check;
 Treasure chest;
};
static std::array<Frame,50> history;
static int next=0,count=0,steps=0;
static unsigned generation=0;
static float flash=0;
static void reset(){
 next=count=steps=0;generation=dungeon.generation;flash=0;
}
static bool armed(){
 return !coopActive&&!debt.active&&whiteDeal==WhiteDeal::BorrowedTime&&!night.spent&&court.maxHP()>1;
}
static void sample(float dt){
 if(generation!=dungeon.generation)reset();
 flash=std::max(0.f,flash-dt);
 if(!armed()||g.mode!=1||g.hp<=0||steps++%6!=0)return;
 history[next]={captureRun(),enemyDoors,postedWaves,pieceMove,knightHop,hammerWave,castleChain,walkVelocity,
                castleDirection,travelDirection,castleTime,castleCanCheck,treasure};
 count=std::min(count+1,int(history.size()));
 next=(next+1)%history.size();
}
static bool rescue(){
 if(!armed()||g.mode!=3||!count||generation!=dungeon.generation)return false;
 const auto& frame=history[count==int(history.size())?next:0];
 const auto earned=runUnlocks;
 const auto hits=court.hits;
 // A choice made in the erased seconds can exceed the restored level.
 // Close this segment at its real level before stepping the clock back.
 if(balance::active){balance::flush("partial");balance::previousLevel=-1;}
 if(!unpack(frame.state,true))return false;
 runUnlocks=earned;
 court.hits=hits; // Being saved from a lethal hit still counts as a hit.
 enemyDoors=frame.doors;postedWaves=frame.waves;
 pieceMove=frame.skill;knightHop=frame.hop;hammerWave=frame.wave;castleChain=frame.chain;
 walkVelocity=frame.velocity;castleDirection=frame.direction;travelDirection=frame.travel;
 castleTime=frame.dash;castleCanCheck=frame.check;treasure=frame.chest;
 ++night.paid;night.spent=1;
 g.hp=std::min(float(court.maxHP()),g.hp);g.inv=1.5f;
 reset();flash=1.6f;
 emitBurst(BurstKind::Royal,g.x,.47f,g.z);
 return true;
}
}
