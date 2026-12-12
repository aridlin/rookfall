#pragma once
#include <atomic>
#include <opusfile.h>
#define MINIMP3_ONLY_MP3
#define MINIMP3_FLOAT_OUTPUT
#define MINIMP3_IMPLEMENTATION
#include "../third_party/minimp3.h"
#undef MINIMP3_IMPLEMENTATION

struct MusicBytes {const unsigned char* data;int size;};
static MusicBytes musicBytes(int track);
// The buffer's address stays stable for the lifetime of the audio callback.
static std::vector<unsigned char> privateLineMusic;
static std::atomic<bool> privateLineReady{false};
static bool lineMusicAvailable(){return true;}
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
 if(privateLineMusic.empty()){
  privateLineMusic=readLineMusic(path);
  if(!privateLineMusic.empty())privateLineReady.store(true,std::memory_order_release);
 }
}
static MusicBytes lineMusicBytes(){
 if(!privateLineReady.load(std::memory_order_acquire))return {};
 return {privateLineMusic.data(),int(privateLineMusic.size())};
}

// Only the callback owns the decoder and its current position. The main thread
// publishes one word with the selection and whether the transport is playing.
static std::atomic<int> musicRequest{0};
static std::atomic<unsigned> musicPartySerial{0};
static std::atomic<unsigned> musicKwietekSerial{0};
static void requestMusic(int track,bool playing){
 if(track==brassPartyTrack)musicPartySerial.store(brassPartySerial,std::memory_order_relaxed);
 if(track==kwietekTrack)musicKwietekSerial.store(kwietekMusicSerial,std::memory_order_relaxed);
 musicRequest.store(playing?track:-track,std::memory_order_release);
}
static bool soundtrackPlaying(){return musicRequest.load(std::memory_order_relaxed)>0;}

class MusicVoice {
 struct Frame{float left=0,right=0;};
 mp3dec_t decoder{};
 OggOpusFile* opus=nullptr;
 MusicBytes source{},loaded{};
 int track=0,offset=0,count=0,index=0,sourceRate=audioSampleRate,channels=2;
 bool playing=false;
 unsigned fade=0;
 float fraction=0,scoreGain=1,scoreSpeed=1,filteredL=0,filteredR=0;
 Frame current{},next{};
 float decoded[MINIMP3_MAX_SAMPLES_PER_FRAME]{};

 Frame pull(){
  if(!source.data)return {};
  for(int tries=0;index>=count&&tries<5;tries++){
   if(opus){
    count=op_read_float_stereo(opus,decoded,MINIMP3_MAX_SAMPLES_PER_FRAME);
    index=0;
    if(count<=0&&(count<0||op_pcm_seek(opus,0)!=0)){count=0;break;}
    continue;
   }
   if(offset>=source.size){
    if(track==brassPartyTrack)return {};
    mp3dec_init(&decoder);offset=0;
   }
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
 ~MusicVoice(){reset();}
 void pause(){playing=false;}
 void reset(){
  if(opus){op_free(opus);opus=nullptr;}
  source=loaded={};track=0;playing=false;filteredL=filteredR=0;scoreGain=scoreSpeed=1;
 }
 void mix(float* out,int frames,int rate,int wanted){
  const auto bytes=musicBytes(wanted);
  if(wanted!=track||bytes.data!=loaded.data||bytes.size!=loaded.size){
   reset();
   track=wanted;source=loaded=bytes;
   offset=count=index=0;
   // Bundled music is Opus. A personal Adventure Line override stays MP3.
   const bool personal=track==lineTrack&&source.data&&source.data==lineMusicBytes().data;
   if(!personal&&track!=brassPartyTrack){
    if(source.data&&source.size>0)opus=op_open_memory(source.data,source.size,nullptr);
    if(opus){channels=2;sourceRate=48000;}
    else source={};
   }else mp3dec_init(&decoder);
   fraction=0;current=pull();next=pull();
  }
  if(!source.data)return;
  if(!playing){playing=true;fade=0;}
  const float step=float(sourceRate)/rate;
  const float volume=trackGain(track)*channelGain(MusicVolume);
  const bool adaptive=track>0&&track<lineTrack;
  const auto mix=adaptive?ScoreMix::unpack(scoreControl.load(std::memory_order_relaxed)):ScoreMix{};
  const float pole=expf(-6.2831853f*mix.cutoff/rate);
  const float ease=1-expf(-30.f/rate);
  for(int i=0;i<frames;i++){
   float gain=volume*float(std::min(fade,256u))/256.f;
   if(fade<256)++fade;
   float left=current.left+(next.left-current.left)*fraction;
   float right=current.right+(next.right-current.right)*fraction;
   if(adaptive){
    scoreGain+=(.01f*mix.gain-scoreGain)*ease;
    scoreSpeed+=(.01f*mix.speed-scoreSpeed)*ease;
    gain*=scoreGain;
    left=filteredL=left+pole*(filteredL-left);
    right=filteredR=right+pole*(filteredR-right);
   }
   out[2*i]+=left*gain;
   out[2*i+1]+=right*gain;
   fraction+=step*scoreSpeed;
   while(fraction>=1.f){current=next;next=pull();fraction-=1.f;}
  }
 }
};
// Keep decoded lookahead and the resampler cursor with each source. Switching
// or pausing never consumes samples from the inactive voice.
class MusicStream {
 MusicVoice regular,line,shop,party,kwietek,dance;
 unsigned partySerial=0,kwietekSerial=0;
public:
 void reset(){regular.reset();line.reset();shop.reset();party.reset();kwietek.reset();dance.reset();}
 void replaceLine(){line.reset();}
 void mix(float* out,int frames,int rate){
  const int wanted=musicRequest.load(std::memory_order_acquire);
  if(wanted!=lineTrack)line.pause();
  if(wanted!=shopTrack)shop.pause();
  if(wanted!=brassPartyTrack)party.pause();
  if(wanted!=kwietekTrack)kwietek.pause();
  if(wanted!=danceTrack)dance.pause();
  if(wanted<=0||wanted>=lineTrack)regular.pause();
  if(wanted==danceTrack)dance.mix(out,frames,rate,wanted);
  else if(wanted==brassPartyTrack){
   const auto serial=musicPartySerial.load(std::memory_order_relaxed);
   if(serial!=partySerial){party.reset();partySerial=serial;}
   party.mix(out,frames,rate,wanted);
  }else if(wanted==kwietekTrack){
   const auto serial=musicKwietekSerial.load(std::memory_order_relaxed);
   if(serial!=kwietekSerial){kwietek.reset();kwietekSerial=serial;}
   kwietek.mix(out,frames,rate,wanted);
  }else if(wanted==lineTrack)line.mix(out,frames,rate,wanted);
  else if(wanted==shopTrack)shop.mix(out,frames,rate,wanted);
  else if(wanted>0)regular.mix(out,frames,rate,wanted);
 }
};
static MusicStream musicStream;

// The game thread publishes cues and the audio callback owns the voices.
class CueQueue {
 struct Cue{int id;float gain,pitch;};
 static constexpr unsigned capacity=32;
 Cue cues[capacity];
 std::atomic<unsigned> offered{0},consumed{0};
public:
 bool push(int id,float gain){
  unsigned w=offered.load(std::memory_order_relaxed);
  if(w-consumed.load(std::memory_order_acquire)>=capacity)return false;
  cues[w%capacity]={id,gain,cuePitch(id)};
  offered.store(w+1,std::memory_order_release);
  return true;
 }
 template<class Play> void drain(Play play){
  unsigned r=consumed.load(std::memory_order_relaxed);
  unsigned w=offered.load(std::memory_order_acquire);
  while(r!=w){const auto& cue=cues[r++%capacity];play(cue.id,cue.gain,cue.pitch);}
  consumed.store(r,std::memory_order_release);
 }
 // Reset only after the device has stopped invoking its callback.
 void clear(){
  offered.store(0,std::memory_order_relaxed);
  consumed.store(0,std::memory_order_relaxed);
 }
};
static CueQueue soundCues;
struct CueVoice {int id=-1;float position=0,gain=1,pitch=1;};
// Prefer an idle lane. A shower of minor impacts must not truncate
// speech, a blocked hit, or an approaching attack.
static CueVoice voices[12];
static void beginVoice(int id,float gain,float pitch){
 CueVoice* slot=nullptr;
 for(auto& voice:voices){
  if(voice.id<0){slot=&voice;break;}
  if(!slot||cuePriority(voice.id)<cuePriority(slot->id)||
     (cuePriority(voice.id)==cuePriority(slot->id)&&voice.position>slot->position))slot=&voice;
 }
 if(slot->id<0||cuePriority(slot->id)<=cuePriority(id))*slot={id,0,gain,pitch};
}
static void mixCue(CueVoice& voice,float* stereo,int frames,float rate,float effects){
 if(voice.id<0)return;
 const auto& clip=clips[voice.id];
 const float step=rate*voice.pitch,gain=voice.gain*effects;
 for(int i=0;i<frames;++i){
  const size_t at=size_t(voice.position);
  if(at>=clip.size()){voice.id=-1;break;}
  const float base=clip[at],next=clip[std::min(at+1,clip.size()-1)];
  const float sample=(base+(next-base)*(voice.position-at))*gain;
  stereo[2*i]+=sample;stereo[2*i+1]+=sample;
  voice.position+=step;
 }
}

// Several hits, the music and a warning can peak on the same sample.
// Link both channels to keep the stereo image stable above the knee.
static void limitMix(float* stereo,int frames){
 for(int i=0;i<frames;++i){
  float& l=stereo[2*i];
  float& r=stereo[2*i+1];
  const float peak=std::max(std::abs(l),std::abs(r));
  if(peak<=.8f)continue;
  const float excess=peak-.8f;
  const float gain=(.8f+excess/(1.f+5.f*excess))/peak;
  l*=gain;r*=gain;
 }
}

static void mixGameAudio(float* out,int frames,int rate){
 musicStream.mix(out,frames,rate);
 const float effects=channelGain(EffectsVolume);
 static float duck=1;
 static int hold=0;
 soundCues.drain([&](int id,float gain,float pitch){
  if(effects>0&&duckMusicFor(id,gain))hold=rate/10;
  beginVoice(id,gain,pitch);
 });
 if(hold||duck<1){
  const float attack=1.f/(rate*.008f),release=1.f/(rate*.062f);
  for(int i=0;i<frames;++i){
   if(hold>0){duck+=(.74f-duck)*attack;--hold;}
   else duck+=(1.f-duck)*release;
   if(duck>.9999f)duck=1;
   out[2*i]*=duck;out[2*i+1]*=duck;
  }
 }
 for(auto& voice:voices)mixCue(voice,out,frames,float(audioSampleRate)/rate,effects);
 limitMix(out,frames);
}
