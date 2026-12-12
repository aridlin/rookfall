#pragma once

// A trade moves one passive rank each way. Weapon slots, exclusive items
// and dependencies stay with their owner. Royal picks always end negotiation.
struct TeamTrade {
 struct Pair {int host,guest;};
 std::vector<Pair> options;
 int revision=0;
 size_t index=0;
 unsigned accepted=0;
 bool done=false;
 bool open()const{
  return coopActive&&screen==Screen::Promotion&&!options.empty()&&!done&&
         !onlineRoyalPicked&&!coopDraftSeat;
 }
};
static TeamTrade teamTrade;
static bool canOfferRank(int id){
 if(rankOf(id)<=0||isWeaponUpgrade(id)||counterExclusive(id)||id==GrandArsenal||id==Recovery)return false;
 if(rankOf(id)==1)for(int other=0;other<UpgradeCount;++other)
  if(catalog[other].requires==id&&rankOf(other)>0)return false;
 return true;
}
static bool keepsRequirement(int given,int received,int owned){
 return catalog[received].requires!=given||owned>1;
}
static void openTeamTrade(){
 teamTrade={};
 if(!coopActive)return;
 if(networkCoop&&(onlineDrafts[0].pending||onlineDrafts[1].pending))return;
 teamTrade.revision=1+(court.floor%100000)*4096;
 bool give[2][UpgradeCount]{},receive[2][UpgradeCount]{};
 for(int seat=0;seat<2;++seat){
  GuestFighter fighter(seat==1);
  for(int id=0;id<UpgradeCount;++id){
   give[seat][id]=canOfferRank(id);
   receive[seat][id]=rankAvailable(id);
  }
 }
 for(int a=0;a<UpgradeCount;++a)if(give[0][a]&&receive[1][a])
  for(int b=0;b<UpgradeCount;++b)if(a!=b&&give[1][b]&&receive[0][b]&&
     keepsRequirement(a,b,ranks[a])&&keepsRequirement(b,a,guestBuild.ranks[b]))
   teamTrade.options.push_back({a,b});
}
static void applyTrade(int seat,int action,int revision){
 auto& t=teamTrade;
 if(!t.open()||revision!=t.revision||seat<0||seat>1)return;
 if(action==0){
  t.index=(t.index+1)%t.options.size();t.accepted=0;++t.revision;
 }else if(action==1){
  t.accepted|=networkCoop?1u<<seat:3u;
  if(t.accepted==3){
   auto [a,b]=t.options[t.index];
   if(!canOfferRank(a)||!rankAvailable(b)||!keepsRequirement(a,b,ranks[a]))return;
   {GuestFighter fighter;if(!canOfferRank(b)||!rankAvailable(a)||!keepsRequirement(b,a,ranks[b]))return;}
   --ranks[a];++ranks[b];--guestBuild.ranks[b];++guestBuild.ranks[a];
   t.done=true;
   if(sound)playClip(DraftLockCue,.68f);
  }
 }else return;
 renderRequested=true;
 if(t.done&&focused>=3)focused=0;
}
