#pragma once
static constexpr int legacyFinalFloor=5, maximumDifficulty=20;
static constexpr int campaignLength(int difficulty){return 8+(difficulty>=4)+(difficulty>=8);}
static_assert(campaignLength(0)==8&&campaignLength(3)==8&&campaignLength(4)==9&&campaignLength(7)==9&&campaignLength(8)==10&&campaignLength(maximumDifficulty)==10);
static int runFinalFloor=campaignLength(0);
static int runDifficulty=0;
static bool runWon=false;

static constexpr float bossBreakDuration=1.2f,crownSettleTime=.65f;
enum class Route : uint8_t { Regular, Foundry, Treasury, Archive, Subbasement };
static Route route=Route::Regular;
static int districtDepth(int floor){
 return route==Route::Foundry?4:route==Route::Treasury?6:route==Route::Archive?2:route==Route::Subbasement?7:floor;
}
enum class Loot { Shard, Repair, Seal, Crown };
struct Drop { Loot type; float x,z,age; int value; };
static std::vector<Drop> drops;
// The item age already follows play time and is stored with each drop.
static constexpr float guideArrowDelay=30.f, guideLineDelay=60.f;
// Short incidents need directions before most of the trial has elapsed.
static float guideClock(float age){return featuredKind?age*5.f:age;}
static const Drop* overdueObjective(){
 const Drop* best=nullptr;
 int bestDistance=0,bestPriority=-1;
 for(const auto& drop:drops){
  if(guideClock(drop.age)<guideArrowDelay||(drop.type!=Loot::Seal&&drop.type!=Loot::Crown))continue;
  auto at=Dungeon::cell(drop.x,drop.z);
  if(!dungeon.open(at.x,at.z))continue;
  int distance=dungeon.distance[Dungeon::index(at.x,at.z)];
  if(distance<0)continue;
  int priority=(drop.type==Loot::Crown?2:0)+int(guideClock(drop.age)>=guideLineDelay);
  if(priority>bestPriority||(priority==bestPriority&&distance<bestDistance)){
   best=&drop;bestPriority=priority;bestDistance=distance;
  }
 }
 return best;
}
constexpr int kingSlot=N-1;
struct CourtState {
 int floor=1,captures=0,seals=0,issued=0,kingHealth=0,beat=0,hits=0,blocked=0;
 int temper=0,vitality=0,magnet=0;
 bool summoned=false,defeated=false;
 float hurt=0,block=0,bearingX=0,bearingZ=0,arrival=0,timer=0,warning=0,strike=0;
 int lastLoss=0;
 unsigned seed=0;
};
struct Court : CourtState {
 std::vector<Dungeon::Cell> target;
 // Old saves have phase zero on their Iron King, including even floors.
 int bossPhase()const{
  if(summoned)return int(units[kingSlot].phase);
  if(featuredKind)return -featuredBoss;
  return floor==runFinalFloor?-4:-(floor-1)%5;
 }
 bool regent()const{return bossPhase()==-1;}
 bool arbiter()const{return bossPhase()==-2;}
 bool gatekeeper()const{return bossPhase()==-3;}
 bool hollowKnight()const{return bossPhase()==-4;}
 const char* bossName()const{
  constexpr const char* names[]={"IRON KING","GLASS REGENT","THE ARBITER","THE GATEKEEPER","HOLLOW KNIGHT"};
  return names[std::clamp(-bossPhase(),0,4)];
 }
 int quota()const{return std::min(4,1+floor);}
 int capturesPerSeal()const{return std::min(8,4+floor);}
 int maxHP()const{return challengeRules&ThinShell?2:whiteDeal==WhiteDeal::ThreeHearts?3:std::max(1,6+2*vitality-int(night.paid));}
};
static Court court;
static int enemyStat(const Unit& unit){
 if(night.echoSlot && &unit==&units[night.echoSlot-1])return balance::RecordingEnemy;
 if(variantKind(unit.kind))return balance::SweeperEnemy+int(unit.kind)-SweeperKind;
 if(unit.kind==4)return balance::IronKingEnemy+std::clamp(-court.bossPhase(),0,4);
 if(elite(unit))return unit.kind==1?balance::EliteBishopEnemy:balance::EliteSentryEnemy;
 if(unit.kind==1&&unit.phase<0)return balance::PinBishopEnemy;
 return int(unit.kind);
}

// Local field notes stay available even when telemetry is off.
struct Encounter { unsigned damage=0,lost=0,captures=0; };
static Encounter encounters[balance::EnemyStatCount];
static void recordEncounter(const Unit& unit,int amount,int kind=-1){
 if(kind<0)kind=enemyStat(unit);
 if(kind==balance::RecordingEnemy)return;
 auto& entry=encounters[kind];
 entry.damage+=std::min(amount,int(unit.hp));entry.captures+=amount>=unit.hp;
}
static void leaveDrop(Loot type,float x,float z,int value=1){
 // Combine old shards if players leave a full trail. Seals and the crown
 // always get their own position and never expire.
 if(type==Loot::Shard&&drops.size()>=64){
  Drop* nearest=nullptr;float best=1e20f;
  for(auto &d:drops)if(d.type==type){
   float ds=(d.x-x)*(d.x-x)+(d.z-z)*(d.z-z);
   if(ds<best){nearest=&d;best=ds;}
  }
  if(nearest){nearest->value+=value;return;}
 }
 if(type==Loot::Repair&&(whiteDeal==WhiteDeal::RedLedger||std::any_of(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;})))return;
 drops.push_back({type,x,z,0,value});
}
static void fireMirrorGuard();
// Keep the attack queue ordered. Negative times represent attacks already due.
static void rearmAutoWeapons(){
 for(float& wait:cool)wait=std::min(wait,0.f);
 emitBurst(BurstKind::Check,g.x,.47f,g.z);
}
static bool guardEquipped(){return whiteDeal!=WhiteDeal::OpenSeason&&(ranks[Plating]||hasRelic(QuietBell)||hasRelic(CounterCatchSpring)||hasRelic(CounterMirror)||hasRelic(CounterBreakawayPin));}
static constexpr float guardFeedbackTime=.60f;
static float guardPeriod(){return 9.f-2.f*ranks[Grounding]-(ranks[Plating]&&hasRelic(QuietBell)?2.f:0.f);}
// Separate from the save layout and telemetry. A guard still has an origin
// and attacker even though it never increments the run's hit counter.
// Keep the replay label distinct while reporting both machines as environment.
static constexpr int environmentSource=5,hotPlateSource=7,circuitSource=8;
struct ContactStamp {
 vec2 origin{};
 int enemy=-1,source=-1,lost=0;
 bool guarded=false;
};
static ContactStamp lastContact;
static void hurtRook(float x,float z,int amount,int source=4,bool toll=false,int enemy=-1){
 if(g.hp<=0||(!toll&&g.inv>0))return;
 if(!toll)g.inv=1.1f;
 const int attacker=enemy>=0?enemy:source==4?enemyStat(units[kingSlot]):-1;
 lastContact={{x,z},attacker,source,0,false};
 // A timed parry takes priority over automatic Guard. Tolls always get through.
 // Catch one frontal attack before the spoon reaches the centre line.
 // A hit from behind, a floor hazard, or a late input still costs health.
 if(!toll&&(attacker>=0||source<environmentSource)&&activeRole()==PieceRole::Fishguy&&!pieceMove.blocked&&
    PieceMove::scoopPhase(castleTime)<=.47f&&glm::dot(castleDirection,vec2(x-g.x,z-g.z))>0){
  lastContact.guarded=true;court.block=guardFeedbackTime;++court.blocked;
  pieceMove.blocked=true;whiteCastlePending=false;g.inv=castleTime;g.freeze=0;
  emitBurst(BurstKind::Guard,g.x,.73f,g.z,castleDirection);
  return;
 }
 if(!toll&&activeRole()==PieceRole::Pawn&&castleTime>0&&!pieceMove.blocked){
  lastContact.guarded=true;court.block=guardFeedbackTime;++court.blocked;
  pieceMove.blocked=true;pieceMove.promoted=PieceMove::promotionTime;
  whiteCastlePending=false;g.freeze=0;
  emitBurst(BurstKind::Guard,g.x,.73f,g.z);
  return;
 }
 if(!toll&&guardEquipped()&&guardTimer<=0){
  lastContact.guarded=true;
  guardTimer=guardPeriod();court.block=guardFeedbackTime;++court.blocked;
  emitBurst(BurstKind::Guard,g.x,.73f,g.z);
  if(hasRelic(CounterMirror))fireMirrorGuard();
  if(hasRelic(CounterCatchSpring))rearmAutoWeapons();
  if(hasRelic(CounterBreakawayPin)&&!ridingScooter())castleCooldown=0;
  if(hasRelic(QuietBell)){
   int marked=0;
   for(auto& unit:units){
    if(unit.kind==4||unit.hp<=0||unit.wind<=0)continue;
    const vec2 gap(unit.x-g.x,unit.z-g.z);
    if(glm::dot(gap,gap)>2.8f*2.8f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.045f))continue;
    unit.wind=0;unit.wait=std::max(unit.wait,1.15f);
    if(marked++<4)emitBurst(BurstKind::Check,unit.x,.70f,unit.z);
   }
  }
  return;
 }
 emitBurst(BurstKind::Hurt,g.x,.79f,g.z,{g.x-x,g.z-z});
 court.lastLoss=std::min(amount,int(g.hp));
 lastContact.lost=court.lastLoss;
 if(attacker>=0&&attacker<balance::EnemyStatCount)encounters[attacker].lost+=court.lastLoss;
 balance::received((source==hotPlateSource||source==circuitSource)?environmentSource:source,court.lastLoss,attacker);
 g.hp-=court.lastLoss;court.hurt=.74f;++court.hits;
 if(!toll&&hasRelic(CounterSpine)){
  emitBurst(BurstKind::Check,g.x,.45f,g.z);
  for(auto& unit:units){
   if(unit.hp<=0||unit.kind==4)continue;
   vec2 offset(unit.x-g.x,unit.z-g.z);float range=glm::length(offset);
   if(range<.01f||range>2.9f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.03f))continue;
   unit.vx=offset.x/range*4;unit.vz=offset.y/range*4;
   unit.vy=std::max(unit.vy,3.8f);
   unit.stun=std::max(.32f,unit.stun);unit.wind=unit.burst=0;
  }
 }
 vec2 delta(x-g.x,z-g.z);float d=glm::length(delta);
 court.bearingX=d>.01f?delta.x/d:0;court.bearingZ=d>.01f?delta.y/d:1;
 if(g.hp<=0&&!coopActive)g.mode=3;
}
static void settleWhiteCastle(){
 if(!whiteCastlePending||castleTime>0||pieceMove.orbitLeft>0)return;
 whiteCastlePending=false;
 hurtRook(g.x,g.z,1,6,true);
}

static constexpr float royalEntryTime=1.40f,royalTouchdown=royalEntryTime*.26f;
static void summonKing(){
 // Choose an accessible tile a few steps away, preferring a clear entrance.
 int spawnCell=dungeon.source,best=-100;
 for(int i=1;i<dungeon.reachable;i++){
  int cell=dungeon.queue[i],dist=dungeon.distance[cell];if(dist>6)break;
  if(dist<3)continue;
  float x=Dungeon::center(cell%Dungeon::side),z=Dungeon::center(cell/Dungeon::side);
  int score=10-std::abs(dist-4)+(dungeon.clear(g.x,g.z,x,z,.30f)?20:0)+(z<g.z?2:0);
  if(dungeon.authored){
   auto role=dungeon.roleAt(cell);
   if(role==Dungeon::Role::BrassVault||role==Dungeon::Role::FieldVault)score-=20;
   if(role==Dungeon::Role::Arena)score+=7;
   if(dungeon.fits(x,z,.94f))score+=5;
  }
  if(score>best){best=score;spawnCell=cell;}
 }
 auto &king=units[kingSlot];king={};king.kind=4;king.x=Dungeon::center(spawnCell%Dungeon::side);
 king.z=Dungeon::center(spawnCell/Dungeon::side);int depth=std::min(court.floor-1,80);
 court.kingHealth=12+8*depth+2*std::max(0,depth-1)*std::max(0,depth-1);
 court.kingHealth+=court.kingHealth*runDifficulty/10;
 if(bossCursed()&&armoredCourt())court.kingHealth+=(court.kingHealth+1)/2;
 convoyArmour();
 king.phase=float(court.bossPhase());
 king.hp=king.maxHp=court.kingHealth;king.wait=royalEntryTime;
 court.summoned=true;court.timer=.68f;
 if(court.arbiter())court.beat=0;
}
static void fireSealRelics();
static void creditGuestSeal();
static void sealRewards(){
 earnMarks(hasRelic(CounterChit)?8:2);
 fireSealRelics();
 if(ranks[SealShunt]){
  bool interrupted=false;
  for(auto& unit:units){
   if(unit.hp<=0||unit.kind==4||unit.wind<=0||
      std::hypot(unit.x-g.x,unit.z-g.z)>3.2f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.045f))continue;
   unit.wind=0;unit.wait=std::max(unit.wait,1.3f);interrupted=true;
  }
  if(interrupted)emitBurst(BurstKind::Check,g.x,.47f,g.z);
 }
 if(hasRelic(CounterLocket))balance::heal(g.hp,std::min(float(court.maxHP()),g.hp+1));
}
static void creditSeal(bool byGuest=false){
 // Resolve personal effects at the collector, then summon from the shared court.
 if(byGuest)creditGuestSeal();else sealRewards();
 if(++court.seals==court.quota())summonKing();
}
static void applyRepair(){
 const float before=g.hp;
 const bool emergency=g.hp<=2&&hasRelic(CounterTriage);
 balance::heal(g.hp,std::min(float(court.maxHP()),g.hp+1+ranks[PatchKit]+(emergency?2:0)));
 if(g.hp>before&&emergency&&!ridingScooter())castleCooldown=0;
 if(g.hp>before&&hasRelic(CounterReclaimer)){
  rearmAutoWeapons();
  guardTimer=0;
  bomb.cooldown=std::max(pendingBombTime(),bomb.cooldown-2.f);
 }
}
static void hurtPartner(float x,float z,int amount,int source=4,int enemy=-1);
static bool guestNeedsRepair();
static void repairPartner();
static float guestPickupRange(Loot type);
static void gather(float dt){
 for(size_t i=0;i<drops.size();){
  auto &d=drops[i];d.age+=dt;
  bool crown=d.type==Loot::Crown,repair=d.type==Loot::Repair;
  if((crown&&whiteCastlePending)||d.age<(crown?crownSettleTime:.20f)){++i;continue;}
  const vec2 rook(g.x,g.z),where(d.x,d.z);
  const float radius=crown?.86f:repair?.58f:(d.type==Loot::Seal?2.45f:2.f)+.7f*court.magnet+coilReach(ranks[FieldCoil]);
  const float selfDistance=glm::distance(rook,where);
  const bool selfCan=g.hp>0&&selfDistance<=radius&&(!repair||(whiteDeal!=WhiteDeal::RedLedger&&g.hp<court.maxHP()))&&dungeon.clear(d.x,d.z,g.x,g.z,.03f);
  const float allyDistance=coopActive?glm::distance(partnerPosition(),where):100.f;
  const bool byGuest=coopActive&&guestRook.hp>0&&allyDistance<=guestPickupRange(d.type)&&
   (!selfCan||allyDistance<selfDistance)&&(!repair||guestNeedsRepair())&&dungeon.clear(d.x,d.z,guestRook.x,guestRook.z,.03f);
  if(!selfCan&&!byGuest){++i;continue;}
  const vec2 delta=(byGuest?partnerPosition():rook)-where;
  const float dx=delta.x,dz=delta.y,dist=byGuest?allyDistance:selfDistance;
  if(!crown&&!repair&&dist>.48f){
   float step=std::min(dist,dt*7);d.x+=dx*step/dist;d.z+=dz*step/dist;++i;continue;
  }
  if(d.type!=Loot::Shard){
   const vec2 collector=byGuest?partnerPosition():rook;
   emitBurst(repair?BurstKind::Repair:crown?BurstKind::Royal:BurstKind::Seal,collector.x,.34f,collector.y);
  }
  switch(d.type){
   case Loot::Shard:(byGuest?guestRook:g).xp+=d.value;balance::gainedXp(d.value);break;
   case Loot::Repair:if(byGuest)repairPartner();else applyRepair();break;
   case Loot::Seal:creditSeal(byGuest);break;
   case Loot::Crown:
    earnMarks(8);
    if(court.floor==runFinalFloor&&!runWon){runWon=true;g.mode=7;}
    else g.mode=5;
    break;
  }
  drops[i]=drops.back();drops.pop_back();
  if(g.mode!=1)return;
 }
}
// The regent alternates a cut through the player's file with a committed
// slide along a queen's line. The final marked tile is the slide destination.
static bool regentSlide(){return court.regent()&&court.beat%2==0;}
static bool markRegentSlide(Unit& royal,vec2 player){
 auto origin=Dungeon::cell(royal.x,royal.z);
 int bestX=0,bestZ=0,bestSteps=0;float best=1e9f;
 for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){
  if(dx==0&&dz==0)continue;
  for(int n=1;n<=4;n++){
   int x=origin.x+dx*n,z=origin.z+dz*n;
   float wx=Dungeon::center(x),wz=Dungeon::center(z);
   if(!dungeon.clear(royal.x,royal.z,wx,wz,.30f))break;
   float distance=std::hypot(wx-player.x,wz-player.y);
   if(distance<best){best=distance;bestX=dx;bestZ=dz;bestSteps=n;}
  }
 }
 if(!bestSteps)return false;
 court.target.push_back(origin);
 for(int n=1;n<=bestSteps;n++)court.target.push_back({origin.x+n*bestX,origin.z+n*bestZ});
 royal.ax=royal.x;royal.az=royal.z;
 return true;
}
static void markRegentCut(vec2 player){
 auto c=Dungeon::cell(player.x,player.y);
 bool horizontal=(court.beat%4)==1;
 // Across a one-file corridor, leave an escape along its length.
 bool openX=dungeon.open(c.x-1,c.z)||dungeon.open(c.x+1,c.z);
 bool openZ=dungeon.open(c.x,c.z-1)||dungeon.open(c.x,c.z+1);
 if(!openZ)horizontal=false;
 if(!openX)horizontal=true;
 court.target.push_back(c);
 for(int sign:{-1,1})for(int n=1;n<=3;n++){
  int x=c.x+(horizontal?n*sign:0),z=c.z+(horizontal?0:n*sign);
  if(!dungeon.open(x,z))break;
  court.target.push_back({x,z});
 }
}
static bool knightLeap(){return court.hollowKnight()&&court.beat%2==1;}
static bool royalRush(){return regentSlide()||knightLeap();}
static float royalStrikeTime(){return knightLeap()?.48f:regentSlide()?.36f:.26f;}

static void markGatekeeper(Dungeon::Cell at){
 // The marked bars leave a perpendicular escape. Use the clear axis in a corridor.
 constexpr int axes[2][2]={{0,1},{1,0}};
 int axis=court.beat%2,dx=axes[axis][0],dz=axes[axis][1];
 if(!dungeon.open(at.x+dx,at.z+dz)&&!dungeon.open(at.x-dx,at.z-dz))std::swap(dx,dz);
 for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x){
  if(x*dz==z*dx&&(x||z))continue;
  if(dungeon.open(at.x+x,at.z+z))court.target.push_back({at.x+x,at.z+z});
 }
}

static bool markKnight(Unit& king,vec2 player){
 auto from=Dungeon::cell(king.x,king.z);
 auto end=from;
 float nearest=1e9f;
 for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x){
  if(std::abs(x*z)!=2||!dungeon.open(from.x+x,from.z+z))continue;
  float wx=Dungeon::center(from.x+x),wz=Dungeon::center(from.z+z);
  if(!dungeon.clear(king.x,king.z,wx,wz,.30f))continue;
  float distance=std::hypot(wx-player.x,wz-player.y);
  if(distance<nearest){nearest=distance;end={from.x+x,from.z+z};}
 }
 if(nearest==1e9f)return false;
 for(auto d:{Dungeon::Cell{-1,0},{1,0},{0,-1},{0,1}}){
  if(dungeon.open(end.x+d.x,end.z+d.z))court.target.push_back({end.x+d.x,end.z+d.z});
 }
 court.target.push_back(end);
 king.ax=king.x;king.az=king.z;
 return true;
}

static void markBoard(Unit& king,vec2 player={g.x,g.z}){
 auto c=Dungeon::cell(player.x,player.y);court.target.clear();++court.beat;
 if(court.gatekeeper()){
  markGatekeeper(c);court.warning=king.hp<=court.kingHealth*.5f?.99f:1.24f;return;
 }
 if(knightLeap()){
  if(markKnight(king,player)){court.warning=.85f;return;}
  ++court.beat;
 }
 if(court.regent()){
  bool slide=regentSlide();
  if(slide&&!markRegentSlide(king,player)){++court.beat;slide=false;}
  if(!slide)markRegentCut(player);
  court.warning=(slide?.92f:1.04f)-(king.hp<=court.kingHealth*.5f?.16f:0);
  return;
 }
 bool diagonal=court.beat%2==0;int reach=king.hp<=court.kingHealth*.5f?2:1;
 for(int z=-reach;z<=reach;z++)for(int x=-reach;x<=reach;x++){
  if(diagonal?std::abs(x)!=std::abs(z):x!=0&&z!=0)continue;
  int X=c.x+x,Z=c.z+z;
  if(dungeon.open(X,Z)&&dungeon.clear(player.x,player.y,Dungeon::center(X),Dungeon::center(Z),.03f))
   court.target.push_back({X,Z});
 }
 court.warning=reach==2?.82f:1.04f;
}
static bool onRoyalMark(vec2 position){
 auto rook=Dungeon::cell(position.x,position.y);
 return std::any_of(court.target.begin(),court.target.end(),[&](Dungeon::Cell mark){return rook.x==mark.x&&rook.z==mark.z;});
}
static void hitRoyalMarks(const Unit& king){
 if(onRoyalMark({g.x,g.z}))hurtRook(king.x,king.z,2);
 if(coopActive&&guestRook.hp>0&&onRoyalMark(partnerPosition()))hurtPartner(king.x,king.z,2);
}
static void stepKing(Unit &king,float dt,bool sight,float dist,vec2 player){
 if(king.wait>0){
  if(king.wait>royalTouchdown&&king.wait-dt<=royalTouchdown){
   strikeFloor({king.x,king.z},1.95f);
   emitBurst(BurstKind::Dust,king.x,.08f,king.z);
  }
  king.wait=std::max(0.f,king.wait-dt);
  if(king.wait==0){
   emitBurst(BurstKind::Royal,king.x,.42f,king.z);
   if(court.arbiter())g.mode=6;
  }
  return;
 }
 king.stun=std::max(0.f,king.stun-dt);
 bool resting=court.warning>0||court.strike>0;
 if(court.warning>0){
  court.warning-=dt;if(court.warning<=0)court.strike=royalStrikeTime();
 }
 if(court.strike>0){
  if(royalRush()&&!court.target.empty()){
   auto end=court.target.back();
   float t=std::clamp(1.f-(court.strike-dt)/royalStrikeTime(),0.f,1.f);
   float ease=t*t*(3-2*t);
   king.x=king.ax+(Dungeon::center(end.x)-king.ax)*ease;
   king.z=king.az+(Dungeon::center(end.z)-king.az)*ease;
   if(knightLeap()){
    king.y=std::sin(t*3.14159265f)*1.5f;
    if(t>=1.f){king.y=0;strikeFloor({king.x,king.z},1.56f);hitRoyalMarks(king);}
   }else{
    if(std::hypot(king.x-g.x,king.z-g.z)<.83f)hurtRook(king.x,king.z,2);
    if(coopActive&&guestRook.hp>0&&glm::distance(vec2(king.x,king.z),partnerPosition())<.83f)
     hurtPartner(king.x,king.z,2);
   }
  }else hitRoyalMarks(king);
  court.strike-=dt;
  if(court.strike<=0){court.target.clear();court.timer=court.gatekeeper()?2.25f:royalRush()?2.10f:(king.hp<=court.kingHealth*.5f?1.25f:1.8f);}
 }
 if(resting)return;
 court.timer-=dt*(bossCursed()&&!armoredCourt()?1.5f:1.f);
 if(sight&&dist<(court.regent()||court.hollowKnight()?6.8f:5.3f)&&court.timer<=0){markBoard(king,player);return;}
 vec2 target=sight&&dungeon.clear(king.x,king.z,player.x,player.y,.32f)?player:dungeon.next(king.x,king.z);
 vec2 delta=target-vec2(king.x,king.z);float d=glm::length(delta);
 if(d>.04f&&dist>.85f){float speed=king.hp<=court.kingHealth*.5f?1.35f:1.10f;
  move(king.x,king.z,delta.x/d*speed*dt,delta.y/d*speed*dt,.30f);}
 if(g.hp>0&&std::hypot(king.x-g.x,king.z-g.z)<.95f&&dungeon.clear(king.x,king.z,g.x,g.z,.09f))
  hurtRook(king.x,king.z,1);
 if(coopActive&&guestRook.hp>0&&glm::distance(partnerPosition(),vec2(king.x,king.z))<.95f&&
    dungeon.clear(king.x,king.z,guestRook.x,guestRook.z,.09f))hurtPartner(king.x,king.z,1);
}
