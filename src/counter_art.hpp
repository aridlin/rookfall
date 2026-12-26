#pragma once

static Mesh counterModel(int item){
 if(item==ScooterItem)return makeScooter();
 Mesh m;
 auto column=[&](vec3 at,float h,float r,float end,int sides,float tone,int ink=8){
  tube(m,at,at+vec3(0,h,0),r,end,sides,tone,ink);
 };
 switch(item){
 case RatchetItem:
  tube(m,{0,.37f,-.15f},{0,.37f,.15f},.35f,.35f,12,1,7);
  tube(m,{0,.37f,.15f},{0,.37f,.165f},.29f,.29f,12,1,5);
  tube(m,{0,.37f,.165f},{0,.37f,.18f},.22f,.22f,12,.15f,8);
  tube(m,{0,.37f,.181f},{0,.37f,.205f},.11f,.11f,8,1,6);
  for(int i=0;i<8;i++){
   mat4 pose=glm::rotate(glm::translate(mat4(1),{0,.37f,0}),i*Pi/4,{0,0,1});
   box(m,{0,.36f,0},{.17f,.17f,.24f},.23f,8,pose);
  }
  break;
 case LocketItem:
  for(float x:{-.14f,.14f}){
   tube(m,{x,.49f,-.10f},{x,.49f,.12f},.22f,.22f,12,.94f,8);
   tube(m,{x,.47f,.121f},{x,.47f,.14f},.12f,.12f,12,1,6);
  }
  tube(m,{0,.59f,0},{0,.11f,0},.27f,.04f,4,.86f,8);
  ring(m,{0,.71f,0},.12f,.04f,0,2*Pi,1,7);
  break;
 case KnuckleItem:
  box(m,{0,.17f,0},{.91f,.13f,.23f},.89f,8);
  for(int i=-1;i<=1;i++){
   for(int a=0;a<8;a++){
    float theta=a*Pi/4,next=(a+1)*Pi/4;
    vec3 center(i*.29f,.36f,.019f);
    tube(m,center+vec3(cosf(theta),sinf(theta),0)*.136f,
         center+vec3(cosf(next),sinf(next),0)*.136f,.046f,.046f,6,.86f,8);
   }
   column({i*.29f,.51f,0},.18f,.075f,.014f,4,1,6);
  }
  break;
 case LongglassItem:
  tube(m,{-.46f,.15f,-.11f},{.43f,.63f,.11f},.135f,.23f,12,.19f,8);
  tube(m,{-.31f,.23f,-.074f},{-.225f,.276f,-.053f},.158f,.169f,12,1,5);
  tube(m,{.06f,.43f,.019f},{.14f,.474f,.039f},.201f,.211f,12,.85f,8);
  tube(m,{.30f,.56f,.08f},{.45f,.641f,.115f},.24f,.24f,12,.20f,8);
  tube(m,{.449f,.64f,.114f},{.49f,.662f,.124f},.17f,.17f,12,1,6);
  break;
 case SpineItem:
  for(int i=0;i<5;i++){
   float h=.10f+i*.12f,x=.11f*sinf(i*.97f);
   box(m,{x,h,0},{.31f,.115f,.24f},1,7);
   box(m,{x,h,.105f},{.23f,.077f,.06f},1,5);
   tube(m,{x,h,0},{x+.26f,h+.07f,.13f},.08f,0,4,i==4?1:.64f,i==4?6:8);
   tube(m,{x,h,0},{x-.26f,h+.07f,.13f},.08f,0,4,i==4?1:.64f,i==4?6:8);
  }
  break;
 case DividendItem:
  for(int stack=-1;stack<=1;++stack)for(int tier=0;tier<3+stack;++tier){
   float base=.05f+tier*.10f;
   column({stack*.29f,base,stack*.08f},.085f,.20f,.20f,12,1,7);
   column({stack*.29f,base+.051f,stack*.08f},.031f,.207f,.207f,12,1,5);
   column({stack*.29f,base+.087f,stack*.08f},.009f,.148f,.148f,12,1,6);
  }
  break;
 case PunchDieItem:
  column({0,.05f,0},.20f,.30f,.29f,8,1,7);
  column({0,.25f,0},.20f,.31f,.18f,8,1,5);
  column({0,.44f,0},.12f,.15f,.12f,8,1,6);
  for(float x:{-.24f,.24f})box(m,{x,.32f,0},{.072f,.25f,.40f},.47f,8);
  break;
 case BridgeCoilItem:
  for(float x:{-.28f,.28f}){
   column({x,.035f,0},.55f,.13f,.096f,8,1,7);
   column({x,.58f,0},.065f,.14f,.14f,8,1,6);
  }
  for(int j=0;j<12;++j){
   auto point=[](int i){float a=i*Pi/3;return vec3((i-6)*.045f,.32f+.14f*cosf(a),.14f*sinf(a));};
   tube(m,point(j),point(j+1),.027f,.027f,6,.83f,8);
  }
  break;
 case TriageItem:
  box(m,{0,.17f,0},{.65f,.29f,.42f},1,7);
  box(m,{0,.27f,.10f},{.56f,.26f,.31f},1,5);
  box(m,{0,.407f,.11f},{.31f,.022f,.091f},1,6);
  box(m,{0,.411f,.11f},{.092f,.022f,.27f},1,6);
  break;
 case EscapementItem:
  tube(m,{0,.34f,-.11f},{0,.34f,.15f},.30f,.30f,12,1,7);
  tube(m,{0,.34f,.16f},{0,.34f,.18f},.23f,.23f,12,1,6);
  tube(m,{0,.34f,.181f},{.10f,.49f,.199f},.028f,.018f,6,1,5);
  tube(m,{0,.34f,.182f},{-.125f,.33f,.200f},.023f,.015f,6,1,5);
  break;
 case BearingItem:
  for(int i=0;i<12;++i){
   auto point=[](int j){float a=j*Pi/6;return vec3(cosf(a)*.24f,.31f+sinf(a)*.24f,.09f);};
   tube(m,point(i),point(i+1),.057f,.057f,7,1,7);
   column(point(i),.085f,.039f,.028f,7,1,i%3==0?6:5);
  }
  break;
 case ChitItem:
  box(m,{0,.16f,0},{.53f,.31f,.27f},1,7);
  box(m,{0,.18f,.15f},{.46f,.24f,.045f},1,5);
  box(m,{0,.22f,.180f},{.28f,.042f,.025f},1,6);
  box(m,{0,.15f,.181f},{.25f,.031f,.025f},1,7);
  break;
 case MirrorItem:
  tube(m,{0,.36f,-.08f},{0,.36f,.11f},.33f,.33f,6,1,7);
  tube(m,{0,.36f,.11f},{0,.36f,.14f},.27f,.24f,6,1,5);
  for(float side:{-.14f,.14f})
   tube(m,{side,.19f,.15f},{side+.08f,.50f,.15f},.024f,.024f,5,1,6);
  break;
 case MortarItem:
  box(m,{0,.10f,0},{.59f,.16f,.53f},1,7);
  tube(m,{-.22f,.19f,0},{.27f,.57f,0},.17f,.20f,9,.84f,8);
  tube(m,{.27f,.57f,0},{.31f,.60f,0},.21f,.21f,9,1,6);
  tube(m,{.306f,.597f,0},{.316f,.607f,0},.15f,.15f,9,1,7);
  break;
 case ReclaimerItem:
  column({0,.07f,0},.43f,.26f,.26f,8,.27f);
  for(float h:{.07f,.47f})column({0,h,0},.10f,.29f,.30f,8,1,7);
  column({0,.55f,0},.09f,.12f,.10f,8,1,6);
  box(m,{0,.29f,.225f},{.16f,.13f,.043f},1,5);
  box(m,{0,.29f,.25f},{.039f,.099f,.02f},1,6);
  break;
 case ExitStampItem:
  box(m,{0,.10f,0},{.59f,.16f,.48f},1,7);
  box(m,{0,.195f,.01f},{.53f,.055f,.42f},1,6);
  column({0,.22f,0},.26f,.11f,.075f,8,.75f);
  column({0,.44f,0},.20f,.22f,.13f,8,.84f);
  for(int i=0;i<4;++i){
   const mat4 fan=glm::rotate(mat4(1),float(i)*Pi*.5f+.18f,{0,1,0});
   box(m,{.30f,.077f,.03f},{.28f,.04f,.16f},1,5,fan);
  }
  break;
 case CatchSpringItem:
  box(m,{0,.08f,0},{.68f,.12f,.32f},1,7);
  for(int i=0;i<26;++i){
   auto point=[](int j){
    const float a=j*Pi*.42f;
    return vec3(-.26f+j*.018f,.35f+cosf(a)*.147f,sinf(a)*.147f);
   };
   tube(m,point(i),point(i+1),.030f,.030f,5,.88f,8);
  }
  column({-.29f,.12f,0},.23f,.077f,.089f,6,1,6);
  column({.26f,.12f,0},.23f,.077f,.089f,6,1,6);
  break;
 case DeadboltItem:
  box(m,{-.12f,.27f,0},{.50f,.47f,.36f},.84f,8);
  box(m,{-.12f,.27f,.185f},{.35f,.34f,.03f},1,5);
  tube(m,{-.16f,.27f,.196f},{-.16f,.27f,.23f},.10f,.10f,8,1,7);
  box(m,{-.16f,.24f,.235f},{.052f,.13f,.017f},1,7);
  box(m,{.24f,.30f,0},{.55f,.15f,.23f},.90f,8);
  box(m,{.51f,.30f,0},{.068f,.19f,.26f},1,6);
  break;
 case BreakawayPinItem:
  column({0,.07f,.02f},.45f,.070f,.060f,7,1,7);
  for(int i=0;i<10;++i){
   auto point=[](int j){
    const float a=j*2*Pi/10;
    return vec3(.175f*cosf(a),.53f+.175f*sinf(a),.025f);
   };
   tube(m,point(i),point(i+1),.034f,.034f,6,.83f,8);
  }
  box(m,{0,.10f,.02f},{.38f,.06f,.23f},1,6);
  for(float x:{-.065f,.060f})
   tube(m,{0,.25f,.035f},{x,.11f,.091f},.032f,.018f,5,1,8);
  break;
 }
 return m;
}

struct CounterRoomCamera {
 vec3 eye,right,up,toward;
 mat4 vp;
};
static CounterRoomCamera counterRoomView(float aspect){
 const vec3 eye=counterRig.lens(),target=counterRig.aim;
 const vec3 toward=glm::normalize(eye-target);
 const vec3 right=glm::normalize(glm::cross(vec3(0,0,-1),toward));
 const vec3 up=glm::cross(toward,right);
 return {eye,right,up,toward,glm::perspective(CeilingRig::fieldOfView(aspect),aspect,.055f,70.f)*
             glm::lookAt(eye,target,vec3(0,0,-1))};
}

static void shadeCounterSurfaces(Mesh& mesh){
 for(size_t triangle=0;triangle+2<mesh.size();triangle+=3){
  auto& a=mesh[triangle];
  const auto& b=mesh[triangle+1];
  const auto& c=mesh[triangle+2];
  if(a.kind!=5&&a.kind!=7)continue;
  const vec3 area=glm::cross(b.p-a.p,c.p-a.p);
  if(glm::dot(area,area)<.021f*.021f)continue;
  const float tone=a.kind==7?.094f+.075f*std::clamp(a.tone,0.f,1.f):
                              .745f+.15f*std::clamp(a.tone,0.f,1.f);
  for(size_t vertex=triangle;vertex<triangle+3;++vertex){
   mesh[vertex].kind=8;
   mesh[vertex].tone=tone;
  }
 }
}

// A desk souvenir of the Spillway. The enamel sun, banked spans and
// support towers are static furniture, even when the Knight is in the room.
static void spillwayMiniature(Mesh& m){
 const vec3 base(surfModel.x,.91f,surfModel.y);
 box(m,base+vec3(0,.036f,0),{1.18f,.072f,.56f},.19f,8);
 box(m,base+vec3(0,.082f,0),{1.12f,.033f,.51f},.68f,8);
 for(int i=0;i<3;i++){
  const float x=-.36f+i*.36f,y=.434f-.105f*i;
  const float s=i==1?-1.f:1.f;
  const vec3 pier=base+vec3(x,0,-.045f*s);
  box(m,pier+vec3(0,y*.5f,0),{.072f,y,.074f},.25f,8);
  auto at=[&](float u,float v){return pier+vec3(u,y-.27f*u+.69f*s*v,v);};
  quad(m,at(-.16f,-.14f),at(.16f,-.14f),at(.16f,.14f),at(-.16f,.14f),i==1?.44f:.82f,8);
  for(float sign:{-1.f,1.f}){
   const float z=.14f*sign;
   tube(m,at(-.16f,z),at(.16f,z),.023f,.023f,6,1,sign==s?6:7);
  }
 }
 for(int i=0;i<3;i++){
  const float h=.18f+.105f*(i%2);
  box(m,base+vec3(.20f+.12f*i,.095f+h*.5f,-.189f),{.08f,h,.084f},.34f+.2f*i,8);
 }
 const vec3 sun=base+vec3(.22f,.47f,-.21f);
 tube(m,sun,sun+vec3(0,0,.041f),.117f,.117f,16,1,6);
 tube(m,sun,base+vec3(.22f,.2f,-.21f),.012f,.012f,5,1,7);
}

static void drawCounterRoom(const CounterRoomCamera& camera,int selected){
 static const Mesh room=[]{
  Mesh m;
  const float left=counterRoomMin.x,back=counterRoomMin.y,right=counterRoomMax.x,front=counterRoomMax.y;
  quad(m,{left,0,back},{left,0,front},{right,0,front},{right,0,back},-1,12);
  const auto wall=[&](vec2 from,vec2 to){
   quad(m,{from.x,0,from.y},{from.x,4.2f,from.y},{to.x,4.2f,to.y},{to.x,0,to.y},
        2.f+2.f*floorThemeIndex(4)+float(from.x!=to.x),11);
  };
  wall({left,back},{right,back});
  wall({right,back},{right,front});
  wall({right,front},{left,front});
  wall({left,front},{left,back});
  return m;
 }();
 static const Mesh furniture=[]{
  Mesh m;
  // Porcelain-faced cabinets with the black corner plates used on dungeon fixtures.
  for(float rack:{-3.10f,2.42f}){
   box(m,{rack,1.22f,-3.55f},{2.04f,2.40f,.38f},.47f,8);
   for(float side:{-1.f,1.f})
    box(m,{rack+side*1.03f,1.22f,-3.46f},{.075f,2.42f,.57f},0,7);
   for(int shelf=0;shelf<3;++shelf){
    const float y=.43f+shelf*.62f;
    box(m,{rack,y,-3.29f},{2.10f,.12f,.58f},.77f,8);
    box(m,{rack,y-.032f,-2.994f},{2.11f,.038f,.017f},0,7);
    for(int parcel=0;parcel<3;++parcel){
     const float x=rack-.65f+.62f*parcel;
     const float h=.16f+.065f*((shelf+parcel)%3);
     box(m,{x,y+.065f+h*.5f,-3.23f},{.35f,h,.35f},parcel%3==1?.38f:.69f,8);
     box(m,{x,y+.08f+h*.43f,-3.05f},{.15f,.034f,.021f},1,parcel==1?6:7);
    }
   }
   box(m,{rack,2.42f,-3.30f},{2.23f,.10f,.63f},0,7);
   box(m,{rack,2.48f,-3.29f},{.51f,.026f,.62f},1,6);
  }
  // The counter and point of sale share the same parts as the supply cabinets.
  box(m,{-1.07f,.42f,-.91f},{4.32f,.84f,.72f},.66f,8);
  box(m,{counterDeskCenter.x,.86f,counterDeskCenter.y},{2*counterDeskHalfSize.x,.10f,2*counterDeskHalfSize.y},.83f,8);
  box(m,{-1.07f,.79f,-.478f},{4.50f,.044f,.017f},0,7);
  box(m,{-1.07f,.10f,-.518f},{4.32f,.17f,.036f},.12f,8);
  for(float x:{-2.55f,-1.07f,.41f}){
   box(m,{x,.43f,-.533f},{1.36f,.56f,.038f},.1f,8);
   box(m,{x,.43f,-.508f},{1.28f,.47f,.025f},.71f,8);
   box(m,{x,.52f,-.491f},{.30f,.045f,.021f},0,7);
   box(m,{x+.57f,.26f,-.485f},{.044f,.043f,.022f},1,6);
  }
  box(m,{-.85f,.30f,-1.55f},{.70f,.60f,.53f},.63f,8);
  box(m,{-.85f,.624f,-1.55f},{.76f,.065f,.60f},.12f,8);
  box(m,{.65f,.954f,-.88f},{.61f,.13f,.42f},.72f,8);
  box(m,{.65f,1.11f,-.98f},{.52f,.22f,.24f},.15f,8);
  box(m,{.65f,1.16f,-.852f},{.40f,.066f,.024f},1,6);

  box(m,{-.36f,2.21f,-3.76f},{1.34f,.93f,.10f},0,7);
  box(m,{-.36f,2.21f,-3.700f},{1.27f,.85f,.028f},.87f,8);
  const vec3 seal(-.36f,2.29f,-3.68f);
  for(int blade=0;blade<4;++blade){
   const float angle=blade*Pi*.5f;
   const vec3 axis(cosf(angle),sinf(angle),0);
   const vec3 side(-axis.y,axis.x,0);
   tri(m,seal,seal+axis*.29f-side*.03f,seal+axis*.14f+side*.13f,1,6);
  }
  box(m,{-.36f,1.94f,-3.679f},{.52f,.042f,.025f},0,7);
  for(float x:{-2.40f,1.07f}){
   tube(m,{x,4.16f,-1.14f},{x,2.79f,-1.14f},.022f,.022f,8,.35f,8);
   tube(m,{x,2.81f,-1.14f},{x,2.61f,-1.14f},.10f,.26f,10,.78f,8);
   tube(m,{x,2.62f,-1.14f},{x,2.587f,-1.14f},.23f,.23f,10,1,6);
  }
  for(int display=0;display<counterDisplayCount;++display){
   const vec2 at=counterDisplayPosition(display);
   const auto position=[&](float x,float y,float z){return vec3(at.x+x,y,at.y+z);};
   box(m,position(0,.055f,0),{.88f,.11f,.69f},.12f,8);
   box(m,position(0,.225f,0),{.64f,.25f,.53f},.56f,8);
   box(m,position(0,.388f,0),{2*counterDisplayHalfSize.x,.087f,2*counterDisplayHalfSize.y},.83f,8);
   box(m,position(0,.363f,.389f),{.99f,.034f,.028f},.12f,8);
   box(m,position(0,.184f,.274f),{.28f,.047f,.025f},1,6);
   for(float x:{-.45f,.45f})
    box(m,position(x,.433f,.32f),{.060f,.011f,.069f},0,7);
  }

  // The lift really sits in the side wall. Its frame and track stay visible in perspective.
  for(float side:{-1.f,1.f}){
   box(m,{side*4.66f,1.40f,2.44f},{.21f,2.80f,2.20f},.1f,8);
   for(float z:{1.95f,2.93f}){
    box(m,{side*4.526f,1.38f,z},{.09f,2.48f,.88f},.75f,8);
    box(m,{side*4.465f,1.63f,z},{.022f,.046f,.76f},1,6);
   }
   for(float z:{1.43f,3.45f})
    box(m,{side*4.48f,1.43f,z},{.23f,2.80f,.11f},.86f,8);
   box(m,{side*4.47f,2.84f,2.44f},{.24f,.13f,2.20f},0,7);
   box(m,{side*counterLanding.x,.012f,counterLanding.y},{counterLandingWidth,.020f,1.56f},.9f,8);
   for(float z:{1.73f,3.15f})box(m,{side*counterLanding.x,.024f,z},{counterLandingWidth,.012f,.056f},1,6);
   if(side<0)for(float z:{1.95f,2.93f})
    box(m,{side*4.465f,1.48f,z},{.022f,.046f,.76f},1,6);
  }
  spillwayMiniature(m);
  shadeCounterSurfaces(m);
  return m;
 }();
 static const auto models=[]{
  std::array<Mesh,std::size(counterOffers)> all;
  for(size_t item=0;item<all.size();++item){
   all[item]=counterModel(int(item));
   shadeCounterSurfaces(all[item]);
  }
  return all;
 }();
 Mesh stock,sprites;
 spriteRight=camera.right;
 const int talkFrame=accessibilityMode?0:int(screenAge*5.5f)%4;
 variationBillboard(sprites,counterClerk,camera.eye,1.08f,3,talkFrame,pigeonPose);
 for(int display=0;display<counterDisplayCount;++display){
  const vec2 at=counterDisplayPosition(display);
  const int item=counterItemAt(court.floor,court.seed,display%counterStockSize,display/counterStockSize);
  if(ownsCounterItem(item)){
   box(stock,{at.x,.438f,at.y},{.56f,.038f,.28f},1,7);
   box(stock,{at.x,.46f,at.y},{.36f,.016f,.076f},1,6);
   continue;
  }
  const float turn=.42f+(display==selected&&!accessibilityMode?sinf(screenAge*2.f)*.21f:0);
  const vec3 position(at.x,.431f,at.y);
  if(item==KikoItem){
   piece(sprites,position,camera.eye,.3f,4,PieceSize::Pawn,0);
   continue;
  }
  auto pose=glm::rotate(glm::translate(mat4(1),position),turn,{0,1,0});
  if(item==ScooterItem)pose=glm::rotate(glm::scale(pose,vec3(.62f)),.64f,{0,1,0});
  for(auto vertex:models[item]){
   vertex.p=worldAt(pose,vertex.p);stock.push_back(vertex);
  }
 }
 const float step=accessibilityMode?0.f:.035f*std::abs(sinf(screenAge*17.f))*std::min(1.f,glm::length(counterWalkVelocity));
 const float heading=nearSurf()&&glm::length(counterWalkVelocity)<.1f?
                     Pi+.64f:counterWalkerHeading;
 const int actor=playerActor(roles[onlineSeat==1],rookActor(equippedRook()));
 const int frame=actor==visitor::fish&&glm::dot(counterWalkVelocity,counterWalkVelocity)>.08f?
                 visitor::stride(screenAge*12.f):0;
 piece(sprites,{counterWalker.x,frame?0.f:step,counterWalker.y},camera.eye,heading,
       actor,PieceSize::Rook,0,runRookMaterial(equippedRook()),0,0,1,frame);
 glEnable(GL_DEPTH_TEST);
 glUseProgram(dungeonProgram);glUniformMatrix4fv(dungeonVP,1,GL_FALSE,glm::value_ptr(camera.vp));
 drawMesh(1,room);
 useFlatInk(camera.vp);drawMesh(1,furniture);drawMesh(1,stock);
 glUseProgram(prog);glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(camera.vp));
 glUniform3fv(uEye,1,glm::value_ptr(camera.eye));drawMesh(4,sprites);
 glDisable(GL_DEPTH_TEST);
}
