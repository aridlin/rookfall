#pragma once
enum Upgrade { Hammer, Chair, Cards, Boots, Spring, Plating, Aftershock, WideSweep, SplitDeck, Piercing, Recovery, UpgradeCount };
struct UpgradeInfo{const char* title;const char* detail;int cap,requires;};
static constexpr UpgradeInfo catalog[]={
 {"PNEUMATIC HAMMER","HEAVY STRIKE AND LAUNCH",5,-1},{"STEEL CHAIR","SWEEP AND SHOVE A CROWD",5,-1},
 {"THROWING CARDS","FAN OF RICOCHETING CARDS",5,-1},{"FELT SOLES","MOVE 12 PERCENT FASTER",3,-1},
 {"RETURN SPRING","ALL WEAPONS RECHARGE FASTER",3,-1},{"CASTLING GUARD","BLOCK A HIT / THEN RECHARGE",1,-1},
 {"AFTERSHOCK","HAMMER ECHOES A SECOND HIT",2,Hammer},{"WIDE HINGE","CHAIR SWINGS A WIDER ARC",2,Chair},
 {"SPLIT DECK","TWO EXTRA CARDS PER VOLLEY",2,Cards},{"MARKED CARDS","CARDS PIERCE ONE MORE PIECE",2,Cards},
 {"FIELD REPAIR","RESTORE THREE HEALTH",0,-1}
};
static int offers[3], previousOffers[3],ranks[UpgradeCount];
static int rankOf(int id){return id<3?int(g.levels[id]):ranks[id];}
static const char* detailOf(int id){
 if(id<3&&rankOf(id)>0)return id==Cards?"FASTER VOLLEYS / MORE DAMAGE":"FASTER SWINGS / MORE REACH";
 return catalog[id].detail;
}
static void draft(){
 int pool[UpgradeCount],n=0;
 for(int id=0;id<UpgradeCount;id++){
  const auto& opt=catalog[id];
  if(id==Recovery){if(g.hp<=3)pool[n++]=id;continue;}
  if(rankOf(id)<opt.cap&&(opt.requires<0||rankOf(opt.requires)>0))pool[n++]=id;
 }
 // Randomized order, with fresh options preferred over last level's hand.
 for(int i=n-1;i>0;i--)std::swap(pool[i],pool[int(random01()*(i+1))]);
 auto fresh=[](int id){return std::find(previousOffers,previousOffers+3,id)==previousOffers+3;};
 std::stable_partition(pool,pool+n,fresh);
 for(int i=0;i<3;i++)offers[i]=i<n?pool[i]:-1;
 if(!n)offers[0]=Recovery;
 std::copy(offers,offers+3,previousOffers);
}
