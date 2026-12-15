#pragma once

static void drawDisturbance(Mesh& m,const ViewVolume& view){
 const bool flood=activeEvent(Disturbance::Flood),lock=activeEvent(Disturbance::Lockdown);
 if(activeEvent(Disturbance::Blackout)){
  for(const auto& door:enemyDoors){
   const auto at=vec3(door.wall.x,2.24f,door.wall.y);
   if(!view.containsSphere(at,.9f))continue;
   box(m,at,{.45f,.25f,.45f},.23f,8);
   box(m,at+vec3(0,.15f,0),{.27f,.16f,.27f},1,6);
  }
  return;
 }
 if(!flood&&!lock)return;
 const auto origin=Dungeon::cell(g.x,g.z);
 const float tile=Dungeon::tile;
 const float wave=accessibilityMode?0:night.age*2.7f;
 for(int z=std::max(1,origin.z-10);z<=std::min(Dungeon::side-2,origin.z+10);z++)
 for(int x=std::max(1,origin.x-10);x<=std::min(Dungeon::side-2,origin.x+10);x++){
  if(!dungeon.open(x,z))continue;
  vec3 center(Dungeon::center(x),0,Dungeon::center(z));
  if(!view.containsSphere(center+vec3(0,.64f,0),1.76f))continue;
  if(flood){
   if(!risingWater(x,z)){
    // Leave all targeting paint and quest markers above the tread.
    box(m,center+vec3(0,.003f,0),{tile-.035f,.008f,tile-.035f},.91f,8);
    // Raised runners at the edge catch the light without hiding indicators.
    for(float side:{-1.f,1.f}){
     const bool ns=x%4==0;
     const vec3 along(ns?0:1,0,ns?1:0),across(1-along.x,0,1-along.z);
     vec3 pad=center+across*(side*.59f);
     box(m,pad+vec3(0,.082f,0),along*1.29f+vec3(0,.16f,0)+across*.065f,.29f,8);
     box(m,pad+vec3(0,.166f,0),along*.43f+vec3(0,.012f,0)+across*.065f,.85f,6);
    }
    continue;
   }
   const float h=.011f+floodStage()*.138f;
   const float r=tile*.5f;
   // Animate continuous wavelets in world space with a single quad per tile.
   quad(m,center+vec3(-r,h,-r),center+vec3(-r,h,r),center+vec3(r,h,r),center+vec3(r,h,-r),wave,71);
   continue;
  }
  for(int axis=0;axis<2;axis++){
   const int xx=x+axis,zz=z+1-axis;
   if(!dungeon.open(xx,zz)||!threshold(Dungeon::index(x,z),Dungeon::index(xx,zz)))continue;
   const float phase=shutterPhase();
   float drop=shuttersDown()?1.f:std::max(1-smooth(3.35f,3.8f,phase),smooth(5.58f,6.f,phase));
   const vec3 along(axis?0:1,0,axis?1:0),across(1-along.x,0,1-along.z);
   const vec3 base=center+across*(tile*.5f);
   auto bar=[&](float y,float h,float depth,float tone,int ink){
    box(m,base+vec3(0,y,0),along*tile+across*depth+vec3(0,h,0),tone,ink);
   };
   bar(.041f,.024f,.13f,1,6);
   // Slatted gates keep the player and wind-ups visible.
   for(int i=-2;i<=2;++i)
    box(m,base+vec3(0,2.4f-1.16f*drop,0)+along*(i*.27f),{.065f,2.29f*drop+.02f,.065f},.26f,8);
   bar(2.4f-2.29f*drop,.14f,.13f,.24f,8);
   bar(2.4f-2.29f*drop+.05f,.046f,.16f,1,6);
  }
 }
}
