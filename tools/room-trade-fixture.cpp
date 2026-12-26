// Test build only. Both clients enter the same royal hand immediately after
// joining. All negotiation, inputs, approvals and rank transfers run in-game.
#include "../src/app.cpp"
extern "C" EMSCRIPTEN_KEEPALIVE int prepareTrade(){
 if(!onlineMatch()||!networkCoop||roomLoadouts!=3||screen!=Screen::Play)return 0;
 ranks[Boots]=ranks[QuickCastle]=guestBuild.ranks[Spring]=1;
 show(Screen::Promotion,0);
 return int(teamTrade.options.size());
}
extern "C" EMSCRIPTEN_KEEPALIVE int tradeState(int i){
 switch(i){
 case 0:return int(teamTrade.index);
 case 1:return teamTrade.accepted;
 case 2:return teamTrade.done;
 case 3:return focused;
 case 4:return onlineRoyalPicked;
 case 11:return screen==Screen::Promotion&&onlineRoyalReady()&&!knightDraftLocked();
 }
 if(i<5||i>10)return -1;
 const int ids[]={Boots,QuickCastle,Spring};
 int id=ids[(i-5)%3];
 return i<8?ranks[id]:guestBuild.ranks[id];
}
