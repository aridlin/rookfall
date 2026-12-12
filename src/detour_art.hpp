#pragma once

// A feeder advances a perforated docket between two rollers. Each cut-out
// handle rotates about its lower pin and stays down on return visits.
static void drawDetours(Mesh& m,const ViewVolume& view){
 if((route!=Route::Archive&&route!=Route::Subbasement)||debt.active)return;
 if(reserveOpen()&&view.containsSphere({0,0,0},3.6f)){
  // Three pressure contacts, a sliding pair of doors and a rising cash tray.
  float open=reserveStep==3?smooth(0,.52f,1.4f-reservePulse):0;
  auto part=[&](float x,float y,float z,float w,float h,float d,float value,int ink=8){
   box(m,{x,y,z},{w,h,d},value,ink);
  };
  part(0,.055f,-1.7f,2.4f,.1f,1.16f,.14f);
  for(float side:{-1.f,1.f}){
   part(side*(.55f+open*.84f),.16f,-1.7f,1.08f,.16f,1.06f,.61f);
   for(int j=0;j<4;++j)part(side*(.19f+j*.225f+open*.84f),.25f,-1.7f,.06f,.03f,.78f,.24f);
  }
  if(open>.01f)for(int j=-1;j<=1;++j){
   for(int k=0;k<4;++k)part(j*.41f,.12f+open*(.15f+k*.055f),-1.7f,.37f,.05f,.64f,k%2?.91f:.42f);
   part(j*.41f,.14f+open*.32f,-1.7f,.38f,.06f,.14f,1,6);
  }
  for(unsigned n=0;n<3;++n){
   auto p=reserveContact(n);
   bool active=n==reserveStep,pressed=n<reserveStep;
   float lift=active?.13f+(accessibilityMode?0:.045f*sinf(g.clock*5)):.036f;
   part(p.x,.02f,p.y,1.26f,.04f,1.26f,.19f);
   part(p.x,lift*.5f+.04f,p.y,1.08f,lift,1.08f,pressed?.28f:.86f,active?6:8);
   for(int j=0;j<=int(n);++j)
    part(p.x+(j-.5f*n)*.20f,lift+.052f,p.y,.09f,.02f,.56f,active||pressed?.98f:.21f);
   part((int(n)-1)*.43f,.27f,-1.29f,.30f,.045f,.09f,.95f,pressed?6:8);
  }
 }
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
