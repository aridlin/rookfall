#define ROOK_BENCH_MUSIC
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

int main(){
 start(Hammer,117);sound=true;soundtrack=3;screen=Screen::Play;
 requestMusic(soundtrack,true);
 auto mix=[](){return ScoreMix::unpack(scoreControl.load());};
 auto block=[](){
  std::array<float,1600> data{};
  musicStream.mix(data.data(),800,48000);
  double energy=0;
  for(float v:data){assert(std::isfinite(v));energy+=v*v;}
  return energy;
 };
 route=Route::Archive;
 updateScore(.06f);assert(mix().cutoff==4700&&mix().gain==78);
 route=Route::Foundry;
 updateScore(.06f);assert(mix().cutoff==8800);
 for(int i=0;i<8;i++){units[i].hp=1;units[i].x=g.x;units[i].z=g.z;}
 double energy=0;
 for(int i=0;i<120;i++){updateScore(1.f/60);energy+=block();}
 assert(energy>1&&mix().gain>=99&&mix().cutoff>18500);
 for(auto& u:units)u.hp=0;
 updateScore(.1f);assert(mix().gain>95);
 screen=Screen::WhiteOffer;freezeMusic=true;
 for(int i=0;i<40;i++){screenAge=i/60.f;updateScore(.016f);block();}
 assert(mix().speed<35&&mix().gain<2);
 screenAge=.7f;updateScore(.016f);
 assert(!freezeMusic&&!soundtrackPlaying()&&block()==0);
 screen=Screen::Play;refreshSoundtrack();updateScore(.06f);
 assert(soundtrackPlaying()&&mix().speed==100);
 lineMusicActive=true;updateScore(.05f);assert(mix().pack()==ScoreMix{}.pack());
 puts("District tone, combat attack/release, White slowdown, silence, resume and Line bypass passed.");
}
