#pragma once

// Look up ownership in the existing achievements. Only the equipped styles
// are preferences, so old profiles immediately receive earned unlocks.
struct Cosmetic {const char* name;int award;};
static constexpr Cosmetic rookStyles[]={
 {"OBSIDIAN",-1},{"IVORY",FirstCapture},{"FOUNDRY",FirstMint},
 {"SIGNAL",PuzzleMate},{"REGENT",FinalCrown}
};
static constexpr Cosmetic weaponStyles[]={
 {"FACTORY",-1},{"HAZARD",RoyalCapture},{"INLAID",FullArsenal},{"CROWNSTEEL",FinalCrown}
};
static constexpr int rookStyleCount=std::size(rookStyles),weaponStyleCount=std::size(weaponStyles);
static_assert(weaponStyleCount==4);
static int rookStyle=0;
static unsigned weaponStylesPacked=0;
static int skinCategory=0,skinPreview=0; // Category zero is the rook; the others are the five weapons.
static bool skinUnlocked(const Cosmetic& style){return style.award<0||unlockedAward(style.award);}
static int equippedRook(){return skinUnlocked(rookStyles[rookStyle])?rookStyle:0;}
static int equippedWeapon(int slot){
 int finish=int((weaponStylesPacked>>(slot*2))&3u);
 return skinUnlocked(weaponStyles[finish])?finish:0;
}
static int rookMaterial(int skin){return skin==0?22:29+skin;}
static int previewCount(){return skinCategory==0?rookStyleCount:weaponStyleCount;}
static int equippedPreview(){return skinCategory==0?equippedRook():equippedWeapon(skinCategory-1);}
static const Cosmetic& previewStyle(){return skinCategory==0?rookStyles[skinPreview]:weaponStyles[skinPreview];}
static bool equipPreview(){
 if(!skinUnlocked(previewStyle())||equippedPreview()==skinPreview)return false;
 if(skinCategory==0)rookStyle=skinPreview;
 else{
  const int shift=(skinCategory-1)*2;
  weaponStylesPacked=(weaponStylesPacked&~(3u<<shift))|(unsigned(skinPreview)<<shift);
 }
 return true;
}
static void loadCosmetics(int rook,unsigned weapons){
 rookStyle=std::clamp(rook,0,rookStyleCount-1);
 weaponStylesPacked=weapons&((1u<<(2*weaponKinds))-1);
}
