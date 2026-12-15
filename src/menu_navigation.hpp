#pragma once
// The render list already reflects platform, locks, layout, and optional rows.
// Use its hit boxes so the keyboard can reach the same controls as the pointer.
static constexpr int tabForward=27,tabReverse=28;
static bool menuNavigation(int key){
 const bool tab=key==tabForward||key==tabReverse;
 if(!tab&&(key<0||key>3))return false;
 if(buttons.empty()||cloudForm||screen==Screen::Play||screen==Screen::Counter||
    screen==Screen::Puzzle||screen==Screen::DungeonMap||competitive(screen)||screen==Screen::Surf)return false;
 if(!tab){
  if(screen==Screen::Rooms||screen==Screen::Settings||screen==Screen::Index||screen==Screen::Selfie||
     screen==Screen::RunLog||screen==Screen::Difficulty||screen==Screen::Sandbox||choosing())return false;
  if(screen==Screen::Title&&focused==titlePiece&&key<2)return false;
 }
 std::vector<Button> items;
 for(auto b:buttons){
  if(b.id<0||b.w<=0||b.h<=0||(b.id==settingsDismiss&&screen==Screen::Settings))continue;
  if(screen==Screen::WhiteOffer&&b.id==blackSpeech)continue;
  if(screen==Screen::Upgrade){
   const auto* hand=coopActive&&coopDraftSeat==1?guestBuild.offers:offers;
   if(b.id<3&&(hand[b.id]<0||(selectBanish&&hand[b.id]==Recovery)))continue;
   if(b.id==3&&(selectBanish||inIncident()))continue;
  }
  if(screen==Screen::Paused&&onlineMatch()&&(b.id==1||b.id==3))continue;
  if(screen==Screen::Settings&&settingsList>=0&&b.id<settingsItem)continue;
  if(std::none_of(items.begin(),items.end(),[&](Button p){return p.id==b.id;}))items.push_back(b);
 }
 if(items.empty())return false;
 std::sort(items.begin(),items.end(),[](Button a,Button b){
  return a.y==b.y?a.x<b.x:a.y<b.y;
 });
 auto current=std::find_if(items.begin(),items.end(),[](Button b){return b.id==focused;});
 int next=items.front().id;
 if(current!=items.end()){
  const Button from=*current;
  if(tab){
   const int count=int(items.size());
   next=items[(int(current-items.begin())+count+(key==tabForward?1:-1))%count].id;
  }else{
   const bool vertical=key>=2;
   const float sign=(key%2)?1.f:-1.f;
   float best=1e9f;
   next=focused;
   for(const auto& to:items){
    if(to.id==focused)continue;
    float dx=to.x+to.w*.5f-from.x-from.w*.5f;
    float dy=to.y+to.h*.5f-from.y-from.h*.5f;
    float main=sign*(vertical?dy:dx);
    const float cross=std::abs(vertical?dx:dy);
    const float gap=cross-(vertical?from.w+to.w:from.h+to.h)*.5f;
    // Keep horizontal moves on a row. At either edge cycle within it.
    if(!vertical&&gap>=0)continue;
    if(vertical&&std::abs(dy)<std::min(from.h,to.h)*.5f)continue;
    if(main<=0)main+=2*(vertical?uh:uw);
    float score=main+.21f*cross+1.6f*std::max(0.f,gap);
    if(score<best){best=score;next=to.id;}
   }
  }
 }
 // On the wide cover the piece selector sits below the artwork, away
 // from the button rows. Give the left edge a route to it.
 if(key==0&&screen==Screen::Title&&current!=items.end()){
  const auto role=std::find_if(items.begin(),items.end(),[](Button b){return b.id==titlePiece;});
  if(role!=items.end()&&role->x+role->w<=current->x&&
     (focused==1||focused==2||focused==0||focused==titleMultiplayer))next=titlePiece;
 }
 focused=next;hovered=pointerPress=keyPress=-1;renderRequested=true;
 return true;
}
