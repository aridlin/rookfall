#pragma once

// Pages advance while the board is frozen. Browsing the deals never spends
// a turn or requires the player to listen through the entire exchange.
namespace blackDialogue {
enum Mention {None,White,Albino,Identity,Message};
struct Page {const char* top;const char* bottom;float seconds;bool stress=false;Mention mention=None;};
constexpr Page greeting[]={
 {"YOU ROOKS REMIND ME OF THOSE PUPPETS","MY 'OLD FRIEND' USED TO PLAY WITH...",3.9f},
 {"ALL DAY LONG...","",1.55f},
 {"BUT UNLIKE THEM...","YOU'RE ACTUALLY SURVIVING...",2.9f},
 {"SOMEHOW.","TCH... LUCKY...",5.6f,true}
};
constexpr Page business[]={
 {"PLEASURE DOING BUSINESS...","BUT NOT SEEING YOU, ROOKS...",3.25f,true}
};
constexpr Page joke[]={
 {"VERY WELL...","",1.25f},
 {"DON'T LET THE 'ROOK' FALL","FROM GRACE SO SOON...",2.8f},
 {"HAH! GET IT?","IT'S PURE COMEDY!",3.5f,true}
};
constexpr Page lore[]={
 {"YOU'RE STILL HERE?","DANG...",2.2f},
 {"LOOKING FOR SOME HIDDEN LORE","OR SOMETHIN'?",2.7f},
 {". . .","",1.3f},
 {"THEN TELL THAT 'LACK OF COLOUR DEVIL',","WHITE, THAT I SAID 'HI'...",3.85f,false,White},
 {". . .","",1.55f},
 {"N... N-NEVER MIND...","GET LOST!",6.2f,true}
};
constexpr Page albino[]={
 {"HEY...","WANT TO HEAR A USELESS FACT?",2.55f},
 {"I USED TO GO BY 'ALBINO'","BACK IN THE DAY...",3.0f,false,Albino},
 {". . .","",1.35f},
 {"I KNOW. CONFUSING.","AND NO ONE ASKED.",2.4f,true},
 {"WELL, TOO BAD.","YOU KNOW NOW.",2.2f},
 {". . .","",1.5f},
 {"NOW GET LOST!","",0,true}
};
constexpr Page refusal[]={
 {"UHH...","YOU'RE IN MY WAY, ROOK.",2.2f},
 {"I DON'T MAKE DEALS WITH AMATEURS.","I'M A PROFESSIONAL.",3.1f},
 {"I KNOW THE REAL VALUE OF TIME.","SO YOU BETTER NOT WASTE MINE.",3.25f,true},
 {"PROVE YOURSELF FIRST.","TAKE CARE OF THIS FLOOR'S BOSS.",3.5f},
 {"THEN MAYBE... JUST MAYBE...","WE'LL MEET AGAIN.",2.9f},
 {"NOW GET LOST.","",0,true}
};
constexpr Page identity[]={
 {"LET'S SAY YOU'D RATHER HAVE ME","ON YOUR SIDE THAN THEIRS.",3.35f},
 {"I OFFER DEALS. YOU PAY FOR THEM.","THAT'S ALL YOU NEED TO KNOW.",3.35f},
 {"AND A WORD OF ADVICE...","MIND YOUR OWN DAMN BUSINESS, ROOK.",3.8f,true},
 {". . .","",1.25f},
 {"AROUND HERE I GO BY BLACK.","CALL ME WHATEVER YOU WANT.",3.1f,false,Identity},
 {"JUST DON'T FUCK ME OVER.","I NEED THE CASH FOR SOMETHING.",3.25f},
 {"GOT WHAT YOU WANTED? GOOD.","NOW GET LOST.",2.7f,true}
};
constexpr Page reply[]={
 {"YOU ACTUALLY TOLD HER?","",2.0f},
 {". . .","",1.4f},
 {"THE CAMERA IN THE OBSERVATION CELL.","LEAVE IT RUNNING THIS TIME.",3.8f,false,Message}
};
struct Exchange {
 const Page* branch=nullptr;
 size_t position=0,length=0;
 bool locked=false;
 Page welcome{};
 template<size_t N> void say(const Page (&pages)[N]){
  branch=pages;length=N;position=0;elapsed=0;
 }

 size_t line=0,aside=0;
 bool toldJoke=false,closing=false;
 float elapsed=0;
 const Page& page()const{
  if(closing)return business[0];
  if(branch)return branch[position];
  if(aside)return joke[aside-1];
  if(!line&&welcome.top)return welcome;
  if(line<std::size(greeting))return greeting[line];
  const size_t n=line-std::size(greeting);
  if(n<std::size(lore))return lore[n];
  return albino[n-std::size(lore)];
 }
 void browse(){
  if(!toldJoke){aside=1;toldJoke=true;elapsed=0;}
 }
 void sign(){closing=true;elapsed=0;}
 bool more()const{return page().seconds>0;}
 void advance(){
  elapsed=0;
  if(!more()||closing)return;
  if(branch){if(++position==length){branch=nullptr;position=0;if(locked)say(refusal);}return;}
  if(aside){if(++aside>std::size(joke))aside=0;}
  else if(!line&&welcome.top)line=std::size(greeting);
  else ++line;
 }
 bool tick(float dt){
  if(!more())return false;
  elapsed+=dt;
  if(elapsed<page().seconds)return false;
  advance();return true;
 }
};
static Exchange exchange;
}
