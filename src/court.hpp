#pragma once
static constexpr int legacyFinalFloor=5, maximumDifficulty=20;
static constexpr int campaignLength(int difficulty){return 8+(difficulty>=4)+(difficulty>=8);}
static_assert(campaignLength(0)==8&&campaignLength(3)==8&&campaignLength(4)==9&&campaignLength(7)==9&&campaignLength(8)==10&&campaignLength(maximumDifficulty)==10);
static int runFinalFloor=campaignLength(0);
static int runDifficulty=0;
static bool runWon=false;

enum class Loot { Shard, Repair, Seal, Crown };
struct Drop { Loot type; float x,z,age; int value; };
static std::vector<Drop> drops;
// The item age already follows play time and is stored with each drop.
static constexpr float guideArrowDelay=30.f, guideLineDelay=60.f;
static const Drop* overdueObjective(){
 const Drop* best=nullptr;
 int bestDistance=0,bestPriority=-1;
 for(const auto& drop:drops){
  if(drop.age<guideArrowDelay||(drop.type!=Loot::Seal&&drop.type!=Loot::Crown))continue;
  auto at=Dungeon::cell(drop.x,drop.z);
  if(!dungeon.open(at.x,at.z))continue;
  int distance=dungeon.distance[Dungeon::index(at.x,at.z)];
  if(distance<0)continue;
  int priority=(drop.type==Loot::Crown?2:0)+int(drop.age>=guideLineDelay);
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
 int bossPhase()const{return summoned?int(units[kingSlot].phase):floor==runFinalFloor?-4:-(floor-1)%5;}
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
 int maxHP()const{return 6+2*vitality;}
};
static Court court;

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
 if(type==Loot::Repair&&std::any_of(drops.begin(),drops.end(),[](const Drop& d){return d.type==Loot::Repair;}))return;
 drops.push_back({type,x,z,0,value});
}
static void hurtRook(float x,float z,int amount){
 if(g.inv>0||g.hp<=0)return;
 g.inv=1.1f;
 if((ranks[Plating]||hasRelic(QuietBell))&&guardTimer<=0){guardTimer=9.f-2.f*ranks[Grounding]-(ranks[Plating]&&hasRelic(QuietBell)?2.f:0.f);court.block=.52f;++court.blocked;emitBurst(BurstKind::Check,g.x,.73f,g.z);return;}
 emitBurst(BurstKind::Hurt,g.x,.79f,g.z,{g.x-x,g.z-z});
 court.lastLoss=std::min(amount,int(g.hp));
 g.hp-=court.lastLoss;court.hurt=.74f;++court.hits;
 if(hasRelic(CounterSpine)){
  emitBurst(BurstKind::Check,g.x,.45f,g.z);
  for(auto& unit:units){
   if(unit.hp<=0||unit.kind==4)continue;
   vec2 offset(unit.x-g.x,unit.z-g.z);float range=glm::length(offset);
   if(range<.01f||range>2.9f||!dungeon.clear(g.x,g.z,unit.x,unit.z,.03f))continue;
   unit.vx=offset.x/range*6;unit.vz=offset.y/range*6;
   unit.stun=std::max(.32f,unit.stun);unit.wind=unit.burst=0;
  }
 }
 vec2 delta(x-g.x,z-g.z);float d=glm::length(delta);
 court.bearingX=d>.01f?delta.x/d:0;court.bearingZ=d>.01f?delta.y/d:1;
 if(g.hp<=0)g.mode=3;
}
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
 king.phase=float(court.bossPhase());
 king.hp=king.maxHp=court.kingHealth;court.summoned=true;court.timer=1.6f;
 emitBurst(BurstKind::Royal,king.x,.42f,king.z);
 if(court.arbiter()){court.beat=0;g.mode=6;}
}
static void creditSeal(){
 earnMarks(hasRelic(CounterChit)?8:2);
 if(hasRelic(CounterLocket))g.hp=std::min(float(court.maxHP()),g.hp+1);
 if(++court.seals==court.quota())summonKing();
}
static void applyRepair(){
 g.hp=std::min(float(court.maxHP()),g.hp+1+ranks[PatchKit]+(g.hp<=2&&hasRelic(CounterTriage)?2:0));
}
static void gather(float dt){
 for(size_t i=0;i<drops.size();){
  auto &d=drops[i];d.age+=dt;
  bool crown=d.type==Loot::Crown,repair=d.type==Loot::Repair;
  if(d.age<(crown?.65f:.20f)||(repair&&g.hp>=court.maxHP())){++i;continue;}
  vec2 collector(g.x,g.z),where(d.x,d.z);
  if(coopActive&&glm::distance(partner.position,where)<glm::distance(collector,where)&&
     dungeon.clear(d.x,d.z,partner.position.x,partner.position.y,.03f))collector=partner.position;
  float dx=collector.x-d.x,dz=collector.y-d.z;
  float radius=crown?.86f:repair?.58f:(d.type==Loot::Seal?2.45f:2.f)+.7f*court.magnet+.60f*ranks[FieldCoil];
  if(std::abs(dx)>radius||std::abs(dz)>radius){++i;continue;}
  float dist=std::hypot(dx,dz);
  if(dist>radius||!dungeon.clear(d.x,d.z,collector.x,collector.y,.03f)){++i;continue;}
  if(!crown&&!repair&&dist>.48f){
   float step=std::min(dist,dt*7);d.x+=dx*step/dist;d.z+=dz*step/dist;++i;continue;
  }
  if(d.type!=Loot::Shard)emitBurst(repair?BurstKind::Repair:BurstKind::Royal,g.x,.34f,g.z);
  switch(d.type){
   case Loot::Shard:g.xp+=d.value;break;
   case Loot::Repair:applyRepair();break;
   case Loot::Seal:creditSeal();break;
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
static bool markRegentSlide(Unit& royal){
 auto origin=Dungeon::cell(royal.x,royal.z);
 int bestX=0,bestZ=0,bestSteps=0;float best=1e9f;
 for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){
  if(dx==0&&dz==0)continue;
  for(int n=1;n<=4;n++){
   int x=origin.x+dx*n,z=origin.z+dz*n;
   float wx=Dungeon::center(x),wz=Dungeon::center(z);
   if(!dungeon.clear(royal.x,royal.z,wx,wz,.30f))break;
   float distance=std::hypot(wx-g.x,wz-g.z);
   if(distance<best){best=distance;bestX=dx;bestZ=dz;bestSteps=n;}
  }
 }
 if(!bestSteps)return false;
 court.target.push_back(origin);
 for(int n=1;n<=bestSteps;n++)court.target.push_back({origin.x+n*bestX,origin.z+n*bestZ});
 royal.ax=royal.x;royal.az=royal.z;
 return true;
}
static void markRegentCut(){
 auto c=Dungeon::cell(g.x,g.z);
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

static bool markKnight(Unit& king){
 auto from=Dungeon::cell(king.x,king.z);
 auto end=from;
 float nearest=1e9f;
 for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x){
  if(std::abs(x*z)!=2||!dungeon.open(from.x+x,from.z+z))continue;
  float wx=Dungeon::center(from.x+x),wz=Dungeon::center(from.z+z);
  if(!dungeon.clear(king.x,king.z,wx,wz,.30f))continue;
  float distance=std::hypot(wx-g.x,wz-g.z);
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

static void markBoard(Unit& king){
 auto c=Dungeon::cell(g.x,g.z);court.target.clear();++court.beat;
 if(court.gatekeeper()){
  markGatekeeper(c);court.warning=king.hp<=court.kingHealth*.5f?.99f:1.24f;return;
 }
 if(knightLeap()){
  if(markKnight(king)){court.warning=.85f;return;}
  ++court.beat;
 }
 if(court.regent()){
  bool slide=regentSlide();
  if(slide&&!markRegentSlide(king)){++court.beat;slide=false;}
  if(!slide)markRegentCut();
  court.warning=(slide?.92f:1.04f)-(king.hp<=court.kingHealth*.5f?.16f:0);
  return;
 }
 bool diagonal=court.beat%2==0;int reach=king.hp<=court.kingHealth*.5f?2:1;
 for(int z=-reach;z<=reach;z++)for(int x=-reach;x<=reach;x++){
  if(diagonal?std::abs(x)!=std::abs(z):x!=0&&z!=0)continue;
  int X=c.x+x,Z=c.z+z;
  if(dungeon.open(X,Z)&&dungeon.clear(g.x,g.z,Dungeon::center(X),Dungeon::center(Z),.03f))
   court.target.push_back({X,Z});
 }
 court.warning=reach==2?.82f:1.04f;
}
static bool onRoyalMark(){
 auto rook=Dungeon::cell(g.x,g.z);
 auto other=Dungeon::cell(partner.position.x,partner.position.y);
 for(auto cell:court.target){
  if(rook.x==cell.x&&rook.z==cell.z)return true;
  if(coopActive&&partner.dash<=0&&other.x==cell.x&&other.z==cell.z)return true;
 }
 return false;
}
static void stepKing(Unit &king,float dt,bool sight,float dist){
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
    if(t>=1.f){king.y=0;if(onRoyalMark())hurtRook(king.x,king.z,2);}
   }else if(std::hypot(king.x-g.x,king.z-g.z)<.83f||
     (coopActive&&partner.dash<=0&&glm::distance(partner.position,vec2(king.x,king.z))<.83f))hurtRook(king.x,king.z,2);
  }else if(onRoyalMark())hurtRook(king.x,king.z,2);
  court.strike-=dt;
  if(court.strike<=0){court.target.clear();court.timer=court.gatekeeper()?2.25f:royalRush()?2.10f:(king.hp<=court.kingHealth*.5f?1.25f:1.8f);}
 }
 if(resting)return;
 court.timer-=dt;
 if(sight&&dist<(court.regent()||court.hollowKnight()?6.8f:5.3f)&&court.timer<=0){markBoard(king);return;}
 vec2 target=sight&&dungeon.clear(king.x,king.z,g.x,g.z,.32f)?vec2(g.x,g.z):dungeon.next(king.x,king.z);
 vec2 delta=target-vec2(king.x,king.z);float d=glm::length(delta);
 if(d>.04f&&dist>.85f){float speed=king.hp<=court.kingHealth*.5f?1.35f:1.10f;
  move(king.x,king.z,delta.x/d*speed*dt,delta.y/d*speed*dt,.30f);}
 if((sight&&dist<.95f)||(coopActive&&partner.dash<=0&&glm::distance(partner.position,vec2(king.x,king.z))<.95f&&
  dungeon.clear(king.x,king.z,partner.position.x,partner.position.y,.09f)))hurtRook(king.x,king.z,1);
}
