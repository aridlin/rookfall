#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
int main(){
 sound=false;
 assert(!crossingOwned()&&!skinUnlocked(kikoStyles[4]));
 assert(!pieceUnlocked(profile,PieceRole::Fishguy));
 start(Hammer,9025);
 savedRun=captureRun();const Bytes old=savedRun;
 profile.brass=127;profile.awards=introSeen|(1u<<FirstMint);profile.rosterAtStart=1;
 profile.feats=weaponFeatMask;profile.stock=(1<<SolesStock);profile.lifetime.captures=15;
 loadCosmetics(0,0);selectKiko(1);
 writeWeaponStyle(1,6);weaponStylesPacked|=expandedWeaponEncoding;
 const auto flags=weaponStylesPacked;
 show(Screen::Workshop);invoke(shopCodeButton);
 assert(codeOpen&&codeEntry.empty());
 for(auto s:"spooz")if(s)assert(sandboxChordKey(s,true,false)&&sandboxChordKey(s,false,false));
 inputKey(4,true,false);inputKey(4,false,false);
 assert(codeNotice&&!crossingOwned()&&loadedRecord.empty()&&flags==weaponStylesPacked);
 assert(sandboxChordKey('\b',true,false)&&codeEntry=="SPOO");
 assert(sandboxChordKey('n',true,false)&&codeEntry=="SPOON");
 inputKey(4,true,false);inputKey(4,false,false);
 assert(crossingOwned()&&equippedKiko()==4&&pieceUnlocked(profile,PieceRole::Fishguy));
 assert(profile.brass==127&&profile.stock==((1<<SolesStock)|(1<<KikoStock)));
 assert(old==savedRun&&profile.lifetime.captures==15&&profile.feats==(weaponFeatMask|crossingBit));
 auto savedFlags=weaponStylesPacked;auto after=loadedRecord;
 invoke(codeRedeem);assert(loadedRecord==after&&savedFlags==weaponStylesPacked);
 profile={};assert(equippedKiko()!=4);
 decodeProfile(after,profile,savedRun);loadCosmetics(0,savedFlags);
 assert(old==savedRun&&equippedKiko()==4&&equippedWeapon(1)==6);
 assert(pieceUnlocked(profile,PieceRole::Fishguy));
 invoke(codeSelect);assert(screen==Screen::Title&&chosenRole==PieceRole::Fishguy&&old==savedRun);
 assert(unpack(old,true)&&activeRole()==PieceRole::Rook);
 selectKiko(1);assert(equippedKiko()==1&&flags==weaponStylesPacked);
 profile={};loadedRecord.clear();savedRun.clear();loadCosmetics(0,0);
 show(Screen::Workshop);invoke(shopCodeButton);invoke(codeFirst);
 inputKey(5,true,false);assert(!codeOpen&&screen==Screen::Workshop);
 invoke(shopCodeButton);
 for(auto c:"SPOON")if(c)invoke(codeFirst+c-'A');
 invoke(codeRedeem);assert(crossingOwned()&&equippedKiko()==4);
 invoke(codeSkin);assert(screen==Screen::Skins&&skinPreview==4&&skinCategory==kikoCategory);
 skinPreview=0;assert(equipPreview()&&equippedKiko()==0);
 skinPreview=4;assert(equipPreview()&&equippedKiko()==4);
 start(Hammer,8021);applyStartingStock();assert(ranks[Pomeranian]==1);
 puts("SPOON validated: rejection, correction, checkpoint retained, ownership, restart, other profile, zero brass, repeated redemption, Kiko and weapon styles");
}
