#pragma once
struct MintState {
 float charge=0, warning=0;
 int strokes=0, cleared=0, brass=0;
};
static MintState mint;
static vec2 mintCenter;
static bool mintTurned;
static float mintStrike=0, mintReceipt=0;
static constexpr float mintHold=5.f, mintTell=.95f, mintHalf=1.22f;
static constexpr int mintPayout=4;

static void placeMint(){
 unsigned mix=court.seed*2654435761u;
 auto cell=dungeon.roomWith(Dungeon::Role::Mint).center;
 if(!dungeon.authored){
  // Pick from the two closest side chambers by actual corridor distance.
  // generate() has already built a flow field from the central room.
  std::array<int,4> sides={1,3,5,7};
  auto distance=[](int room){auto c=dungeon.rooms[room].center;return dungeon.distance[Dungeon::index(c.x,c.z)];};
  std::stable_sort(sides.begin(),sides.end(),[&](int a,int b){return distance(a)<distance(b);});
  cell=dungeon.rooms[sides[mix>>31]].center;
 }
 mintCenter={Dungeon::center(cell.x),Dungeon::center(cell.z)};
 mintTurned=((mix>>28)&1)!=0;
 mintStrike=mintReceipt=0;
}
static vec2 mintLocal(float x,float z){
 vec2 p=vec2(x,z)-mintCenter;
 return mintTurned?vec2(-p.y,p.x):p;
}
static int mintSide(){
 return (mint.strokes+int(court.seed&1u))%2==0?1:-1;
}
static void stepMint(float dt){
 mintReceipt=std::max(0.f,mintReceipt-dt);
 mintStrike=std::max(0.f,mintStrike-dt);
 if(mint.cleared)return;
 vec2 p=mintLocal(g.x,g.z);
 bool onPlate=g.hp>0&&std::abs(p.x)<=mintHalf&&std::abs(p.y)<=mintHalf;
 vec2 ally=mintLocal(guestRook.x,guestRook.z);
 bool allyOnPlate=coopActive&&guestRook.hp>0&&std::abs(ally.x)<=mintHalf&&std::abs(ally.y)<=mintHalf;
 if(mint.warning>0){
  mint.warning=std::max(0.f,mint.warning-dt);
  if(mint.warning==0){
   mintStrike=.22f;
   if(onPlate&&p.x*mintSide()>=0)hurtRook(mintCenter.x,mintCenter.y,2,5);
   if(allyOnPlate&&ally.x*mintSide()>=0)hurtPartner(mintCenter.x,mintCenter.y,2,5);
  }
 }
 if(g.mode!=1)return;
 const float rate=std::max(onPlate?1.f+.30f*ranks[MintDies]:-.65f,allyOnPlate?guestMintRate():-.65f);
 mint.charge=std::clamp(mint.charge+dt*rate,0.f,mintHold);
 if(mint.strokes<2&&mint.charge>=(mint.strokes==0?.65f:2.85f)){
  ++mint.strokes;mint.warning=mintTell;addUnit();
  if(court.floor>=3)addUnit();
 }
 if(mint.charge>=mintHold){
  mint.cleared=1;mint.brass+=mintPayout;mintReceipt=2.f;
 }
}
