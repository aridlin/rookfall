#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

struct Dungeon {
 static constexpr int side=49, area=side*side;
 static constexpr float tile=1.35f;
 struct Cell {int x,z;};
 enum class Role : uint8_t { Legacy, Entrance, Combat, Junction, Mint, Trial, BrassVault, FieldVault, Arena };
 enum class District : uint8_t { Archives, Foundry, Garrison };
 struct Room {Cell center;int rx,rz;Role role=Role::Legacy;};
 bool authored=false;
 District district=District::Archives;
 std::array<int8_t,area> roomAt{};
 std::array<uint8_t,area> encounterAt{};
 std::array<unsigned char,area> floor{};
 // Prefix counts of blocked tiles give unobstructed rooms a constant-time sweep.
 static constexpr int clearanceStride=side+1;
 std::array<uint16_t,clearanceStride*clearanceStride> blocked{};
 std::array<short,area> distance{};
 std::array<Room,9> rooms{};
 std::array<int,area> queue{};
 int reachable=0,source=-1,links=0;
 unsigned generation=0,randomState=1;
 static int index(int x,int z){return z*side+x;}
 static int coordinate(float v){return int(std::floor(v/tile+side*.5f));}
 static float center(int c){return (c-side/2)*tile;}
 static Cell cell(float x,float z){return {coordinate(x),coordinate(z)};}
 bool open(int x,int z)const{return x>=0&&z>=0&&x<side&&z<side&&floor[index(x,z)];}
 bool fits(float x,float z,float r)const{
  int left=coordinate(x-r),right=coordinate(x+r),top=coordinate(z-r),bottom=coordinate(z+r);
  if(left<0||top<0||right>=side||bottom>=side)return false;
  return floor[index(left,top)]&floor[index(left,bottom)]&
         floor[index(right,top)]&floor[index(right,bottom)];
 }
 void rebuildClearance(){
  blocked.fill(0);
  for(int z=0;z<side;z++){
   unsigned current=0;
   for(int x=0;x<side;x++){
    current+=!floor[index(x,z)];
    blocked[(z+1)*clearanceStride+x+1]=blocked[z*clearanceStride+x+1]+current;
   }
  }
 }
 // Exact grid crossings for a swept square footprint. Used for shots, AI and lens clearance.
 bool clear(float ax,float az,float bx,float bz,float radius)const{
  const int left=coordinate(std::min(ax,bx)-radius);
  const int right=coordinate(std::max(ax,bx)+radius);
  const int top=coordinate(std::min(az,bz)-radius);
  const int bottom=coordinate(std::max(az,bz)+radius);
  if(left>=0&&top>=0&&right<side&&bottom<side){
   if(left==right&&top==bottom)return floor[index(left,top)]!=0;
   const auto at=[&](int x,int z){return int(blocked[z*clearanceStride+x]);};
   if(at(right+1,bottom+1)-at(left,bottom+1)-at(right+1,top)+at(left,top)==0)return true;
  }
  auto ray=[&](float x,float z,float X,float Z){
   Cell c=cell(x,z),end=cell(X,Z);if(!open(c.x,c.z)||!open(end.x,end.z))return false;
   int sx=X>x?1:-1,sz=Z>z?1:-1;
   float dx=std::abs(X-x),dz=std::abs(Z-z);
   float tx=dx>0?(center(c.x)+sx*tile*.5f-x)*sx/dx:1e20f;
   float tz=dz>0?(center(c.z)+sz*tile*.5f-z)*sz/dz:1e20f;
   float ix=dx>0?tile/dx:1e20f,iz=dz>0?tile/dz:1e20f;
   while(c.x!=end.x||c.z!=end.z){
    if(c.x!=end.x&&(c.z==end.z||tx<tz)){c.x+=sx;tx+=ix;}
    else{c.z+=sz;tz+=iz;}
    if(!open(c.x,c.z))return false;
   }
   return true;
  };
  for(float x:{-radius,radius})for(float z:{-radius,radius})
   if(!ray(ax+x,az+z,bx+x,bz+z))return false;
  return true;
 }
 int random(int n){randomState=randomState*1664525u+1013904223u;return int((randomState>>8)%unsigned(n));}
 void carve(int x,int z){if(x>0&&z>0&&x<side-1&&z<side-1)floor[index(x,z)]=1;}
 void hall(Cell a,Cell b,bool horizontalFirst){
  auto segment=[&](bool horizontal){int& v=horizontal?a.x:a.z;int target=horizontal?b.x:b.z;
   int step=target>v?1:-1;
   for(;;){carve(a.x,a.z);carve(a.x+int(!horizontal),a.z+int(horizontal));if(v==target)break;v+=step;}
  };
  segment(horizontalFirst);segment(!horizontalFirst);
 }
 void generate(unsigned seed){
  authored=false;roomAt.fill(-1);encounterAt.fill(0);
  randomState=seed;floor.fill(0);source=-1;links=0;++generation;
  for(int i=0;i<9;i++){
   auto &r=rooms[i];r.role=Role::Legacy;r.center={9+15*(i%3)+random(5)-2,9+15*(i/3)+random(5)-2};
   if(i==4)r.center={side/2,side/2};
   r.rx=2+random(3);r.rz=2+random(3);
   int shape=random(4);
   for(int z=-r.rz;z<=r.rz;z++)for(int x=-r.rx;x<=r.rx;x++){
    if(shape==1&&std::abs(x)==r.rx&&std::abs(z)==r.rz)continue;
    if(shape==2&&x>=r.rx-1&&z<=1-r.rz)continue;
    carve(r.center.x+x,r.center.z+z);
   }
   if(shape==3&&r.rx>=3&&i!=4)floor[index(r.center.x+2,r.center.z)]=0;
  }
  struct Edge{int a,b;};Edge edges[12];int n=0,group[9];
  for(int i=0;i<9;i++){group[i]=i;if(i%3<2)edges[n++]={i,i+1};if(i<6)edges[n++]={i,i+3};}
  for(int i=n-1;i>0;i--)std::swap(edges[i],edges[random(i+1)]);
  std::array<Edge,4> extra{};int unused=0;
  auto link=[&](Edge e){
   Cell a=rooms[e.a].center,b=rooms[e.b].center;
   bool east=e.b==e.a+1;
   if(random(3)==0)hall(a,b,random(2));
   else{
    // Offset the two doorways and jog across between the chambers.
    int offset=1+random(2);if(random(2))offset=-offset;
    Cell entry=a,exit=b;
    if(east){entry.z+=offset;exit.z-=offset;}else{entry.x+=offset;exit.x-=offset;}
    int middle=east?(a.x+b.x)/2:(a.z+b.z)/2;
    Cell turn=east?Cell{middle,entry.z}:Cell{entry.x,middle};
    hall(a,entry,east);hall(entry,turn,east);hall(turn,exit,!east);hall(exit,b,east);
   }
   links++;
  };
  for(auto e:edges){
   int a=group[e.a],b=group[e.b];
   if(a==b){extra[unused++]=e;continue;}
   link(e);for(int &v:group)if(v==b)v=a;
  }
  int loops=2+random(2);for(int i=0;i<loops;i++)link(extra[i]);
  rebuildClearance();
  updateFlow(0,0);
 }
 void generateDistrict(unsigned seed,int depth);
 Role roleAt(int cell)const{return roomAt[cell]<0?Role::Legacy:rooms[roomAt[cell]].role;}
 const Room& roomWith(Role role)const{
  for(const Room& room:rooms)if(room.role==role)return room;
  return rooms[4];
 }
 static constexpr int offsets[4]={1,-1,side,-side};
 void flood(int start,std::array<short,area>& range,std::array<int,area>& cells,int& count)const{
  range.fill(-1);range[start]=0;cells[0]=start;count=1;
  for(int i=0;i<count;++i)for(int offset:offsets){
   int at=cells[i]+offset;
   if(floor[at]&&range[at]<0){range[at]=range[cells[i]]+1;cells[count++]=at;}
  }
 }
 void updateFlow(float x,float z){
  Cell c=cell(x,z);int start=index(c.x,c.z);if(source==start)return;
  source=start;flood(start,distance,queue,reachable);
 }
 static vec2 next(float x,float z,const std::array<short,area>& range){
  Cell c=cell(x,z);int at=index(c.x,c.z),best=at;
  if(c.x<=0||c.z<=0||c.x>=side-1||c.z>=side-1)return {x,z};
  for(int off:offsets)if(range[at+off]>=0&&range[at+off]<range[best])best=at+off;
  return {center(best%side),center(best/side)};
 }
 vec2 next(float x,float z)const{return next(x,z,distance);}

};
#include "district.hpp"
static Dungeon dungeon;
