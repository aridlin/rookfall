// Link build/soundtrack.S and the same libraries as verify-enemy-audio.cpp.
// Run from the repository root to use the browser fallback as an imported MP3.
#define ROOK_BENCH_MUSIC
#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

static void checkLoop(){
 constexpr int frames=1000;
 using Block=std::array<float,frames*2>;
 auto renderBlock=[](){
  Block samples{};
  musicStream.mix(samples.data(),frames,audioSampleRate);
  for(float x:samples)assert(std::isfinite(x));
  return samples;
 };
 requestMusic(lineTrack,true);
 renderBlock();
 const Block continuous=renderBlock();
 musicStream.reset();
 renderBlock();
 requestMusic(lineTrack,false);
 const Block silence{};
 assert(renderBlock()==silence);
 requestMusic(lineTrack,true);
 const Block resumed=renderBlock();
 // The first 256 stereo frames fade back in after a pause.
 assert(std::equal(resumed.begin()+512,resumed.end(),continuous.begin()+512));

 // Ascent runs for 76.8 s. Exercise the end of the stream and the next bar.
 for(int second=0;second<80;second++){
  double energy=0;
  for(int n=0;n<audioSampleRate/frames;n++)
   for(float x:renderBlock())energy+=double(x)*x;
  if(second==1||second>=77)assert(energy>.01);
 }
}

int main(){
 assert(!lineMusicBytes().data);
 checkLoop();
 loadLineMusic("public/music-line.mp3");
 assert(lineMusicBytes().data&&musicBytes(lineTrack).data==lineMusicBytes().data);
 checkLoop();
 puts("Bundled Adventure Line and MP3 override passed pause, resume and loop checks.");
}
