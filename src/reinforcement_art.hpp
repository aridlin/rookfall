#pragma once

static void bakeEnemyDoorRecess(Mesh& mesh,const EnemyDoor& door){
 const vec3 center(door.wall.x,0,door.wall.y),forward(door.inward.x,0,door.inward.y);
 const vec3 side(forward.z,0,-forward.x);
 auto p=[&](float x,float y,float depth){return center+side*x+vec3(0,y,0)+forward*depth;};
 const float w=doorHalfWidth,h=doorHeight,d=-doorDepth;
 quad(mesh,p(-w,0,d),p(w,0,d),p(w,h,d),p(-w,h,d),1,34);
 quad(mesh,p(-w,0,0),p(-w,0,d),p(-w,h,d),p(-w,h,0),.34f,8);
 quad(mesh,p(w,0,d),p(w,0,0),p(w,h,0),p(w,h,d),.34f,8);
 quad(mesh,p(-w,0,0),p(w,0,0),p(w,0,d),p(-w,0,d),.29f,8);
 quad(mesh,p(-w,h,d),p(w,h,d),p(w,h,0),p(-w,h,0),.20f,8);
}
static void drawEnemyDoors(Mesh& mesh,Mesh& sprites,const ViewVolume& view,vec3 eye){
 if(enemyDoorGeneration!=dungeon.generation)return;
 for(const auto& door:enemyDoors){
  vec3 center(door.wall.x,0,door.wall.y);
  if(!view.containsSphere(center+vec3(0,1.05f,0),1.25f))continue;
  vec3 forward(door.inward.x,0,door.inward.y),side(forward.z,0,-forward.x);
  auto plate=[&](float x,float y,float width,float height,float offset,int ink){
   vec3 a=center+side*x+vec3(0,y,0)+forward*offset;
   quad(mesh,a,a+side*width,a+side*width+vec3(0,height,0),a+vec3(0,height,0),1,ink);
  };
  plate(-doorHalfWidth,0,.065f,doorHeight,.010f,7);
  plate(doorHalfWidth-.065f,0,.065f,doorHeight,.010f,7);
  plate(-doorHalfWidth,0,2*doorHalfWidth,.063f,.012f,7);
  if(door.entrant.hp>0){
   const auto& unit=door.entrant;
   const vec2 position=doorEntryPosition(door,door.entry);
   const float stride=sinf(door.entry*2*Pi);
   const float tilt=accessibilityMode?0.f:.07f*stride*(1-door.entry);
   const float rise=accessibilityMode?0.f:.09f*std::abs(stride)*(1-door.entry);
   piece(sprites,{position.x,rise,position.y},eye,unit.heading,int(unit.kind),
         unit.kind?PieceSize::Opponent:PieceSize::Pawn,tilt);
  }
  const float lift=1.94f*smooth(0.f,1.f,door.opening);
  const float visible=1.90f-lift;
  if(visible>0){
   plate(-.478f,.061f+lift,.956f,visible,.026f,5);
   plate(-.443f,.075f+lift,.026f,visible,.032f,7);
   plate(.409f,.075f+lift,.026f,visible,.032f,7);
   if(visible>.42f){
    plate(-.16f,.29f+lift,.32f,.11f,.039f,7);
    plate(-.095f,.316f+lift,.19f,.04f,.046f,6);
   }
  }
  if(door.queued){
   // The rolling shutter throws two inward arrows on the threshold. They
   // fill as it rises, pointing across the actual spawn lane.
   const float reach=accessibilityMode?.5f:.22f+.45f*door.opening;
   for(float row:{.12f,.46f}){
    vec3 at=center+forward*row+vec3(0,.035f,0);
    vec3 tip=at+forward*reach;
    quad(mesh,at-side*.26f,at-side*.18f,tip+forward*.07f,tip,1,6);
    quad(mesh,at+side*.26f,at+side*.18f,tip+forward*.07f,tip,1,6);
   }
  }
  plate(-.53f,1.955f,1.06f,.18f,.035f,7);
  plate(-.13f,2.005f,.26f,.061f,.049f,door.queued||door.opening>0?6:5);
 }
}
