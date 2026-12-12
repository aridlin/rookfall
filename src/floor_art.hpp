#pragma once

enum class FloorTheme { Gallery, Records, Boilerworks, Barracks, Conservatory,
                        Signals, Assay, Chapel, Calibration, CrownVault };
static constexpr const char* floorNames[]={
 "PORTRAIT GALLERY","RECORDS OFFICE","BOILERWORKS","BARRACKS","CONSERVATORY",
 "SIGNAL ROOM","ASSAY OFFICE","CHAPEL","CALIBRATION","CROWN VAULT",
};
static constexpr int floorThemeCount=std::size(floorNames);
static_assert(int(FloorTheme::CrownVault)+1==floorThemeCount);
static constexpr int floorThemeIndex(int floor){return (std::max(1,floor)-1)%floorThemeCount;}
static_assert(floorThemeIndex(1)==floorThemeIndex(11)&&floorThemeIndex(10)==floorThemeIndex(20));

struct WallBay {
 vec2 center{},inward{};
 int score=-1000;
 float widthScale=1.f;
};

static std::array<WallBay,4> floorWallBays(const Dungeon::Room& room){
 std::array<WallBay,4> best{};
 const Dungeon::Cell normals[]={{0,1},{1,0},{-1,0},{0,-1}};
 for(int face=0;face<4;++face){
  auto n=normals[face];
  for(int extra:{1,0}){
   if(best[face].score!=-1000)break;
   const int tx=std::abs(n.z)*extra,tz=std::abs(n.x)*extra;
   const float scale=extra?1.f:.54f;
   for(int z=room.center.z-room.rz;z<=room.center.z+room.rz-tz;++z)
    for(int x=room.center.x-room.rx;x<=room.center.x+room.rx-tx;++x){
     auto exposed=[&](int a,int b){
      return dungeon.open(a,b)&&dungeon.open(a+n.x,b+n.z)&&!dungeon.open(a-n.x,b-n.z);
     };
     if(!exposed(x,z)||!exposed(x+tx,z+tz))continue;
     int score=2*(std::abs(x-room.center.x)*std::abs(n.x)+std::abs(z-room.center.z)*std::abs(n.z))
       -std::abs(2*(x-room.center.x)*std::abs(n.z)+tx+2*(z-room.center.z)*std::abs(n.x)+tz);
     if(score<=best[face].score)continue;
     vec2 inward(n.x,n.z);
     vec2 center=vec2(Dungeon::center(x)+tx*Dungeon::tile*.5f,
                      Dungeon::center(z)+tz*Dungeon::tile*.5f)-inward*(Dungeon::tile*.5f);
     if(enemyDoorGeneration==dungeon.generation&&std::any_of(enemyDoors.begin(),enemyDoors.end(),[&](const EnemyDoor& door){
      vec2 offset=door.wall-center;
      return std::abs(glm::dot(offset,inward))<.08f&&
             std::abs(glm::dot(offset,vec2(inward.y,-inward.x)))<.52f+1.13f*scale;
     }))continue;
     best[face]={center,inward,score,scale};
    }
  }
 }
 return best;
}

// Shallow wall relief uses the same opaque ink as doors and landmark models.
struct FloorRelief {
 Mesh& mesh;
 vec3 origin,right,normal;
 FloorRelief(Mesh& target,const WallBay& bay):mesh(target),
  origin(bay.center.x,0,bay.center.y),right(vec3(bay.inward.y,0,-bay.inward.x)*bay.widthScale),normal(bay.inward.x,0,bay.inward.y){}
 vec3 at(vec2 p,float depth)const{return origin+right*p.x+vec3(0,p.y,0)+normal*depth;}
 void face(vec2 a,vec2 b,vec2 c,int ink,float tone=1,float depth=.043f){
  if((b.x-a.x)*(c.y-a.y)<(b.y-a.y)*(c.x-a.x))std::swap(b,c);
  tri(mesh,at(a,depth),at(b,depth),at(c,depth),tone,ink);
 }
 void plate(float x,float y,float w,float h,int ink,float tone=1,float depth=.025f){
  quad(mesh,at({x,y},depth),at({x+w,y},depth),at({x+w,y+h},depth),at({x,y+h},depth),tone,ink);
 }
 void stroke(vec2 a,vec2 b,float width,int ink,float tone=1,float depth=.043f){
  vec2 d=b-a,side=glm::normalize(vec2(-d.y,d.x))*(width*.5f);
  quad(mesh,at(a+side,depth),at(a-side,depth),at(b-side,depth),at(b+side,depth),tone,ink);
 }
 void disk(vec2 center,float radius,int ink,float tone=1,float depth=.043f,int sides=12){
  const auto& circle=unitCircle(sides);
  for(int i=0;i<sides;++i){
   face(center,center+vec2(circle[i].x,circle[i].y)*radius,
        center+vec2(circle[i+1].x,circle[i+1].y)*radius,ink,tone,depth);
  }
 }
 void frame(float x,float y,float w,float h,float tone){
  plate(x,y,w,h,7);
  plate(x+.045f,y+.045f,w-.09f,h-.09f,8,tone,.032f);
 }
 void crown(float x,float y,float s,int ink,float depth=.060f){
  plate(x-.39f*s,y,.78f*s,.12f*s,ink,1,depth);
  face({x-.39f*s,y+.10f*s},{x+.39f*s,y+.10f*s},{x,y+.32f*s},ink,1,depth);
  for(int i=-1;i<=1;++i){
   float p=x+i*.27f*s,tip=y+(i==0?.58f:.45f)*s;
   face({p-.14f*s,y+.12f*s},{p+.14f*s,y+.12f*s},{p,tip},ink,1,depth);
  }
 }
 void reliefBox(float x,float y,float w,float h,float depth,float tone){
  mat4 basis(1);
  basis[0]=glm::vec4(right,0);basis[2]=glm::vec4(normal,0);basis[3]=glm::vec4(origin,1);
  b(mesh,basis,{x,y,depth*.5f+.009f},{w,h,depth},tone,8);
 }
};

static void drawFloorRelief(FloorRelief& p,FloorTheme theme,int room){
 constexpr int paperInk=5,accentInk=6,blackInk=7,ditherInk=8;
 switch(theme){
 case FloorTheme::Gallery:
  for(int subject=0;subject<2;++subject){
   const float x=subject==0?-.56f:.56f,y=1.44f+(subject==0?.13f:0);
   p.reliefBox(x,y+.67f,.99f,1.34f,.09f,.20f);
   p.plate(x-.43f,y+.06f,.86f,1.22f,ditherInk,subject==0?.76f:.46f,.106f);
   p.disk({x,y+.80f},.39f,accentInk,1,.112f);
   p.plate(x-.26f,y+.24f,.52f,.095f,blackInk,1,.120f);
   p.face({x-.22f,y+.32f},{x+.22f,y+.32f},{x+.08f,y+.92f},blackInk,1,.120f);
   p.face({x-.22f,y+.32f},{x+.08f,y+.92f},{x-.08f,y+.92f},blackInk,1,.120f);
   if((room+subject)%2==0){
    p.plate(x-.21f,y+.79f,.42f,.17f,blackInk,1,.121f);
    for(int i=-1;i<=1;++i)p.plate(x+i*.14f-.045f,y+.95f,.09f,.11f,blackInk,1,.122f);
   }else{
    p.disk({x,y+.94f},.174f,blackInk,1,.122f);
    p.stroke({x-.045f,y+.90f},{x+.09f,y+1.06f},.04f,paperInk,1,.126f);
   }
   p.plate(x-.16f,y+.10f,.32f,.06f,paperInk,1,.112f);
  }
  break;
 case FloorTheme::Records:
  p.reliefBox(0,1.92f,2.14f,1.45f,.13f,.23f);
  for(int col=0;col<4;++col)for(int row=0;row<3;++row){
   const float x=-1.01f+.51f*col,y=1.28f+.42f*row;
   p.plate(x,y,.47f,.37f,ditherInk,.66f+.09f*((col+row)%3),.15f);
   p.plate(x+.14f,y+.205f,.19f,.075f,(row+col+room)%4?blackInk:accentInk,1,.155f);
   p.plate(x+.08f,y+.09f,.30f,.045f,blackInk,1,.157f);
  }
  p.plate(-.49f,2.78f,.98f,.12f,blackInk);
  for(int i=0;i<5;++i)p.plate(-.38f+i*.17f,2.81f,.08f,.055f,i==room%5?accentInk:paperInk,1,.043f);
  break;
 case FloorTheme::Boilerworks:
  p.frame(-1.04f,1.25f,2.08f,1.51f,.53f);
  for(float y:{1.54f,2.42f}){
   p.reliefBox(0,y,2.20f,.25f,.19f,.26f);
   p.plate(-1.08f,y+.015f,2.16f,.061f,ditherInk,.85f,.204f);
   for(float x:{-.79f,.73f})p.plate(x,y-.15f,.12f,.30f,blackInk,1,.213f);
  }
  p.disk({-.44f,2.00f},.41f,blackInk,1,.214f);
  p.disk({-.44f,2.00f},.32f,accentInk,1,.221f);
  for(int i=0;i<4;++i){
   const float a=Pi*i*.25f;
   const vec2 d(cosf(a),sinf(a)),c(-.44f,2);
   p.stroke(c-d*.27f,c+d*.27f,.045f,blackInk,1,.226f);
  }
  p.disk({.52f,1.99f},.27f,blackInk,1,.212f);
  p.disk({.52f,1.99f},.21f,paperInk,1,.222f);
  p.stroke({.52f,1.99f},{.65f,2.11f},.036f,accentInk,1,.228f);
  break;
 case FloorTheme::Barracks:
  p.reliefBox(0,1.83f,2.12f,1.27f,.09f,.18f);
  for(int i=0;i<7;++i)p.plate(-1.01f,1.24f+i*.169f,2.02f,.10f,ditherInk,.47f+(i%2)*.16f,.108f);
  for(float x:{-.82f,.62f}){
   p.plate(x,1.58f,.33f,1.17f,accentInk,1,.12f);
   p.face({x,1.58f},{x+.33f,1.58f},{x+.165f,1.39f},accentInk,1,.12f);
   p.plate(x+.14f,1.81f,.045f,.80f,blackInk,1,.13f);
  }
  p.stroke({-.35f,1.50f},{.35f,2.53f},.073f,paperInk,1,.112f);
  p.stroke({.35f,1.50f},{-.35f,2.53f},.073f,paperInk,1,.113f);
  break;
 case FloorTheme::Conservatory:
  p.frame(-1.10f,1.13f,2.20f,1.86f,.78f);
  for(int i=-2;i<=2;++i)p.plate(i*.44f-.028f,1.18f,.056f,1.76f,blackInk,1,.044f);
  p.plate(-1.05f,2.22f,2.10f,.055f,blackInk,1,.044f);
  for(int i=-1;i<=1;++i){
   const float x=i*.63f;
   p.stroke({x,1.31f},{x+.13f,2.65f-.22f*std::abs(i)},.078f,blackInk,1,.058f);
   for(int j=0;j<4;++j){
    const float h=1.56f+j*.225f,side=(j+i)%2==0?1.f:-1.f;
    p.face({x+.045f,h-.07f},{x+side*.24f,h+.16f},{x+side*.36f,h+.21f},blackInk,1,.058f);
    p.face({x+.045f,h-.07f},{x+side*.36f,h+.21f},{x+side*.16f,h-.035f},ditherInk,.25f,.059f);
   }
  }
  p.disk({.71f,2.59f},.13f,accentInk,1,.065f,8);
  p.reliefBox(0,1.14f,2.24f,.17f,.17f,.30f);
  break;
 case FloorTheme::Signals:{
  p.reliefBox(0,2.03f,2.06f,1.48f,.15f,.20f);
  p.plate(-.94f,1.46f,1.30f,1.12f,blackInk,1,.169f);
  p.plate(-.87f,1.54f,1.16f,.96f,ditherInk,.68f,.178f);
  for(int i=0;i<7;++i)p.plate(-.83f,1.58f+i*.135f,1.08f,.025f,blackInk,1,.183f);
  const vec2 signal[]={{-.80f,1.95f},{-.61f,1.95f},{-.49f,2.29f},{-.39f,1.73f},{-.26f,2.06f},{.16f,2.06f}};
  for(int i=1;i<int(std::size(signal));++i)p.stroke(signal[i-1],signal[i],.047f,accentInk,1,.190f);
  for(float y:{1.62f,1.96f,2.30f}){
   p.disk({.66f,y},.113f,blackInk,1,.174f,8);
   p.disk({.66f,y},.055f,y>2?accentInk:paperInk,1,.184f,8);
  }
  for(float x:{-.37f,.14f})p.plate(x,2.77f,.075f,.33f,blackInk);
  break;
 }
 case FloorTheme::Assay:
  p.frame(-1.02f,1.22f,2.04f,1.62f,.60f);
  for(float x:{-.58f,.58f}){
   p.stroke({x,2.39f},{x-.29f,1.82f},.048f,blackInk);
   p.stroke({x,2.39f},{x+.29f,1.82f},.048f,blackInk);
   p.plate(x-.31f,1.73f,.62f,.10f,blackInk);
   p.disk({x,1.93f},.13f,accentInk,1,.057f);
  }
  p.stroke({-.72f,2.40f},{.72f,2.40f},.082f,blackInk);
  p.stroke({0,1.49f},{0,2.61f},.092f,blackInk);
  p.plate(-.36f,1.44f,.72f,.09f,blackInk);
  for(int i=0;i<4;++i)p.plate(-.41f+i*.23f,1.32f,.13f,.053f,i==room%4?accentInk:paperInk,1,.048f);
  break;
 case FloorTheme::Chapel:
  for(float x:{-.65f,0.f,.65f}){
   p.plate(x-.28f,1.16f,.56f,1.26f,blackInk);
   p.face({x-.28f,2.42f},{x+.28f,2.42f},{x,3.04f},blackInk,1,.025f);
   p.plate(x-.23f,1.22f,.46f,1.16f,ditherInk,x==0?.61f:.87f,.034f);
   p.face({x-.23f,2.38f},{x+.23f,2.38f},{x,2.92f},ditherInk,.56f,.034f);
   for(int i=0;i<3;++i){
    const float y=1.51f+i*.40f;
    p.face({x-.20f,y},{x,y+.18f},{x+.20f,y},accentInk,1,.046f);
    p.face({x-.20f,y},{x,y-.18f},{x+.20f,y},i%2?accentInk:paperInk,1,.046f);
   }
   p.stroke({x,1.24f},{x,2.86f},.035f,blackInk,1,.058f);
  }
  p.reliefBox(0,1.13f,2.12f,.13f,.15f,.20f);
  break;
 case FloorTheme::Calibration:
  p.frame(-1.10f,1.20f,2.20f,1.67f,.88f);
  for(int i=0;i<9;++i)p.plate(-.99f+i*.246f,1.26f,.023f,1.55f,ditherInk,.48f,.04f);
  for(int i=0;i<7;++i)p.plate(-1.04f,1.31f+i*.243f,2.08f,.020f,ditherInk,.48f,.044f);
  p.disk({.52f,2.01f},.47f,blackInk,1,.050f);
  p.disk({.52f,2.01f},.41f,paperInk,1,.055f);
  p.disk({.52f,2.01f},.23f,blackInk,1,.060f);
  p.disk({.52f,2.01f},.16f,accentInk,1,.065f);
  for(int row=0;row<4;++row)for(int col=0;col<4;++col)
   p.plate(-.96f+col*.207f,1.63f+row*.207f,.207f,.207f,
           (row+col)%2==0?blackInk:paperInk,1,.049f);
  p.plate(-.47f,1.88f,.09f,.09f,accentInk,1,.058f);
  break;
 case FloorTheme::CrownVault:
  p.reliefBox(0,2.10f,2.18f,1.62f,.13f,.25f);
  p.plate(-1.00f,1.36f,2.00f,1.48f,blackInk,1,.154f);
  p.plate(-.92f,1.44f,1.84f,1.32f,ditherInk,.68f,.159f);
  for(float x:{-.89f,.82f})p.plate(x,1.52f,.07f,1.16f,accentInk,1,.164f);
  p.crown(0,1.72f,1.44f,blackInk,.17f);
  p.crown(0,1.78f,1.19f,accentInk,.18f);
  p.plate(-.50f,2.56f,1.00f,.073f,paperInk,1,.171f);
  break;
 }
}

#include "foundry_art.hpp"

static void bakeFloorReliefs(Mesh& mesh,FloorTheme theme){
 forgeBays.clear();
 bakeCastingRuns(mesh);
 for(size_t i=0;i<dungeon.rooms.size();++i){
  auto bays=floorWallBays(dungeon.rooms[i]);
  const bool wide=std::any_of(bays.begin(),bays.end(),[](auto b){return b.score!=-1000&&b.widthScale==1.f;});
  int fitted=0;
  // Face the default ceiling-camera approach first, with one cross-wall piece.
  for(const auto& bay:bays){
   if(bay.score==-1000||(wide&&bay.widthScale<1.f))continue;
   FloorRelief relief(mesh,bay);
   if(foundryWorks()&&dungeon.rooms[i].role!=Dungeon::Role::Trial){
    bakePress(relief);
    forgeBays.push_back({bay,float((i+fitted)%4)*.25f});
   }else drawFloorRelief(relief,theme,int(i));
   if(++fitted==2)break;
  }
 }
}

// A flush combination dial under the Treasury lift. Bake it once with the room.
static void bakeVaultDial(Mesh& m){
 for(float radius:{1.23f,1.34f,1.93f})
  ring(m,{0,.016f,0},radius,.035f,0,2*Pi,1,7);
 ring(m,{0,.014f,0},1.39f,.52f,0,2*Pi,.74f,8);
 for(int i=0;i<48;i++){
  const float a=2*Pi*i/48;
  const vec3 axis(cosf(a),0,sinf(a)),side(-axis.z,0,axis.x);
  const bool major=i%6==0;
  vec3 from=vec3(0,.020f,0)+axis*1.41f,to=from+axis*(major?.40f:.17f);
  vec3 half=side*(major?.055f:.024f);
  quad(m,from-half,from+half,to+half,to-half,1,major?6:7);
 }
}
