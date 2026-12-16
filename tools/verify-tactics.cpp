#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>
#include <limits>
#include <cstdio>

static void districtRun(unsigned seed,int floor=4,Route route=Route::Regular){
 start(Hammer,seed);night.campaign=1;court.floor=floor-1;
 advanceFloor(route);court.arrival=0;night.event=Disturbance::Quiet;
}
static void reloadField(){
 auto bytes=captureRun();assert(unpack(bytes,false));
 start(Chair,333);assert(unpack(bytes,true));
}
static Unit& put(int i,int kind,vec2 p,int hp=8){
 auto& u=units[i];u={};u.kind=kind;u.x=p.x;u.z=p.y;u.maxHp=u.hp=hp;
 if(kind==1)u.phase=-1;
 return u;
}
static void tactics(){
 districtRun(6,2);
 auto& bishop=put(0,1,{0,-3});auto& pawn=put(1,0,{0,-2});
 put(2,1,{.45f,-3});planScreens();
 assert(screens[1].formed&&screens[0].partner==2&&!screens[2].partner);
 bishop.wind=.45f;reloadField();
 assert(screens[1].formed);
 damage(bishop,1,0,-1,4,.5f,false,false,Cards);
 assert(pawn.hp==7&&bishop.hp==8);
 assert(!screens[1].partner&&bishop.wind==0&&bishop.stun>=.75f&&bishop.wait>0);
 pawn.stun=pawn.y=0;pawn.x=1;planScreens();
 assert(!screens[1].formed);
 bishop.stun=0;pawn.x=0;planScreens();
 assert(screens[1].formed);
 damage(pawn,99,1,0,0,0,false,true);
 assert(bishop.stun>0&&!screens[1].partner);
 auto& rook=put(3,2,{2,-1});
 auto& knight=put(4,3,{-2.4f,0});
 auto plan=[](int i){return approach(i,{},{},{},glm::length(pieceAt(units[i])));};
 assert(!plan(3).ready&&plan(3).target.y==0);
 rook.z=0;assert(plan(3).ready);
 assert(!plan(4).ready&&std::abs(plan(4).target.y)>1);
 knight.z=1.2f;assert(plan(4).ready);
 night.event=Disturbance::Mutiny;night.age=3;
 planScreens();assert(!tacticsActive());
}
static void falling(){
 districtRun(99,2,Route::Foundry);
 size_t index=0;
 for(;index<fixtureCount;index++)if(wallFixtures()[index].score!=-1000)break;
 assert(index<fixtureCount);const WallBay b=wallFixtures()[index];
 auto& victim=put(5,2,b.center+b.inward*1.35f);
 auto& safe=put(6,0,b.center+b.inward*2.7f);
 auto where=b.center+b.inward*.42f;
 hitScenery(where,.58f,false);assert(field.fall[index]>0);
 stepFalls(.23f);assert(victim.hp==8);
 reloadField();assert(field.fall[index]>.3f);
 balance::floor={};balance::recording=true;
 stepFalls(.14f);assert(victim.hp==5&&victim.stun>0&&safe.hp==8);
 assert(balance::floor.damage[7]==3&&balance::floor.enemyCombat[balance::SentryEnemy][0]==3);
 hitScenery(where,.58f,false);stepFalls(.7f);assert(victim.hp==5);
 balance::recording=false;
 auto& a=put(0,2,{0,-1});auto& c=put(1,0,{0,0});auto& d=put(2,0,{0,1});
 auto& e=put(3,0,{0,2});
 conduct(a,{0,-1},true);
 assert(a.hp==8&&c.hp==6&&d.hp==7&&e.hp==8);
 advanceFloor();assert(field.fall[index]==0&&!discharges[0].life);
}
static void delivery(){
 int samples=0,compact=0;
 for(int seed=1;seed<=512;seed++){
  districtRun(seed,4,Route(seed%5));
  const auto& road=convoyRoad();
  assert(delivering()&&road.length>20&&road.at(0)!=road.at(road.length));
  assert(glm::length(road.lever)>1&&dungeon.fits(road.lever.x,road.lever.y,.35f));
  compact+=road.narrow;
  for(float t=0;t<road.length;t+=.13f){
   vec2 p=road.at(t),f=road.tangent(t),s(-f.y,f.x);
   for(float w:{-.52f,.52f})for(float l:{-.82f,.82f}){
    vec2 v=p+(s*w+f*l)*(road.narrow?.68f:1.f);
    assert(dungeon.fits(v.x,v.y,.003f));samples++;
   }
  }
  for(int i=0;i<5;i++)assert(crew(i)&&dungeon.fits(units[i].x,units[i].z,.28f));
  if(seed<=32){
   stepConvoy(.35f);auto p=road.at(field.travelled);auto lever=road.lever;reloadField();
   assert(delivering()&&convoyRoad().at(field.travelled)==p&&convoyRoad().lever==lever);
  }
 }
 fprintf(stderr,"%d swept corner samples, %d compact wagons in 512 districts\n",samples,compact);
 districtRun(88);
 auto direction=convoyRoad().tangent(field.travelled+yokeLead);
 vec2 head=pieceAt(units[0])+direction,side=pieceAt(units[0])+vec2(direction.y,-direction.x);
 g.x=head.x;g.z=head.y;
 int hp=units[0].hp;
 damage(units[0],3,0,0,0,0,false,false,Cards);assert(units[0].hp==hp-1);
 g.x=side.x;g.z=side.y;
 damage(units[0],3,0,0,0,0,false,false,Cards);assert(units[0].hp==hp-4);
 g.x=g.z=0;
 auto& road=convoyRoad();
 strikeSwitch(road.lever,.3f);assert(field.cut);
 field.travelled=road.crossing-.01f;stepConvoy(.02f);
 assert(field.braked==5);reloadField();assert(field.braked==5&&field.cut);
 units[1].hp=0;int before=marks;stepConvoy(.1f);
 assert(field.delivery==Delivery::Intercepted&&marks==before+convoyPay);
 reloadField();stepConvoy(.1f);summonKing();
 assert(!plated()&&marks==before+convoyPay);
 districtRun(11);
 auto lever=convoyRoad().lever;
 hitScenery(lever,1.f,false);assert(!field.cut);
 g.x=lever.x;g.z=lever.y;stepConvoy(.01f);assert(field.cut);
 field.travelled=convoyRoad().crossing-.01f;stepConvoy(.02f);
 for(int j=0;j<302;j++)stepConvoy(1.f/60);
 assert(!field.braked&&delivering());units[0].hp=0;stepConvoy(.05f);assert(delivering());
 districtRun(17);
 units[1].hp=0;stepConvoy(.05f);assert(delivering());
 units[0].hp=0;stepConvoy(.05f);
 assert(!delivering()&&marks==convoyPay);
 advanceFloor();assert(field.delivery==Delivery::None);
 districtRun(17);units[0].hp=units[1].hp=0;summonKing();
 assert(!plated()&&marks==convoyPay);
 districtRun(33);
 field.travelled=convoyRoad().length-.02f;stepConvoy(.1f);
 assert(field.delivery==Delivery::Escaped&&marks==0);
 reloadField();summonKing();assert(plated());reloadField();assert(plated());
 auto& boss=units[kingSlot];boss.wait=0;const int base=court.kingHealth-field.plate;
 damage(boss,field.plate,0,0,0,0);assert(!plated()&&boss.hp==base);
 reloadField();assert(!plated());
 districtRun(14);
 auto data=captureRun();
 FieldState corrupt=field;corrupt.travelled=std::numeric_limits<float>::quiet_NaN();
 std::memcpy(data.data()+data.size()-sizeof corrupt,&corrupt,sizeof corrupt);
 uint32_t hash=digest(data);std::memcpy(data.data()+8,&hash,sizeof hash);
 assert(!unpack(data,false));
}
int main(){
 sound=false;
 tactics();falling();delivery();
 coopActive=true;districtRun(23);
 assert(!fieldEnabled()&&!delivering()&&field.delivery==Delivery::None);
 coopActive=false;start(Chair,71);
 assert(!fieldEnabled()&&!screens[0].partner);
 puts("Formation interrupts, machinery, telemetry, delivery, armour, save and co-op gates passed.");
}
