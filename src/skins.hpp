#pragma once

// Look up ownership in the existing achievements. Only the equipped styles
// are preferences, so old profiles immediately receive earned unlocks.
struct Cosmetic {const char* name;int award;};
static constexpr Cosmetic rookStyles[]={
 {"OBSIDIAN",-1},{"IVORY",FirstCapture},{"FOUNDRY",FirstMint},
 {"SIGNAL",PuzzleMate},{"REGENT",FinalCrown},{"KINGER",PuzzleMate},
 {"BLACK STANDARD",BlackStandard},{"UNBROKEN",Unbroken},{"LONE BASTION",LoneBastion},{"ENDLESS WATCH",EndlessWatch}
};
static constexpr Cosmetic weaponStyles[weaponKinds][weaponStyleCount]={
 {{"FACTORY",-1},{"PILE PRESS",FirstMint},{"BELL RAM",GateBroken},{"RAIL MAUL",EliteCapture}},
 {{"FACTORY",-1},{"RINGSIDE",TrialVictory},{"IRON THRONE",RoyalCapture},{"FOLDING STOOL",DeepCourt}},
 {{"FACTORY",-1},{"RAZOR SUIT",PuzzleMate},{"FORKED DECK",FullArsenal}},
 {{"FACTORY",-1},{"FLYWHEEL",WorkshopFit},{"HEX REEL",EliteCapture}},
 {{"FACTORY",-1},{"COIL DRIVER",DeepCourt},{"TWIN JAW",FinalCrown}},
 {{"FACTORY",-1},{"FORKED RELAY",FirstMint},{"CAGE COIL",FinalCrown},{"TESLA FORK",GateBroken}},
 {{"FACTORY",-1},{"TWIN CHARGE",FirstMint},{"LOCKBOX",TrialVictory}}
};
static constexpr Cosmetic kikoStyles[]={
 {"ORIGINAL",-1},{"MINT FOAM",FirstMint},{"SOOT",TrialVictory},{"ROYAL SABLE",FinalCrown}
};
static constexpr int rookStyleCount=std::size(rookStyles),kikoStyleCount=std::size(kikoStyles);
static constexpr int kikoCategory=weaponKinds+1,skinCategoryCount=kikoCategory+1,kikoStyleShift=10;
static int rookStyle=0;
static unsigned weaponStylesPacked=0;
static int skinCategory=0,skinPreview=0;
static bool skinUnlocked(const Cosmetic& style){return style.award<0||unlockedAward(style.award);}
static int equippedRook(){return skinUnlocked(rookStyles[rookStyle])?rookStyle:0;}
static constexpr unsigned extendedSkinEncoding=1u<<16;
static constexpr int kingerRookStyle=5;
static int rookActor(int style){return style==kingerRookStyle?5:2;}
static constexpr int weaponStyleShift(int slot){return slot>=ArcSlot?2*(slot+1):slot*2;}
static int weaponSkinCount(int slot){return weaponStyles[slot][3].name?4:3;}
static int equippedWeapon(int slot){
 int finish=int((weaponStylesPacked>>weaponStyleShift(slot))&3u);
 return finish<weaponSkinCount(slot)&&skinUnlocked(weaponStyles[slot][finish])?finish:0;
}
static int equippedKiko(){
 int style=int((weaponStylesPacked>>kikoStyleShift)&3u);
 return skinUnlocked(kikoStyles[style])?style:0;
}
static int rookMaterial(int skin){return skin==kingerRookStyle?14:skin==0?22:skin>kingerRookStyle?34+skin:29+skin;}
static int kikoMaterial(int skin){return skin==0?14:34+skin;}
static int previewCount(){return skinCategory==0?rookStyleCount:skinCategory==kikoCategory?kikoStyleCount:weaponSkinCount(skinCategory-1);}
static int equippedPreview(){return skinCategory==0?equippedRook():skinCategory==kikoCategory?equippedKiko():equippedWeapon(skinCategory-1);}
static const Cosmetic& previewStyle(){return skinCategory==0?rookStyles[skinPreview]:skinCategory==kikoCategory?kikoStyles[skinPreview]:weaponStyles[skinCategory-1][skinPreview];}
static bool equipPreview(){
 if(!skinUnlocked(previewStyle())||equippedPreview()==skinPreview)return false;
 if(skinCategory==0)rookStyle=skinPreview;
 else{
  const int shift=skinCategory==kikoCategory?kikoStyleShift:weaponStyleShift(skinCategory-1);
  weaponStylesPacked=(weaponStylesPacked&~(3u<<shift))|(unsigned(skinPreview)<<shift)|extendedSkinEncoding;
 }
 return true;
}
static void loadCosmetics(int rook,unsigned weapons){
 rookStyle=std::clamp(rook,0,rookStyleCount-1);
 weaponStylesPacked=weapons&((3u<<kikoStyleShift)|extendedSkinEncoding);
 for(int slot=0;slot<weaponKinds;++slot){
  unsigned shift=weaponStyleShift(slot);
  unsigned previous=(weapons>>shift)&3u;
  // The retired third finish now points at the second alternate model.
  weaponStylesPacked|=std::min(previous,unsigned((weapons&extendedSkinEncoding)?weaponSkinCount(slot)-1:2))<<shift;
 }
}
