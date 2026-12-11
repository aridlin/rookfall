#pragma once

// Actions share a layout across both competitive modes and their input devices.
enum MatchAction { MatchLeft, MatchRight, MatchUp, MatchDown, MatchPrimary, MatchSecondary, MatchChange, MatchExtra };
struct MatchInput {
 unsigned held=0, pressed=0;
 vec2 stick{};
 void key(int action,bool down){
  unsigned bit=1u<<action;
  if(down){pressed|=bit&~held;held|=bit;}
  else held&=~bit;
 }
 bool hit(int action)const{return (pressed&(1u<<action))!=0;}
 vec2 movement()const{
  return stick+vec2(float((held>>MatchRight)&1u)-float((held>>MatchLeft)&1u),
   float((held>>MatchDown)&1u)-float((held>>MatchUp)&1u));
 }
};
static std::array<MatchInput,2> matchInputs;
static float matchAccumulator=0;

enum DuelRoleId { DuelSentry, DuelBishop, DuelPin, DuelHopper, DuelPawn, DuelKing };
struct DuelRole {const char* name;const char* attack;int kind,damage;float speed,wait;};
static constexpr DuelRole duelRoles[]={
 {"SENTRY","STRAIGHT RAM",2,2,3.8f,3.8f},
 {"BISHOP","DIAGONAL DASH",1,1,4.0f,2.8f},
 {"PIN BISHOP","PINNING SHOT",1,2,3.7f,3.1f},
 {"HOPPER","LEAP AND LAND",3,2,4.1f,3.4f},
 {"PAWN","CLOSE-RANGE BUMP",0,1,4.8f,.55f},
 {"IRON KING","MARK AND STRIKE",4,2,3.35f,2.9f}
};
static bool duelRush(int role){return role==DuelSentry||role==DuelBishop||role==DuelHopper;}
static float duelWind(int role){
 if(role==DuelPawn)return .12f;
 if(role==DuelKing)return 1.04f;
 return enemyWind(duelRoles[role].kind,role==DuelPin,false);
}
static float duelStrike(int role){
 if(role==DuelPawn)return .12f;
 if(role==DuelKing)return .26f;
 return enemyBurst(duelRoles[role].kind,role==DuelPin,false);
}
static float duelReach(int role){
 Unit unit{};unit.kind=float(duelRoles[role].kind);
 if(role==DuelPin)return pinRange(unit);
 if(role==DuelPawn)return .89f;
 return chargeRange(unit);
}
static constexpr vec2 duelLimit(4.75f,2.62f);
struct DuelPlayer {
 vec2 position{},facing{},attackDirection{},origin{},target{};
 int role=0,hp=5,rounds=0;
 float wind=0,strike=0,cooldown=0,dash=0,dashCooldown=0,hit=0,recover=0;
 bool ready=false,connected=false,diagonal=false;
};
static bool duelKingMark(vec2 tile,bool diagonal){
 return glm::length(tile)<=1.5f&&(diagonal?std::abs(tile.x)==std::abs(tile.y):tile.x==0||tile.y==0);
}
struct DuelMatch {
 std::array<DuelPlayer,2> players;
 float time=45,between=0;
 int winner=-1;
 bool running=false;

 void newRound(){
  for(int side=0;side<2;++side){
   auto& actor=players[side];
   int role=actor.role,rounds=actor.rounds;
   actor={};
   actor.role=role;actor.rounds=rounds;
   actor.position={side?3.f:-3.f,0};
   actor.facing={side?-1.f:1.f,0};
   actor.diagonal=true;
  }
  running=true;time=45;between=0;
 }
 static void startAttack(DuelPlayer& actor,vec2 rival){
  const auto& role=duelRoles[actor.role];
  actor.origin=actor.position;
  actor.attackDirection=duelRush(actor.role)?enemyChargeDirection(role.kind,actor.facing):actor.facing;
  float reach=duelReach(actor.role);
  if(duelRush(actor.role))reach=std::min(reach,enemyRushSpeed(role.kind,false)*duelStrike(actor.role));
  actor.target=glm::clamp(actor.origin+actor.attackDirection*reach,-duelLimit,duelLimit);
  if(actor.role==DuelKing){actor.target=glm::round(rival);actor.diagonal=!actor.diagonal;}
  actor.connected=false;
  actor.wind=duelWind(actor.role);actor.cooldown=role.wait;
 }
 void step(float dt){
  if(winner>=0)return;
  if(!running){
   for(int side=0;side<2;++side){
    auto& actor=players[side];const auto& input=matchInputs[side];
    if(input.hit(MatchChange)){actor.role=(actor.role+1)%std::size(duelRoles);actor.ready=false;}
    if(input.hit(MatchPrimary))actor.ready=!actor.ready;
   }
   if(players[0].ready&&players[1].ready)newRound();
   return;
  }
  if(between>0){between-=dt;if(between<=0)newRound();return;}
  std::array<vec2,2> previous;
  std::array<bool,2> active{},landing{};
  for(int side=0;side<2;++side){
   auto& actor=players[side];const auto& input=matchInputs[side];const auto& role=duelRoles[actor.role];
   previous[side]=actor.position;
   actor.cooldown=std::max(0.f,actor.cooldown-dt);actor.dashCooldown=std::max(0.f,actor.dashCooldown-dt);
   actor.hit=std::max(0.f,actor.hit-dt);actor.recover=std::max(0.f,actor.recover-dt);
   vec2 movement=input.movement();
   bool available=actor.wind<=0&&actor.strike<=0&&actor.recover<=0;
   if(movement!=vec2(0)){
    movement=glm::normalize(movement);
    if(available&&actor.dash<=0)actor.facing=movement;
   }
   if(available&&input.hit(MatchSecondary)&&actor.dashCooldown<=0){
    actor.dash=.15f;actor.dashCooldown=1.f;
   }
   if(available&&input.hit(MatchPrimary)&&actor.cooldown<=0&&actor.dash<=0){
    startAttack(actor,players[1-side].position);available=false;
   }
   if(actor.wind>0){
    actor.wind=std::max(0.f,actor.wind-dt);
    if(actor.wind==0)actor.strike=duelStrike(actor.role);
   }
   if(actor.strike>0){
    active[side]=true;
    actor.strike=std::max(0.f,actor.strike-dt);
    landing[side]=actor.strike==0;
    if(duelRush(actor.role)){
     float percent=1-actor.strike/duelStrike(actor.role);
     actor.position=glm::mix(actor.origin,actor.target,percent);
     if(landing[side]&&actor.role==DuelSentry)actor.recover=.54f;
    }
   }else if(available){
    vec2 velocity=actor.dash>0?actor.facing*11.f:movement*role.speed;
    actor.position=glm::clamp(actor.position+velocity*dt,-duelLimit,duelLimit);
   }
   actor.dash=std::max(0.f,actor.dash-dt);
  }

  for(int side=0;side<2;++side){
   auto& actor=players[side];auto& rival=players[1-side];
   if(!active[side]||actor.connected||rival.dash>0)continue;
   bool struck=false;
   if(actor.role==DuelKing){
    struck=duelKingMark(glm::round(rival.position)-actor.target,actor.diagonal);
   }else if(actor.role==DuelHopper){
    struck=landing[side]&&glm::distance(actor.position,rival.position)<.70f;
   }else if(duelRush(actor.role)){
    vec2 traveled=actor.position-previous[side],toRival=rival.position-previous[side];
    float length=glm::dot(traveled,traveled);
    float at=length>.00001f?std::clamp(glm::dot(toRival,traveled)/length,0.f,1.f):0.f;
    struck=glm::length(toRival-traveled*at)<.59f;
   }else{
    vec2 delta=rival.position-actor.origin;
    float along=glm::dot(delta,actor.attackDirection);
    float across=std::abs(delta.x*actor.attackDirection.y-delta.y*actor.attackDirection.x);
    Unit pin{};pin.kind=1;
    struck=along>=-.10f&&along<=duelReach(actor.role)&&across<=(actor.role==DuelPin?pinWidth(pin):.55f);
   }
   if(struck){
    rival.hp=std::max(0,rival.hp-duelRoles[actor.role].damage);rival.hit=.29f;actor.connected=true;
   }
  }
  time=std::max(0.f,time-dt);
  if(players[0].hp>0&&players[1].hp>0&&time>0)return;
  if(players[0].hp!=players[1].hp){
   int roundWinner=players[1].hp>players[0].hp;
   if(++players[roundWinner].rounds==3)winner=roundWinner;
  }
  between=2.2f;
 }
};
static DuelMatch duel;

struct TowerType {const char* name;const char* ability;int price,damage;float range,period;};
static constexpr TowerType towers[]={
 {"PAWN","QUICK JABS",38,1,1.41f,.42f},
 {"BISHOP","SLOWS CHECKERS",72,1,2.18f,.76f},
 {"ROOK","PIERCING FILE",94,2,2.67f,.95f},
 {"KNIGHT","SPLASH STRIKE",118,2,1.90f,1.09f},
 {"QUEEN","FAST LONG RANGE",163,2,3.20f,.52f},
 {"KING","NEARBY TOWERS FIRE FASTER",110,0,1.74f,0.f}
};
struct CheckerType {const char* name;int price,hp,bounty;float speed;int count,income;};
static constexpr CheckerType checkers[]={
 {"SCOUT",24,2,2,2.18f,4,2},
 {"STACK",52,5,4,1.36f,3,4},
 {"CROWN",92,10,7,1.52f,2,7}
};
static constexpr int boardWidth=7,boardHeight=6;
static constexpr int laneX=boardWidth;
static constexpr std::array<vec2,8> checkerPath={vec2(-1,1),vec2(2,1),vec2(2,4),vec2(4,4),
 vec2(4,1),vec2(6,1),vec2(6,4),vec2(laneX,4)};
static constexpr float pathLength=17.f;

static vec2 checkerPosition(float distance){
 for(size_t i=1;i<checkerPath.size();++i){
  vec2 step=checkerPath[i]-checkerPath[i-1];
  float length=std::abs(step.x)+std::abs(step.y);
  if(distance<=length)return checkerPath[i-1]+step*(distance/length);
  distance-=length;
 }
 return checkerPath.back();
}
static bool checkerRoad(int x,int y){
 for(size_t i=1;i<checkerPath.size();++i){
  vec2 lo=glm::min(checkerPath[i],checkerPath[i-1]),hi=glm::max(checkerPath[i],checkerPath[i-1]);
  if(x>=lo.x&&x<=hi.x&&y>=lo.y&&y<=hi.y)return true;
 }
 return false;
}

struct LaneTower {int kind=0,level=0;float cooldown=0,fire=0;vec2 target{};};
struct LaneChecker {float along=0,slow=0;int hp=0,kind=0;};
struct Lane {
 std::array<LaneTower,boardWidth*boardHeight> tower;
 std::vector<LaneChecker> checker;
 int x=1,y=2,style=0,send=0,cash=112,income=18,lives=20;
 float sendWait=0,notice=0;
 const char* message=nullptr;
 void note(const char* text){message=text;notice=1.35f;}
 void build(){
  if(checkerRoad(x,y)){note("TRACK TILE");return;}
  auto& at=tower[y*boardWidth+x];
  if(at.level>=3){note("MAX LEVEL");return;}
  int cost=at.level?towers[at.kind].price*at.level:towers[style].price;
  if(cash<cost){note("NEED MORE ZŁOTY");return;}
  cash-=cost;
  if(!at.level)at.kind=style;
  ++at.level;note(at.level==1?"TOWER BUILT":"TOWER UPGRADED");
 }
 void addBatch(int kind,int count,int armor=0){
  // Limited batches keep drawing and targeting cheap on both sides.
  if(checker.size()+count>132)return;
  for(int i=0;i<count;++i)checker.push_back({-.36f*i,0,checkers[kind].hp+armor,kind});
 }
 void trySend(Lane& opponent){
  auto& parcel=checkers[send];
  if(sendWait>0||opponent.checker.size()+parcel.count>132){note("LANE BUSY");return;}
  if(cash<parcel.price){note("NEED MORE ZŁOTY");return;}
  cash-=parcel.price;income=std::min(70,income+parcel.income);sendWait=.72f;
  opponent.addBatch(send,parcel.count);note("CHECKERS SENT");
 }
 void step(float dt){
  notice=std::max(0.f,notice-dt);sendWait=std::max(0.f,sendWait-dt);
  for(auto& unit:checker){
   if(unit.hp<=0)continue;
   unit.slow=std::max(0.f,unit.slow-dt);
   unit.along+=dt*checkers[unit.kind].speed*(unit.slow>0?.58f:1.f);
   if(unit.along>=pathLength){lives=std::max(0,lives-(unit.kind==2?2:1));unit.hp=0;}
  }
  for(size_t i=0;i<tower.size();++i){
   auto& fighter=tower[i];
   if(!fighter.level||fighter.kind==5)continue;
   fighter.fire=std::max(0.f,fighter.fire-dt);fighter.cooldown-=dt;
   if(fighter.cooldown>0)continue;
   const auto& type=towers[fighter.kind];
   vec2 from(float(i%boardWidth),float(i/boardWidth));
   float range=type.range+.19f*(fighter.level-1);
   LaneChecker* target=nullptr;
   for(auto& unit:checker){
    if(unit.hp<=0||unit.along<0||(target&&unit.along<=target->along))continue;
    if(glm::distance(from,checkerPosition(unit.along))<=range)target=&unit;
   }
   if(!target)continue;
   fighter.target=checkerPosition(target->along);
   float boost=1.f;
   for(size_t other=0;other<tower.size();++other){
    const auto& crown=tower[other];
    if(!crown.level||crown.kind!=5)continue;
    vec2 position(float(other%boardWidth),float(other/boardWidth));
    if(glm::distance(from,position)<=towers[5].range+.24f*(crown.level-1))
     boost=std::min(boost,.84f-.07f*(crown.level-1));
   }
   fighter.cooldown=type.period*(1.f-.12f*(fighter.level-1))*boost;
   fighter.fire=.12f;
   int power=type.damage+fighter.level-1;
   auto hit=[&](LaneChecker& unit,int damage){
    unit.hp-=damage;
    if(unit.hp<=0)cash=std::min(9999,cash+checkers[unit.kind].bounty);
   };
   if(fighter.kind==1)target->slow=.84f+.23f*(fighter.level-1);
   hit(*target,power);
   if(fighter.kind==2||fighter.kind==3)for(auto& unit:checker){
    if(&unit==target||unit.hp<=0||unit.along<0)continue;
    vec2 position=checkerPosition(unit.along);
    if(fighter.kind==3){
     if(glm::distance(position,fighter.target)<.87f)hit(unit,power);
    }else{
     vec2 ray=fighter.target-from,to=position-from;
     float length=glm::length(ray);
     if(length>.01f&&glm::dot(ray,to)>0&&glm::length(to)<=range&&
        std::abs(ray.x*to.y-ray.y*to.x)<.22f*length)hit(unit,std::max(1,power-1));
    }
   }
  }
  checker.erase(std::remove_if(checker.begin(),checker.end(),[](const LaneChecker& unit){return unit.hp<=0;}),checker.end());
 }
};
struct CheckerMatch {
 std::array<Lane,2> lane;
 float clock=0,payout=4,wave=8;
 int round=0,winner=-1;
 void step(float dt){
  if(winner>=0)return;
  clock+=dt;payout-=dt;wave-=dt;
  if(payout<=0){payout+=4.f;for(auto& board:lane)board.cash=std::min(9999,board.cash+board.income);}
  if(wave<=0){
   ++round;wave+=std::max(4.f,10.f-.28f*round);
   int kind=round%3==0?std::min(2,round/3):0;
   for(auto& board:lane)board.addBatch(kind,std::min(14,3+round),round/5);
  }
  for(int side=0;side<2;++side){
   auto& board=lane[side];const auto& input=matchInputs[side];
   board.x=std::clamp(board.x+int(input.hit(MatchRight))-int(input.hit(MatchLeft)),0,boardWidth-1);
   board.y=std::clamp(board.y+int(input.hit(MatchDown))-int(input.hit(MatchUp)),0,boardHeight-1);
   if(input.hit(MatchChange))board.style=(board.style+1)%std::size(towers);
   if(input.hit(MatchExtra))board.send=(board.send+1)%std::size(checkers);
   if(input.hit(MatchPrimary))board.build();
   if(input.hit(MatchSecondary))board.trySend(lane[1-side]);
  }
  for(auto& board:lane)board.step(dt);
  if(lane[0].lives==0||lane[1].lives==0)winner=lane[0].lives==lane[1].lives?2:int(lane[1].lives>0);
 }
};
static CheckerMatch checkerBattle;
