#pragma once

// A feeder advances a perforated docket between two rollers. Each cut-out
// handle rotates about its lower pin and stays down on return visits.
static void drawDetours(Mesh& m,const ViewVolume& view){
 if((route!=Route::Archive&&route!=Route::Subbasement)||debt.active)return;
 for(unsigned i=0;i<landmarks.size();++i){
  vec3 c(landmarks[i].center.x,0,landmarks[i].center.y);
  if(!view.containsSphere(c,3.f))continue;
  const bool used=landmarkUsed(i);
  float travel=used?(landmarkNotice==int(i)?smooth(0,.39f,3.25f-landmarkNoticeTime):1):0;
  auto part=[&](float x,float y,float z,float w,float h,float d,float value,int ink=8){
   box(m,c+vec3(x,y,z),{w,h,d},value,ink);
  };
  if(route==Route::Archive){
   float t=accessibilityMode?0:g.clock*1.6f+i;
   float feed=.33f+.08f*sinf(t)+travel*.56f;
   for(int j=0;j<2;++j){
    vec3 hub=c+vec3(0,1.32f+j*.14f,-.79f);
    tube(m,hub-vec3(.54f,0,0),hub+vec3(.54f,0,0),.069f,.069f,10,.23f,8);
    auto roll=glm::rotate(glm::translate(mat4(1),hub),(j?1:-1)*(t+travel*9),{1,0,0});
    b(m,roll,{0,.063f,0},{1.09f,.016f,.033f},1,6);
   }
   auto paper=glm::rotate(glm::translate(mat4(1),c+vec3(0,1.39f,-.79f)),.47f+.06f*sinf(3*t),{1,0,0});
   b(m,paper,{0,0,feed*.5f},{.79f,.016f,feed},.99f,8);
   for(float z=.06f;z<feed-.04f;z+=.075f){
    b(m,paper,{-.32f,.012f,z},{.027f,.01f,.025f},0,7);
    b(m,paper,{0,.012f,z},{.44f,.01f,.016f},.23f,8);
   }
   b(m,paper,{.22f,.014f,feed-.065f},{.22f,.014f,.072f},1,6);
   continue;
  }
  float phase=railPhase(i);
  bool live=!used&&!court.defeated&&court.arrival<=0;
  float charge=live?smooth(railPeriod-1.6f,railPeriod,phase):0;
  auto lever=glm::rotate(glm::translate(mat4(1),c+vec3(0,1.29f,-.85f)),.38f+travel*2.35f,{1,0,0});
  for(float x:{-.18f,.18f})b(m,lever,{x,.19f,0},{.055f,.38f,.06f},.20f,8);
  b(m,lever,{0,.39f,0},{.52f,.105f,.105f},1,used?5:6);
  float z=railCenter(i).y-c.z;
  for(float dz:{-railHalfDepth,railHalfDepth})
   part(0,.04f,z+dz,railHalfWidth*2,.05f,.06f,.23f,charge>0?6:8);
  for(int j=-7;j<=7;++j)
   part(j*.216f,.032f,z,.16f,.046f,.60f,.48f,charge*8>abs(j)?6:8);
  if(live&&phase<.26f){
   vec3 last=c+vec3(-railHalfWidth,.12f,z);
   for(int j=1;j<=16;++j){
    vec3 next=c+vec3(railHalfWidth*(j/8.f-1),.12f+.42f*fabsf(sinf(phase*44+j*2.16f)),z+.16f*sinf(j*3.51f));
    tube(m,last,next,.033f,.033f,5,1,6);last=next;
   }
  }
 }
}
