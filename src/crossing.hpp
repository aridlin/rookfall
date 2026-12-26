#pragma once

// The code belongs to a single profile. Don't rewrite an existing run, change
// its adventurer or charge brass when it is redeemed from the front end.
enum { codeFirst=10,codeDelete=codeFirst+26,codeRedeem,codeBack,codeSelect,codeSkin };
static std::string codeEntry;
static const char* codeNotice=nullptr;
static void codeFocus(int id){
 focused=id;
 buttons.clear();hovered=pointerPress=keyPress=-1;renderRequested=true;
}
static void codeAction(int id){
 renderRequested=true;
 if(!codeOpen){
  if(id!=shopCodeButton)return;
  codeOpen=true;codeEntry.clear();codeNotice=nullptr;
  codeFocus(crossingOwned()?codeSelect:codeFirst);
  return;
 }
 if(id==codeBack){
  codeOpen=false;
  codeFocus(shopCodeButton);
  return;
 }
 if(crossingOwned()){
  if(id==codeSelect){chosenRole=PieceRole::Fishguy;show(Screen::Title,1);}
  if(id==codeSkin){skinCategory=kikoCategory;skinPreview=4;show(Screen::Skins,4);}
  return;
 }
 if(id==codeDelete){
  if(!codeEntry.empty())codeEntry.pop_back();
  codeNotice=nullptr;
 }else if(id>=codeFirst&&id<codeDelete){
  if(codeNotice&&codeEntry.size()==5)codeEntry.clear();
  if(codeEntry.size()<5)codeEntry+=char('A'+id-codeFirst);
  codeNotice=nullptr;
  if(codeEntry.size()==5)focused=codeRedeem;
 }else if(id==codeRedeem){
  if(codeEntry!="SPOON"){codeNotice="INVALID CODE";return;}
  Profile next=profile;
  next.feats|=crossingBit;
  next.stock|=1<<KikoStock;
  if(next.stock==(1<<StockCount)-1)next.awards|=1u<<FullWorkshop;
  if(next.rosterAtStart)next.rosterAtStart|=pieceBit(PieceRole::Fishguy);
  if(!storeProfile(next,savedRun)){codeNotice="SAVE FAILED / TRY AGAIN";return;}
  selectKiko(4);
  savePrefs();
  codeFocus(codeSelect);
  if(sound)playClip(DraftLockCue,.52f);
 }
}
static bool codeKey(char letter,bool down,bool repeat){
 if(!codeOpen||screen!=Screen::Workshop||crossingOwned())return false;
 if(letter>='a'&&letter<='z')letter=char(letter-'a'+'A');
 int id=letter>='A'&&letter<='Z'?codeFirst+letter-'A':letter=='\b'?codeDelete:-1;
 if(id<0)return false; // Enter, arrows, Escape and Tab use normal menu navigation.
 if(down&&!repeat){
  hovered=pointerPress=keyPress=-1;
  codeAction(id);focused=codeRedeem;
 }
 return true;
}
