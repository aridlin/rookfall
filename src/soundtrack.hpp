#pragma once
#include "barka_music.hpp"
struct SoundtrackChoice {
 const char* label;
 const char* title;
 const char* file;
};
static constexpr SoundtrackChoice soundtracks[]={
 {"OFF","OFF",""},
 {"LO-FI","LO-FI / LOFI HIP HOP LOOP","music-lofi.ogg"},
 {"THE RUSH","ACTION / THE RUSH","music-rush.ogg"},
 {"BREAKCORE","BREAKCORE / FIREFLIES","music-breakcore.ogg"},
 {"JAZZ","JAZZ / JAZZ N' BRASS","music-jazz.ogg"},
};
static constexpr int soundtrackCount=sizeof soundtracks/sizeof soundtracks[0];
static constexpr int defaultSoundtrack=3;
static constexpr int lineTrack=soundtrackCount,shopTrack=lineTrack+1,kwietekTrack=shopTrack+1,brassPartyTrack=kwietekTrack+1,danceTrack=brassPartyTrack+1;
static constexpr char danceMusicFile[]="music-dance.ogg";
static constexpr char shopMusicFile[]="music-shop.ogg";
static constexpr char kwietekMusicFile[]="music-kwietek.ogg";
static constexpr float shopMusicGain=.39f;
static constexpr char lineMusicFile[]="adventurelinemusic.mp3";
static constexpr int lineMusicLimit=12*1024*1024;
static constexpr float soundtrackGain=.52f;
static float trackGain(int track){return track==shopTrack?shopMusicGain:track==kwietekTrack?.44f:soundtrackGain;}
static int loadSoundtrack(int value){
 return value>=0&&value<soundtrackCount?value:defaultSoundtrack;
}
