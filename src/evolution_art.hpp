#pragma once
// Local coordinates are shared by the display turntable and the attack poses.
// Each form keeps the finish beneath its new working parts.
static Mesh evolutionParts(int slot,int path){
 Mesh m;
 const bool alt=path==2;
 auto rod=[&](vec3 a,vec3 b,float r,float q,int k=8,float t=.2f,int n=8){tube(m,a,b,r,q,n,t,k);};
 auto bar=[&](vec3 p,vec3 size,int k=8,float t=.2f){box(m,p,size,t,k);};
 switch(slot){
 case Hammer:
  if(!alt){
   for(float s:{-1.f,1.f}){
    rod({1.36f,0,s*.32f},{1.36f,0,s*.64f},.29f,.42f,8,.78f,12);
    rod({1.36f,0,s*.62f},{1.36f,0,s*.71f},.46f,.46f,6,1,12);
    rod({1.36f,0,s*.71f},{1.36f,0,s*.73f},.38f,.34f);
    rod({1.36f,0,s*.73f},{1.36f,0,s*.82f},.11f,.08f,6);
   }
  }else{
   for(float s:{-1.f,1.f}){
    rod({1.23f,s*.27f,0},{1.73f,s*.27f,0},.19f,.15f,8,.73f);
    rod({1.49f,s*.27f,0},{1.61f,s*.27f,0},.2f,.2f,6);
    rod({1.26f,s*.27f,0},{.91f,s*.27f,0},.11f,.21f);
    for(int i=-1;i<=1;i++)rod({1.34f,.18f*i,s*.47f},{1.34f,.20f*i,s*.8f},.13f,.01f,8,.84f,5);
   }
  }
  break;
 case Chair:
  for(float s:{-1.f,1.f}){
   if(!alt){
    rod({.87f,0,0},{.87f,.07f,s*.74f},.11f,.08f);
    for(float a:{-.7f,.7f}){
     mat4 pose=glm::rotate(glm::translate(mat4(1),vec3(.87f,.07f,s*.68f)),a,{0,0,1});
     b(m,pose,{0,0,0},{.94f,.13f,.1f},.86f,8);
     for(float j:{-.36f,.36f})b(m,pose,{j,0,0},{.17f,.17f,.12f},1,6);
    }
    rod({.87f,.07f,s*.74f},{.87f,.07f,s*.84f},.16f,.12f,6);
   }else{
    rod({.32f,s*.34f,.26f},{1.19f,s*.34f,.26f},.1f,.1f);
    for(int i=0;i<5;i++)rod({.43f+i*.14f,s*.34f,.26f},{.51f+i*.14f,s*.34f,.26f},.164f,.164f,i%2?6:8,.85f);
    bar({1.22f,s*.34f,.27f},{.08f,.23f,.58f});
    rod({1.22f,s*.34f,.5f},{1.64f,s*.34f,.5f},.08f,.01f,6);
   }
  }
  break;
 case Cards:
  for(float s:{-1.f,1.f}){
   if(!alt){
    mat4 p=glm::rotate(glm::translate(mat4(1),{s*.14f,-.033f,0}),s*.55f,{0,1,0});
    b(m,p,{0,0,0},{.28f,.015f,.4f},1,7);
    b(m,p,{0,0,0},{.25f,.017f,.37f},1,5);
    b(m,p,{s*.08f,0,.13f},{.056f,.02f,.06f},1,6);
   }else{
    rod({s*.12f,0,.14f},{s*.34f,0,-.17f},.078f,.025f,6,1,4);
    rod({s*.34f,0,-.17f},{s*.18f,0,-.11f},.033f,.01f,7,1,4);
   }
  }
  break;
 case SpoolSlot:
  for(int i=0;i<(alt?4:8);i++){
   const float a=i*Pi/(alt?2:4);
   vec3 d(cosf(a),0,sinf(a)),n(-d.z,0,d.x);
   if(alt){
    rod(d*.2f,d*.45f+n*.16f,.1f,.06f,8,.24f,5);
    rod(d*.45f+n*.16f,d*.33f+n*.33f,.068f,.01f,6,1,5);
   }else{
    rod(d*.22f,d*.365f,.073f,.09f,6,1,6);
    rod(d*.365f-vec3(0,.15f,0),d*.365f+vec3(0,.15f,0),.052f,.052f);
   }
  }
  break;
 case RivetSlot:
  for(float s:{-1.f,1.f}){
   if(alt){
    bar({.61f,s*.18f,0},{1.07f,.115f,.16f},8,.84f);
    bar({.61f,s*.24f,0},{.97f,.039f,.18f},6);
    bar({1.14f,s*.19f,0},{.14f,.22f,.24f});
   }else{
    rod({.1f,s*.14f,0},{.62f,s*.26f,0},.13f,.1f,6);
    bar({.73f,s*.23f,0},{.25f,.19f,.41f});
    bar({.87f,s*.23f,0},{.07f,.19f,.4f},8,.9f);
   }
  }
  break;
 case ArcSlot:
  if(alt){
   for(int i=0;i<6;i++){
    const float r=.22f+.11f*sinf(i*Pi/5);
    rod({.16f+i*.11f,0,0},{.24f+i*.11f,0,0},r,r,i%2?6:8,.18f,10);
   }
   rod({.82f,0,0},{1.03f,0,0},.17f,.21f);
   rod({1.03f,0,0},{1.06f,0,0},.14f,.14f,6);
  }else for(float s:{-1.f,1.f}){
   rod({.17f,0,0},{.55f,s*.34f,0},.09f,.087f,8,.71f);
   rod({.55f,s*.34f,0},{.99f,s*.29f,0},.08f,.04f);
   rod({.91f,s*.30f,0},{1.07f,s*.26f,0},.107f,.06f,6);
  }
  break;
 case BombSlot:
  for(int i=0;i<8;i++){
   const float a=i*Pi/4,b=a+Pi/4;
   auto rim=[&](float t){return vec3(.43f*cosf(t),.13f*sinf(t*2),.43f*sinf(t));};
   if(alt){
    rod(rim(a),rim(b),.036f,.036f,i%2?6:8,.21f,5);
    if(i%2==0)rod(rim(a),rim(a)*.47f,.078f,.01f,6,1,5);
   }else rod(rim(a)*.37f,rim(a),.109f,.052f,i%2?8:6,.22f,5);
  }
  break;
 }
 return m;
}
static void addKit(Mesh& dst,const mat4& pose,int slot,int path){
 if(!path)return;
 static const auto parts=[]{
  std::array<Mesh,weaponKinds*2> models;
  for(int i=0;i<weaponKinds;i++)for(int j=0;j<2;j++)models[i*2+j]=evolutionParts(i,j+1);
  return models;
 }();
 appendPosedWeapon(dst,parts[slot*2+path-1],pose);
}
