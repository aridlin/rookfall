#pragma once
struct SoundtrackChoice {
 const char* label;
 const char* title;
 const char* file;
};
static constexpr SoundtrackChoice soundtracks[]={
 {"OFF","OFF",""},
 {"LO-FI","LO-FI / LOFI HIP HOP LOOP","music-lofi.mp3"},
 {"THE RUSH","ACTION / THE RUSH","music-rush.mp3"},
 {"BREAKCORE","BREAKCORE / FIREFLIES","music-breakcore.mp3"},
 {"JAZZ","JAZZ / JAZZ N' BRASS","music-jazz.mp3"},
};
static constexpr int soundtrackCount=sizeof soundtracks/sizeof soundtracks[0];
static constexpr int defaultSoundtrack=3;
static constexpr int lineTrack=soundtrackCount;
static constexpr char lineMusicFile[]="adventurelinemusic.mp3";
static constexpr int lineMusicLimit=12*1024*1024;
static constexpr float soundtrackGain=.52f;
static int loadSoundtrack(int value){
 return value>=0&&value<soundtrackCount?value:defaultSoundtrack;
}
