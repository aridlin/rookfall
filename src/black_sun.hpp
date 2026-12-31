#pragma once

// A fork after the final solo boss. The player can take the regular exit,
// walk into the darkness, or turn back until the conversation begins.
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
static int page;
static float age;
static bool filled,dragging;
static vec2 touchDrive{},origin{};
static void passageBegin();
static float passageStep(float,vec2);
static void passagePaint();
static void passageEnd();
static bool normalExit();
static bool eligible(bool sandbox,bool coop,bool incident,bool won,int floor,int last){
 return !sandbox&&!coop&&!incident&&won&&floor==last;
}
static void begin(bool preview){
 storyLaunch=false;storyPreview=preview;blackSunActive=true;
 page=-1;age=0;filled=dragging=false;touchDrive={};storyGain=1.f;clearInput();buttons.clear();
 passageBegin();renderRequested=true;
 if(preview)refreshSoundtrack();
}
static void reset(){
 passageEnd();touchDrive={};dragging=false;
 blackSunActive=storyPreview=storyLaunch=false;
 clearInput();buttons.clear();renderRequested=true;
 refreshSoundtrack();storyGain=1.f;
}
static bool reply(){return page>=0&&(lines[page].who[0]=='S'||lines[page].who[0]=='P');}
static std::string words(){
 auto b=lines[page];
 return std::string(b.first)+(*b.second?" ":"")+b.second;
}
static float weight(char c){
 return c=='.'||c=='?'||c=='!'?3.7f:c==','||c=='-'?2.3f:c==' '?.55f:1.f;
}
static float speakFor(const std::string& line){
 float units=0;for(char c:line)units+=weight(c);
 return std::min(.73f*lines[page].seconds,units*.057f);
}
static size_t shown(const std::string& line){
 if(filled||storyLaunch)return line.size();
 float units=0;for(char c:line)units+=weight(c);
 float time=age*units/speakFor(line);
 size_t n=0;
 while(n<line.size()&&time>0)time-=weight(line[n++]);
 return n;
}
static void advance(bool skip){
 if(storyLaunch)return;
 if(skip){reset();return;}
 if(page<0||age<.13f)return;
 auto text=words();
 if(shown(text)<text.size()){filled=true;return;}
 if(page==count-1){storyLaunch=true;return;}
 ++page;age=0;filled=false;
}
static void pointerInput(int phase,vec2 p){
 if(phase>3)return;
 if(phase==0){dragging=true;origin=p;touchDrive={};}
 if(phase==1&&dragging&&page<0){
  const vec2 d=p-origin;
  touchDrive=glm::length(d)>2.f?d/std::max(19.f,glm::length(d)):vec2(0);
 }
 if(phase>=2){
  if(phase==2&&dragging&&page>=0)advance(false);
  dragging=false;touchDrive={};
 }
}
static void tick(float dt){
 renderRequested=true;
 if(storyLaunch)return;
 age+=dt;
 if(page<0){
  const float u=std::clamp(passageStep(dt,playMovement()+touchDrive),0.f,1.f);
  if(normalExit()){reset();return;}
  storyGain=1-u*u*(3.f-2.f*u);
  if(u>=1){page=0;age=0;dragging=false;touchDrive={};clearInput();}
 }else if(age>=lines[page].seconds)advance(false);
}
} // namespace blackSun
