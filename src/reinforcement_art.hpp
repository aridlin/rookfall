#pragma once

static void drawEnemyDoors(std::vector<Vertex>& mesh,const ViewVolume& view){
 if(enemyDoorGeneration!=dungeon.generation)return;
 for(const auto& door:enemyDoors){
  vec3 center(door.wall.x,0,door.wall.y);
  if(!view.containsSphere(center+vec3(0,1.05f,0),1.25f))continue;
  vec3 forward(door.inward.x,0,door.inward.y),side(forward.z,0,-forward.x);
  auto plate=[&](float x,float y,float width,float height,float offset,int ink){
   vec3 a=center+side*x+vec3(0,y,0)+forward*offset;
   quad(mesh,a,a+side*width,a+side*width+vec3(0,height,0),a+vec3(0,height,0),1,ink);
  };
  plate(-.54f,0,1.08f,2.13f,.010f,7);
  plate(-.49f,.07f,.98f,1.95f,.016f,34);
  const float lift=1.94f*smooth(0.f,1.f,door.opening);
  const float visible=1.88f-lift;
  if(visible>0){
   plate(-.465f,.075f+lift,.93f,visible,.026f,5);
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
