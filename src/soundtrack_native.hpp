#pragma once
#include <atomic>
#define MINIMP3_ONLY_MP3
#define MINIMP3_FLOAT_OUTPUT
#define MINIMP3_IMPLEMENTATION
#include "../third_party/minimp3.h"
#undef MINIMP3_IMPLEMENTATION

struct MusicBytes {const unsigned char* data;int size;};
static MusicBytes musicBytes(int track);
// The buffer's address stays stable for the lifetime of the audio callback.
static std::vector<unsigned char> privateLineMusic;
static bool lineMusicAvailable(){return !privateLineMusic.empty();}
static std::vector<unsigned char> readLineMusic(const std::filesystem::path& path){
 std::ifstream input(path,std::ios::binary|std::ios::ate);
 auto length=input.tellg();
 if(length<=0||length>lineMusicLimit)return {};
 std::vector<unsigned char> data(static_cast<size_t>(length));
 input.seekg(0);
 if(!input.read(reinterpret_cast<char*>(data.data()),data.size()))return {};
 mp3dec_t decoder{};mp3dec_init(&decoder);
 mp3dec_frame_info_t info{};
 float samples[MINIMP3_MAX_SAMPLES_PER_FRAME];
 if(mp3dec_decode_frame(&decoder,data.data(),int(data.size()),samples,&info)<=0)return {};
 return data;
}
static void loadLineMusic(const std::filesystem::path& path){
 if(!lineMusicAvailable())privateLineMusic=readLineMusic(path);
}
static MusicBytes lineMusicBytes(){return {privateLineMusic.data(),int(privateLineMusic.size())};}

// Only the callback owns the decoder and its current position. The main thread
// publishes one word with the selection and whether the transport is playing.
static std::atomic<int> musicRequest{0};
static bool soundtrackPlaying(){return musicRequest.load(std::memory_order_relaxed)>0;}

class MusicStream {
 struct Frame{float left=0,right=0;};
 mp3dec_t decoder{};
 MusicBytes source{};
 int track=0,offset=0,count=0,index=0,sourceRate=audioSampleRate,channels=2;
 bool playing=false;
 unsigned fade=0;
 float fraction=0;
 Frame current{},next{};
 float decoded[MINIMP3_MAX_SAMPLES_PER_FRAME]{};

 Frame pull(){
  if(!source.data)return {};
  for(int tries=0;index>=count&&tries<5;tries++){
   if(offset>=source.size){mp3dec_init(&decoder);offset=0;}
   mp3dec_frame_info_t info{};
   int frames=mp3dec_decode_frame(&decoder,source.data+offset,source.size-offset,decoded,&info);
   offset+=info.frame_bytes;
   if(info.frame_bytes<=0)offset=source.size;
   if(frames>0&&(info.channels==1||info.channels==2)&&info.hz>0){count=frames;index=0;channels=info.channels;sourceRate=info.hz;}
  }
  if(index>=count)return {};
  int at=channels*index++;
  return {decoded[at],decoded[at+channels-1]};
 }

public:
 void mix(float* out,int frames,int rate){
  int wanted=musicRequest.load(std::memory_order_relaxed);
  if(wanted<=0){playing=false;if(!wanted)track=0;return;}
  if(wanted!=track){
   track=wanted;source=musicBytes(track);
   mp3dec_init(&decoder);offset=count=index=0;
   fraction=0;current=pull();next=pull();
   playing=false;
  }
  if(!source.data)return;
  if(!playing){playing=true;fade=0;}
  const float step=float(sourceRate)/rate;
  for(int i=0;i<frames;i++){
   float gain=soundtrackGain*float(std::min(fade,256u))/256.f;
   if(fade<256)++fade;
   out[2*i]+=(current.left+(next.left-current.left)*fraction)*gain;
   out[2*i+1]+=(current.right+(next.right-current.right)*fraction)*gain;
   fraction+=step;
   while(fraction>=1.f){current=next;next=pull();fraction-=1.f;}
  }
 }
};
static MusicStream musicStream;
