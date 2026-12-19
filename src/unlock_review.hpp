#pragma once

// Queue the actual cosmetics, including multiple items earned by one award.
enum UnlockExtra { AscensionUnlock=skinCategoryCount, SandboxUnlock, PieceUnlock, HeirloomUnlock };
struct UnlockCard {const char* name;int category,style;bool rare;};
static std::vector<UnlockCard> unlockCards;
static size_t unlockCard=0;
static float unlockCardAge=0.f;
static bool unlockReviewStarted=false,unlockReviewPreview=false;
static constexpr float defeatUnlockDelay=.40f,unlockBurstTime=.12f;

static bool rareUnlock(int award){
 return award==weaponAward(RoyalGavel)||award==weaponAward(BlindSide)||award==weaponAward(PartingGift)||
        award==weaponAward(Trawl)||award==weaponAward(ThreeDeep)||award==weaponAward(CutPower)||
        award==weaponAward(QuietPlease)||award==FinalCrown||award==NinthCrown||award==TenthCrown||award==BlackStandard||
        award==Unbroken||award==LoneBastion||award==EndlessWatch;
}
static void buildUnlockReview(uint32_t earned,uint32_t ascension,uint32_t feats=0){
 unlockCards.clear();
 unlockCard=0;
 unlockCardAge=0;
 unlockReviewStarted=false;
 const auto collect=[&](const auto& styles,int category){
  for(int style=0;style<int(std::size(styles));++style){
   const auto& item=styles[style];
   if(item.name&&item.award>=0&&hasAward(earned,feats,item.award))
    unlockCards.push_back({item.name,category,style,rareUnlock(item.award)});
  }
 };
 collect(rookStyles,0);
 for(int weapon=0;weapon<weaponKinds;++weapon)collect(weaponStyles[weapon],weapon+1);
 collect(kikoStyles,kikoCategory);
 collect(themes,themeCategory);
 if(ascension)unlockCards.push_back({nullptr,AscensionUnlock,int(ascension),false});
 if(earned&(1u<<BlackStandard))unlockCards.push_back({"SANDBOX",SandboxUnlock,0,true});
}
static void prepareUnlockReview(){
 unlockReviewPreview=false;
 if(coopActive||sandboxRun)buildUnlockReview(0,0);
 else{
  buildUnlockReview(runUnlocks.awards&profile.awards,runUnlocks.ascension,runUnlocks.feats&profile.feats);
  if(!profile.rosterAtStart)return;
  if(profile.rosterAtStart&newCrown)
   unlockCards.insert(unlockCards.begin(),{heirloomFor(roles[0]).name,HeirloomUnlock,int(roles[0]),true});
  unsigned earned=pieceMask(profile)&~profile.rosterAtStart;
  for(int i=roleCount-1;i>0;--i)if(earned&(1u<<i))
   unlockCards.insert(unlockCards.begin(),{roleInfo[i].name,PieceUnlock,i,true});
 }
}
static void beginRun();
static void previewUnlockReview(bool victory){
 sandboxRun=true;
 sandboxInvincible=false;
 beginRun();
 show(victory?Screen::Victory:Screen::Over);
 buildUnlockReview(victory?(1u<<FirstMint)|(1u<<FinalCrown):1u<<FirstMint,victory?1u:0u);
 unlockReviewPreview=true;
 screenAge=victory?endingDuration()+victoryCelebrationTime:defeatUnlockDelay;
 victoryFanfarePending=false;
}
static bool unlockReviewPending(){
 return unlockCard<unlockCards.size()&&!coopActive&&(!sandboxRun||unlockReviewPreview)&&
   (screen==Screen::Over||screen==Screen::Victory);
}
static bool unlockReviewVisible(){
 return unlockReviewPending()&&brassPartyAge<0&&
   (accessibilityMode||screenAge>=(screen==Screen::Over?defeatUnlockDelay:endingDuration()+victoryCelebrationTime));
}
static bool unlockReviewAnimating(){
 if(!unlockReviewPending()||accessibilityMode||brassPartyAge>=0)return false;
 if(!unlockReviewVisible())return true;
 const auto& card=unlockCards[unlockCard];
 return card.category<themeCategory||unlockCardAge<.22f||(card.rare&&unlockCardAge<1.6f);
}
static void playUnlockCard(){
 unlockCardAge=0;
 if(sound)playClip(unlockCards[unlockCard].rare?RoyalCardCue:DraftLockCue,.68f);
}
static void tickUnlockReview(float dt){
 if(!unlockReviewVisible())return;
 if(!unlockReviewStarted){
  unlockReviewStarted=true;
  focused=0;
  clearInput();
  playUnlockCard();
 }
 const float before=unlockCardAge;
 unlockCardAge+=dt;
 if(sound&&!accessibilityMode&&unlockCards[unlockCard].rare&&
    before<unlockBurstTime&&unlockCardAge>=unlockBurstTime)playClip(FirstNote+9,.34f);
}
static void acknowledgeUnlocks(bool skip){
 if(!unlockReviewVisible())return;
 if(!skip&&++unlockCard<unlockCards.size()){
  focused=0;
  playUnlockCard();
 }else{
  unlockCard=unlockCards.size();
  if(unlockReviewPreview){
   unlockReviewPreview=false;
   leaveSandbox();
   return;
  }
  runUnlocks={};
  // Defeat still needs the starting mask to suggest the newly earned
  // piece. Victory may continue into Endless, so settle its rewards now.
  if(screen==Screen::Victory){
   profile.rosterAtStart=pieceMask(profile);
   checkpoint(true);
  }
  focused=screen==Screen::Victory?1:0;
 }
 clearInput();
}
