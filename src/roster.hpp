#pragma once

// A skill shortcut and a guaranteed route for short runs. Derive these from
// the existing profile so older players keep credit, even on first load.
struct PiecePath {Award award; unsigned captures; CounterItem reward;};
static constexpr PiecePath piecePaths[]={
 {FirstCapture,0,DeadboltItem},
 {RoyalCapture,20,PunchDieItem},
 {PuzzleMate,100,LongglassItem},
 {TrialVictory,250,SpineItem},
 {FinalCrown,600,RatchetItem}
};
// Crossing is a code redemption, never an achievement or capture threshold.
static constexpr int coreRoleCount=int(PieceRole::Fishguy);
static_assert(std::size(piecePaths)==coreRoleCount && roleCount==coreRoleCount+1);
static int crownGoal(){return coreRoleCount+int(crossingOwned());}
static const char* lockLabel(PieceRole role){return role==PieceRole::Fishguy?"LOCKED":"SOLO LOCKED";}
static PieceRole localRole(){
 return chosenRole==PieceRole::Fishguy&&!crossingOwned()?PieceRole::Rook:chosenRole;
}
static PieceRole roomRole(){return chosenRole==PieceRole::Fishguy?PieceRole::Rook:chosenRole;}
static constexpr unsigned pieceBit(PieceRole role){return 1u<<int(role);}
static bool pieceUnlocked(const Profile& p,PieceRole role){
 if(role==PieceRole::Fishguy)return crossingOwned(p);
 const auto& path=piecePaths[int(role)];
 return role==PieceRole::Rook||p.legacyRole==int(role)||(p.crowns&pieceBit(role))||p.lifetime.captures>=path.captures||
        hasAward(p.awards,p.feats,path.award)||(role==PieceRole::Queen&&p.lifetime.victories);
}
static unsigned pieceMask(const Profile& p){
 unsigned bits=0;
 for(int i=0;i<roleCount;++i)if(pieceUnlocked(p,PieceRole(i)))bits|=1u<<i;
 return bits;
}
static constexpr unsigned newCrown=1u<<roleCount;
static void awardPieceCrown(Profile& p,PieceRole role){
 if(p.crowns&pieceBit(role))return;
 p.crowns|=pieceBit(role);
 p.rosterAtStart|=newCrown;
}
static const CounterOffer& heirloomFor(PieceRole role){return counterOffers[role==PieceRole::Fishguy?MirrorItem:piecePaths[int(role)].reward];}
static void applyHeirloom(const Profile& p){
 if(p.heirloom&&p.heirloom<=roleCount&&pieceUnlocked(p,PieceRole(p.heirloom-1))&&(p.crowns&(1u<<(p.heirloom-1))))
  carriedRelics|=1u<<heirloomFor(PieceRole(p.heirloom-1)).relic;
}
static int crownCount(){
 int n=0;
 for(int i=0;i<crownGoal();++i)n+=(profile.crowns>>i)&1;
 return n;
}
static PieceRole rosterRole=PieceRole::Rook;
static constexpr int rosterSelect=roleCount,rosterEquip=roleCount+1,rosterBack=roleCount+2;
static void openRoster(){
 rosterRole=chosenRole;
 show(Screen::Roster,int(rosterRole));
}
