#pragma once
#include "piece_material.hpp"

// Look up ownership in the existing achievements. Only the equipped styles
// are preferences, so old profiles immediately receive earned unlocks.
struct Cosmetic {const char* name;int award;};
static constexpr Cosmetic rookStyles[]={
 {"OBSIDIAN",-1},{"IVORY",FirstCapture},{"FOUNDRY",FirstMint},
 {"SIGNAL",PuzzleMate},{"REGENT",FinalCrown},{"KINGER",PuzzleMate},
 {"BLACK STANDARD",BlackStandard},{"UNBROKEN",Unbroken},{"LONE BASTION",LoneBastion},{"ENDLESS WATCH",EndlessWatch}
};
static constexpr Cosmetic weaponStyles[weaponKinds][weaponStyleCount]={
 {{"FACTORY",-1},{"PILE PRESS",FirstMint},{"BELL RAM",GateBroken},{"RAIL MAUL",EliteCapture},{"SIEGE YOKE",LoneBastion},{"BIG TOP",weaponAward(HammerTriple)},{"EIGHT BALL",weaponAward(Cannonball)},{"THE VERDICT",weaponAward(RoyalGavel)}},
 {{"FACTORY",-1},{"RINGSIDE",TrialVictory},{"IRON THRONE",RoyalCapture},{"FOLDING STOOL",DeepCourt},{"BARRICADE",Unbroken},{"DINER BOOTH",weaponAward(SeatingPlan)},{"SWIVEL",weaponAward(BlindSide)},{"DIRECTOR",weaponAward(FrontRow)}},
 {{"FACTORY",-1},{"RAZOR SUIT",PuzzleMate},{"FORKED DECK",FullArsenal},{"BLACK SEAL",TenthCrown},{"AIR MAIL",weaponAward(BankJob)},{"TOMBSTONE",weaponAward(PartingGift)},{"TRIPLE BAR",weaponAward(StraightLine)}},
 {{"FACTORY",-1},{"FLYWHEEL",WorkshopFit},{"HEX REEL",EliteCapture},{"ORRERY",EndlessWatch},{"CASSETTE",weaponAward(Rewind)},{"SATURN",weaponAward(RoundTrip)},{"SAWBLADE",weaponAward(Trawl)}},
 {{"FACTORY",-1},{"COIL DRIVER",DeepCourt},{"TWIN JAW",FinalCrown},{"CROWN STAPLER",BlackStandard},{"TRIPLE STAMP",weaponAward(ThreeDeep)},{"PUSHPIN",weaponAward(Pinboard)},{"POST HORN",weaponAward(LongShot)}},
 {{"FACTORY",-1},{"FORKED RELAY",FirstMint},{"CAGE COIL",FinalCrown},{"TESLA FORK",GateBroken},{"PRISM COIL",FlawlessCourt},{"TUNING FORK",weaponAward(CutPower)},{"MOTH",weaponAward(JumpStart)},{"HIGH VOLTAGE",weaponAward(LiveChain)}},
 {{"FACTORY",-1},{"TWIN CHARGE",FirstMint},{"LOCKBOX",TrialVictory},{"TOLL BELL",MasterMinter},{"TEAPOT",weaponAward(Renovator)},{"GIFT BOX",weaponAward(BlastRadius)},{"ALARM CLOCK",weaponAward(QuietPlease)}}
};
static constexpr Cosmetic kikoStyles[]={
 {"ORIGINAL",-1},{"MINT FOAM",FirstMint},{"SOOT",TrialVictory},{"ROYAL SABLE",FinalCrown},{"MR STABILITY",-2}
};
static constexpr Cosmetic themes[ThemeCount]={{"CLASSIC",-1},{"2011",FirstMint},{"STAINED GLASS",FinalCrown},{"FELT & CARDBOARD",-1}};
static int themeSwatch(int style){return style==FeltTheme?57:49+style;}
static constexpr int rookStyleCount=std::size(rookStyles),kikoStyleCount=std::size(kikoStyles);
static constexpr int kikoCategory=weaponKinds+1,themeCategory=kikoCategory+1,skinCategoryCount=themeCategory+1,kikoStyleShift=10;
static int rookStyle=0;
static unsigned weaponStylesPacked=0;
static int skinCategory=0,skinPreview=0;
static bool skinUnlocked(const Cosmetic& style){return style.award==-2?crossingOwned():style.award<0||unlockedAward(style.award);}
static int equippedTheme(){return skinUnlocked(themes[selectedTheme])?selectedTheme:ClassicTheme;}
static bool stainedTheme(){return equippedTheme()==StainedGlassTheme;}
static int equippedRook(){return skinUnlocked(rookStyles[rookStyle])?rookStyle:0;}
static constexpr unsigned extendedSkinEncoding=1u<<16;
static constexpr unsigned expandedWeaponEncoding=1u<<24;
static constexpr int kingerRookStyle=5;
static int rookActor(int style){return style==kingerRookStyle?5:rookAtlasActor;}
static constexpr int weaponStyleShift(int slot){return slot>=ArcSlot?2*(slot+1):slot*2;}
static constexpr int weaponSkinCount(int slot){
 int n=0;
 while(n<weaponStyleCount&&weaponStyles[slot][n].name)++n;
 return n;
}
static_assert(weaponStyleCount<=8,"The packed preferences store three bits per weapon");
// The low slots (including Kiko) keep their original layout.
static constexpr unsigned weaponStyleHighBit(int slot){return 1u<<(17+slot);}
static int readWeaponStyle(unsigned packed,int slot){
 const int low=int((packed>>weaponStyleShift(slot))&3u);
 return low+((packed&expandedWeaponEncoding)&&(packed&weaponStyleHighBit(slot))?4:0);
}
static void writeWeaponStyle(int slot,int style){
 const int shift=weaponStyleShift(slot);
 const unsigned high=weaponStyleHighBit(slot);
 weaponStylesPacked=(weaponStylesPacked&~((3u<<shift)|high))|(unsigned(style&3)<<shift);
 if(style>=4)weaponStylesPacked|=high;
}
static int equippedWeapon(int slot){
 int finish=readWeaponStyle(weaponStylesPacked,slot);
 return finish<weaponSkinCount(slot)&&skinUnlocked(weaponStyles[slot][finish])?finish:0;
}
// Leave the two legacy Kiko bits in place so a non-owner profile on
// this device can still display its previous ordinary skin.
static constexpr unsigned stabilityEquipped=1u<<25;
static void selectKiko(int style){
 if(style==4)weaponStylesPacked|=stabilityEquipped|extendedSkinEncoding;
 else weaponStylesPacked=(weaponStylesPacked&~((3u<<kikoStyleShift)|stabilityEquipped))|(unsigned(style)<<kikoStyleShift)|extendedSkinEncoding;
}
static int equippedKiko(){
 if((weaponStylesPacked&stabilityEquipped)&&crossingOwned())return 4;
 int style=int((weaponStylesPacked>>kikoStyleShift)&3u);
 return skinUnlocked(kikoStyles[style])?style:0;
}
static int rookMaterial(int skin){return skin==kingerRookStyle?14:skin==0?22:skin>kingerRookStyle?34+skin:29+skin;}
static int runRookMaterial(int skin){return runPieceMaterial(rookMaterial(skin));}
static int kikoMaterial(int skin){return skin==0?14:34+skin;}
static int previewCount(){return skinCategory==themeCategory?ThemeCount:skinCategory==0?rookStyleCount:skinCategory==kikoCategory?kikoStyleCount:weaponSkinCount(skinCategory-1);}
static int equippedPreview(){return skinCategory==themeCategory?equippedTheme():skinCategory==0?equippedRook():skinCategory==kikoCategory?equippedKiko():equippedWeapon(skinCategory-1);}
static const Cosmetic& previewStyle(){return skinCategory==themeCategory?themes[skinPreview]:skinCategory==0?rookStyles[skinPreview]:skinCategory==kikoCategory?kikoStyles[skinPreview]:weaponStyles[skinCategory-1][skinPreview];}
static bool equipPreview(){
 if(!skinUnlocked(previewStyle())||equippedPreview()==skinPreview)return false;
 if(skinCategory==themeCategory)loadTheme(skinPreview);
 else if(skinCategory==0)rookStyle=skinPreview;
 else if(skinCategory==kikoCategory){
  selectKiko(skinPreview);
 }else{
  weaponStylesPacked|=extendedSkinEncoding|expandedWeaponEncoding;
  writeWeaponStyle(skinCategory-1,skinPreview);
 }
 return true;
}
static void loadCosmetics(int rook,unsigned weapons){
 rookStyle=std::clamp(rook,0,rookStyleCount-1);
 weaponStylesPacked=weapons&((3u<<kikoStyleShift)|extendedSkinEncoding|expandedWeaponEncoding|stabilityEquipped);
 for(int slot=0;slot<weaponKinds;++slot){
  const int latest=weaponSkinCount(slot)-1;
  const int maximum=(weapons&expandedWeaponEncoding)?latest:(weapons&extendedSkinEncoding)?std::min(3,latest):2;
  writeWeaponStyle(slot,std::min(readWeaponStyle(weapons,slot),maximum));
 }
}
