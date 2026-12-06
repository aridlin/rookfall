#pragma once

// A blueprint declares the route and the job of each chamber. Rooms below
// supply the cover, sightlines and encounter sockets for that job.
namespace district {
using Role=Dungeon::Role;
using Cell=Dungeon::Cell;
struct Link {int a,b;};
struct Blueprint {
 std::array<Role,9> roles;
 std::array<Link,8> routes;
 std::array<Link,2> shortcuts;
};
static constexpr Blueprint blueprints[]={
 {{Role::BrassVault,Role::Combat,Role::Combat,
   Role::Mint,Role::Entrance,Role::Arena,
   Role::Trial,Role::Junction,Role::FieldVault},
  {{{4,1},{1,0},{1,2},{2,5},{5,8},{4,3},{3,6},{4,7}}},
  {{{6,7},{4,5}}}},
 {{Role::Mint,Role::Combat,Role::Arena,
   Role::Combat,Role::Entrance,Role::Junction,
   Role::BrassVault,Role::Trial,Role::FieldVault},
  {{{4,3},{3,0},{0,1},{1,2},{2,5},{5,8},{4,7},{7,6}}},
  {{{4,5},{1,4}}}},
 {{Role::BrassVault,Role::Trial,Role::FieldVault,
   Role::Combat,Role::Entrance,Role::Junction,
   Role::Mint,Role::Arena,Role::Combat},
  {{{4,5},{5,2},{5,8},{8,7},{7,6},{6,3},{3,0},{4,1}}},
  {{{4,7},{4,3}}}}
};

// '#' is wall, '.' is floor and '+' is a preferred encounter socket.
// The center of every room leaves room for a piece, interaction or prop.
using Plan=std::array<const char*,9>;
static constexpr Plan foyerA={
 "###...###",
 "##.....##",
 "#.......#",
 "....+....",
 ".........",
 "....+....",
 "#.......#",
 "##.....##",
 "###...###"};
static constexpr Plan foyerB={
 "##.....##",
 "##.....##",
 ".........",
 "..#...#..",
 ".........",
 "..#...#..",
 ".........",
 "##.....##",
 "##.....##"};
static constexpr Plan stacks={
 "##..+..##",
 "#.......#",
 "..#...#..",
 "..#...#..",
 "+.......+",
 "..#...#..",
 "..#...#..",
 "#.......#",
 "##..+..##"};
static constexpr Plan crossfire={
 "#.......#",
 "..##.##..",
 ".+.....+.",
 ".........",
 ".........",
 ".........",
 ".+.....+.",
 "..##.##..",
 "#.......#"};
static constexpr Plan furnace={
 "##.....##",
 "##.##..##",
 "....+....",
 ".........",
 ".........",
 ".........",
 "....+....",
 "##..##.##",
 "##.....##"};
static constexpr Plan switchback={
 "#..+....#",
 "####.....",
 ".........",
 "....+....",
 ".........",
 "....+....",
 ".........",
 ".....####",
 "#....+..#"};
static constexpr Plan junctionA={
 "####.####",
 "###...###",
 "##.....##",
 "#.......#",
 ".........",
 "#.......#",
 "##.....##",
 "###...###",
 "####.####"};
static constexpr Plan junctionB={
 "##.....##",
 "##.....##",
 ".........",
 ".........",
 "#.......#",
 ".........",
 ".........",
 "##.....##",
 "##.....##"};
static constexpr Plan mint={
 "##.....##",
 "#.......#",
 "..#...#..",
 ".........",
 ".........",
 ".........",
 "..#...#..",
 "#.......#",
 "##.....##"};
static constexpr Plan trial={
 "##..+..##",
 ".........",
 "..#...#..",
 ".........",
 "+.......+",
 ".........",
 "..#...#..",
 ".........",
 "##..+..##"};
static constexpr Plan brassVault={
 "##.....##",
 "##.....##",
 "#.......#",
 "#.......#",
 ".........",
 "#.......#",
 "##.....##",
 "##.....##",
 "###...###"};
static constexpr Plan fieldVault={
 "###...###",
 "##.....##",
 "#.......#",
 ".........",
 ".........",
 ".........",
 "#.......#",
 "#.......#",
 "###...###"};
static constexpr Plan court={
 "###.+.###",
 "#.......#",
 "#.......#",
 ".........",
 "+.......+",
 ".........",
 "#.......#",
 "#.......#",
 "###.+.###"};
static constexpr Plan ring={
 "#.......#",
 ".#.....#.",
 ".........",
 ".........",
 "+.......+",
 ".........",
 ".........",
 ".#.....#.",
 "#.......#"};

static const Plan& planFor(Role role,int district,int variant){
 switch(role){
 case Role::Entrance:return variant?foyerA:foyerB;
 case Role::Combat:
  if(district==0)return variant?stacks:switchback;
  if(district==1)return variant?furnace:stacks;
  return variant?crossfire:switchback;
 case Role::Junction:return variant?junctionA:junctionB;
 case Role::Mint:return mint;
 case Role::Trial:return trial;
 case Role::BrassVault:return brassVault;
 case Role::FieldVault:return fieldVault;
 case Role::Arena:return variant?court:ring;
 default:return foyerA;
 }
}
static Cell rotate(Cell point,int turns){
 for(int i=0;i<turns;++i)point={-point.z,point.x};
 return point;
}
static int orient(int slot,int turns,bool mirror){
 Cell c{slot%3-1,slot/3-1};
 if(mirror)c.x=-c.x;
 c=rotate(c,turns);
 return (c.z+1)*3+c.x+1;
}

// Clip each doorway to a pair of existing floor cells. This lets two
// adjoining templates use different offsets without carving through a room.
static Cell socket(const Dungeon& map,int room,bool eastWest,int sign,int lane){
 const Cell c=map.rooms[room].center;
 for(int depth=4;depth>=0;--depth){
  Cell p=eastWest?Cell{c.x+sign*depth,c.z+lane}:Cell{c.x+lane,c.z+sign*depth};
  int a=Dungeon::index(p.x,p.z),b=Dungeon::index(p.x+int(!eastWest),p.z+int(eastWest));
  if(map.roomAt[a]==room&&map.roomAt[b]==room)return p;
 }
 return c;
}
static void passage(Dungeon& map,Cell a,Cell b,bool horizontal){
 int& progress=horizontal?a.x:a.z;
 int end=horizontal?b.x:b.z;
 int step=progress<end?1:-1;
 for(;;){
  map.carve(a.x,a.z);map.carve(a.x+int(!horizontal),a.z+int(horizontal));
  if(progress==end)break;
  progress+=step;
 }
}
static void connect(Dungeon& map,int a,int b,bool shortCut){
 if(a>b)std::swap(a,b);
 bool eastWest=b-a==1;
 int laneA=shortCut?0:map.random(4)-2,laneB=shortCut?0:map.random(4)-2;
 Cell start=socket(map,a,eastWest,1,laneA),end=socket(map,b,eastWest,-1,laneB);
 int lo=eastWest?start.x:start.z,hi=eastWest?end.x:end.z;
 int middle=(lo+hi)/2;
 if(eastWest){
  passage(map,start,{middle,start.z},true);
  passage(map,{middle,start.z},{middle,end.z},false);
  passage(map,{middle,end.z},end,true);
 }else{
  passage(map,start,{start.x,middle},false);
  passage(map,{start.x,middle},{end.x,middle},true);
  passage(map,{end.x,middle},end,false);
 }
 ++map.links;
}
}

inline void Dungeon::generateDistrict(unsigned seed,int depth){
 using namespace ::district;
 authored=true;
 district=depth<=2?District::Archives:depth<=5?District::Foundry:District::Garrison;
 randomState=seed^(uint32_t(depth)*0x9e3779b9u);floor.fill(0);roomAt.fill(-1);encounterAt.fill(0);source=-1;links=0;++generation;
 const auto& blueprint=blueprints[int(district)];
 const int orientation=random(4);const bool reflected=random(2);
 for(int i=0;i<9;++i){
  auto& r=rooms[orient(i,orientation,reflected)];
  int slot=int(&r-rooms.data());
  r={{8+16*(slot%3)+random(5)-2,8+16*(slot/3)+random(5)-2},4,4,blueprint.roles[i]};
  if(r.role==Role::Entrance)r.center={side/2,side/2};
  int choice=random(2),rotation=random(4);
  const auto& plan=planFor(r.role,int(district),choice);
  // Keep the vault interaction alcove on the far side of the room.
  if(r.role==Role::BrassVault||r.role==Role::FieldVault)rotation=0;
  for(int z=0;z<9;++z)for(int x=0;x<9;++x){
   char cell=plan[z][x];
   if(cell=='#')continue;
   Cell p=rotate({x-4,z-4},rotation);
   p.x+=r.center.x;p.z+=r.center.z;
   int at=index(p.x,p.z);
   carve(p.x,p.z);roomAt[at]=int8_t(slot);encounterAt[at]=cell=='+';
  }
 }
 for(const auto& route:blueprint.routes)
  connect(*this,orient(route.a,orientation,reflected),orient(route.b,orientation,reflected),false);
 int shortcut=random(2);
 const auto addShortcut=[&](Link link){
  connect(*this,orient(link.a,orientation,reflected),orient(link.b,orientation,reflected),true);
 };
 addShortcut(blueprint.shortcuts[shortcut]);
 if(depth>=3&&random(3)==0)addShortcut(blueprint.shortcuts[1-shortcut]);
 rebuildClearance();
 updateFlow(0,0);
}
