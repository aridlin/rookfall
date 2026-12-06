#pragma once

static void drawBombBody(Mesh& mesh,vec3 p,int skin){
 if(skin==1){
  for(float side:{-.100f,.100f}){
   tube(mesh,p+vec3(side,-.09f,0),p+vec3(side,.105f,0),.090f,.090f,7,.62f,8);
   tube(mesh,p+vec3(side,.042f,0),p+vec3(side,.062f,0),.095f,.095f,7,1,6);
  }
  box(mesh,p+vec3(0,.087f,0),{.23f,.053f,.12f},.10f,8);
 }else if(skin==2){
  box(mesh,vec3(0),{.31f,.29f,.31f},.71f,8,glm::rotate(glm::translate(mat4(1),p),.29f,vec3(0,1,0)));
  box(mesh,p+vec3(0,.014f,0),{.34f,.055f,.34f},1,6);
 }else{
  tube(mesh,p-vec3(0,.14f,0),p-vec3(0,.065f,0),.063f,.15f,12,.27f,8);
  tube(mesh,p-vec3(0,.065f,0),p+vec3(0,.057f,0),.15f,.15f,12,.45f,8);
  tube(mesh,p+vec3(0,.057f,0),p+vec3(0,.136f,0),.15f,.060f,12,.63f,8);
 }
 tube(mesh,p+vec3(0,.117f,0),p+vec3(0,.189f,0),.063f,.04f,7,1,7);
 tube(mesh,p+vec3(0,.189f,0),p+vec3(.055f,.24f,0),.013f,.009f,5,1,6);
}
static void drawBombAttack(Mesh& mesh,vec3 eye,const ViewVolume& view){
 vec3 center(bomb.target.x,.025f,bomb.target.y);
 if(!view.containsSphere(center,bombReach()+2.f))return;
 if(bomb.age<bombFuse){
  const float t=bomb.age/bombFuse;
  const vec2 at=glm::mix(bomb.origin,bomb.target,t);
  drawBombBody(mesh,{at.x,.19f+.49f*(1-t)+1.4f*std::sin(Pi*t),at.y},equippedWeapon(BombSlot));
  ring(mesh,center,bombReach(),.046f,0,2*Pi,.26f,10);
  return;
 }
 const float age=(bomb.age-bombFuse)/bombBlastDuration;
 const float spread=bombReach()*(1.f-std::pow(1.f-age,3.f));
 if(age<.42f)ring(mesh,center,spread,.08f+.16f*(1.f-age/.42f),0,2*Pi,1,6);
 if(age<.17f)ring(mesh,center+vec3(0,.016f,0),spread*.78f,.15f,0,2*Pi,.43f,10);
 const auto& circle=unitCircle(8);
 for(int i=0;i<17;++i){
  const float angle=i*2.399963f,r=spread*(.43f+.54f*(i%6)/5.f);
  const vec3 ground=center+vec3(std::cos(angle)*r,0,std::sin(angle)*r);
  if(!dungeon.fits(ground.x,ground.z,.05f)||!dungeon.clear(center.x,center.z,ground.x,ground.z,.02f))continue;
  const float lift=.20f+(1-age)*(.27f+.20f*(i%4)),size=.45f+(i%3)*.10f+age*.65f;
  const vec3 at=ground+vec3(0,lift+age*.45f,0);
  const vec3 right=glm::normalize(glm::cross(eye-at,vec3(0,1,0))+vec3(.0001f));
  const vec3 up=glm::normalize(glm::cross(right,eye-at));
  for(int j=0;j<8;++j){
   auto point=[&](int k){return at+size*(right*circle[k].x+up*(circle[k].y*.64f));};
   tri(mesh,at,point(j),point(j+1),.38f*(1-age),10);
  }
 }
}
