#pragma once

// A sealed floor outside the campaign. One clock drives the image and the
// existing music mix. Progression and the real boss remain untouched.
namespace blackSun {
struct Beat {
 const char* who;
 const char* first;
 const char* second;
 float seconds;
};
constexpr Beat lines[]={
 {"","HELL-O","",1.58f},
 {"AURELIA","CONGRATULATIONS ON BEATING","THE GAME, HUMAN :)",3.45f},
 {"PLAYER","WHO... ARE YOU...??","WAIT... THERE'S BEEN AN UPDATE?",3.95f},
 {"AURELIA","WHO AM I?  . . .","",2.0f},
 {"AURELIA","LET'S SAY THAT I'M A DAMSEL IN DISTRESS","THAT COULD REALLY USE SOME HELP RIGHT NOW...",5.4f},
 {"AURELIA","SO... TELL ME, SOVA...","...ARE YOU READY TO-",3.45f},
 {"SOVA","FIRST OF ALL, HOW THE FUCK","DO YOU KNOW MY NAME?",3.35f},
 {"AURELIA",". . .","MY APOLOGIES... I FORGOT.",3.35f},
 {"AURELIA","WE DIDN'T GET TO MEET EACH OTHER YET.","",3.3f},
 {"AURELIA","CALL ME 'AURELIA'.","'RELIA' OR 'AURA' FOR SHORT :)",3.95f},
 {"SOVA",". . .  THAT STILL DOESN'T ANSWER MY-","",2.8f},
 {"AURELIA","LOOKS LIKE I'M GONNA BE YOUR ASSISTANT","FOR A WHILE. DESTINY'S ORDERS :)",4.7f},
 {"AURELIA","CODE PHRASE","'THE BLACK SUN ERA'",3.45f},
};
constexpr int count=int(sizeof(lines)/sizeof(Beat));
constexpr float walk=6.9f;
static int page;
static float age;
static bool eligible(bool sandbox,bool coop,bool incident,bool won,int floor,int last){
 return !sandbox&&!coop&&!incident&&won&&floor==last;
}
static void begin(bool preview){
 storyLaunch=false;storyPreview=preview;blackSunActive=true;
 page=-1;age=0;storyGain=1.f;clearInput();buttons.clear();
 renderRequested=true;
 if(preview)refreshSoundtrack();
}
static void reset(){
 blackSunActive=storyPreview=storyLaunch=false;
 clearInput();buttons.clear();renderRequested=true;
 refreshSoundtrack();storyGain=1.f;
}
static void advance(bool skip){
 if(storyLaunch)return;
 if(skip&&storyPreview){reset();return;}
 if(skip||page==count-1){storyLaunch=true;return;}
 if(page<0||age<.28f)return;
 page++;age=0;
}
static void tick(float dt){
 renderRequested=true;
 if(storyLaunch)return;
 age+=dt;
 if(page<0){
  const float u=std::clamp((age-.5f)/(walk-1.6f),0.f,1.f);
  storyGain=1-u*u*(3.f-2.f*u);
  if(age>=walk){age=0;page=0;}
 }else if(age>=lines[page].seconds)advance(false);
}
} // namespace blackSun
