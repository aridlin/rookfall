// Exercise fixed-tick sound transitions without opening a playback device.
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

int main(){
 decodeRecordings();
 for(int id=SweepDraw;id<=PowerDownCue;++id){
  float peak=0;
  for(float v:clips[id]){
   assert(std::isfinite(v));
   peak=std::max(peak,std::abs(v));
  }
  if(id>=EvolveCue){
   assert(peak>.4f);
   auto onset=std::find_if(clips[id].begin(),clips[id].end(),[](float v){return std::abs(v)>.04f;});
   assert(onset-clips[id].begin()<cueSamples(12));
  }
  assert(peak>.08f&&peak<.69f&&clips[id].back()==0);
 }
 float audio[]={.5f,-.79f,2.f,-1.f};
 limitMix(audio,2);
 assert(audio[0]==.5f&&audio[1]==-.79f&&audio[2]<1.f&&audio[2]>.8f&&audio[3]==-.5f*audio[2]);

 device=1;audioRunning=true;
 // Duplicate contacts collapse, quiet details yield to a guard, and
 // a full set of voices cannot cut short the spoken intro.
 effectMix.collecting=true;
 for(int id:{CardStick,Landing,ArcContactCue,ShardPickup,DoorLift,HammerDrive})playClip(id,.42f);
 playClip(RookGuardCue,.56f);playClip(RookGuardCue,.82f);
 effectMix.flush();
 int guards=0,total=0;
 soundCues.drain([&](int id,float gain,float){
  ++total;
  if(id==RookGuardCue){++guards;assert(gain==.82f);}
  else assert(gain<.42f);
 });
 assert(guards==1&&total==6);
 beginVoice(KwietekDemandCue,.86f,1);
 for(int i=0;i<32;++i)beginVoice(ShardPickup,.23f,1);
 assert(voices[0].id==KwietekDemandCue);
 for(auto& voice:voices)voice={};
 assert(clipMilliseconds(BombBlastCue)==630);
 start(Hammer,707);
 for(auto& u:units)u={};
 AttackAudio before{};
 auto expect=[&](int expected){
  soundEnemyAttacks(before,court.beat,.1f);
  int count=0;
  soundCues.drain([&](int id,float gain,float){assert(id==expected&&gain>0);++count;});
  assert(count==(expected<0?0:1));
 };
 auto& near=units[0];
 near.x=g.x;near.z=g.z;near.hp=1;near.kind=BellKind;
 near.wind=.4f;
 units[1]=near;units[1].kind=SweeperKind;units[1].x+=2;
 expect(BellLift);
 before.winding[0]=before.winding[1]=true;
 expect(-1);
 near.wind=0; // interrupted
 expect(-1);
 near.burst=.2f;
 expect(BellPeal);
 before.winding[0]=false;
 expect(-1);
 near.kind=1;near.phase=-1;near.wind=.6f;near.burst=0;
 expect(PinLock);
 before.winding[0]=true;near.wind=0;near.burst=.1f;
 expect(PinSnap);
 court.summoned=true;units[kingSlot].phase=-4;court.beat=1;
 before.winding[0]=false;court.strike=.45f;
 expect(-1);
 before.royalStrike=true;court.strike=0;
 expect(HoofLand);
 std::puts("Enemy cues, cancellation, priority, landing timing and stereo peaks passed.");
}
