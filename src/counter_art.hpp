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

static constexpr float counterTabGap=2.f;
static void drawCounterStage(float x,float y,float width,float height){
 constexpr float slotPitch=1.68f;
 static const auto models=[]{
  std::array<Mesh,std::size(counterOffers)> all;
  for(size_t i=0;i<all.size();++i)all[i]=counterModel(int(i));
  return all;
 }();
 Mesh m,sprites;
 box(m,{0,-.52f,-.03f},{8.24f,.70f,2.1f},.17f,8);
 box(m,{0,-.17f,.0f},{8.32f,.26f,2.16f},1,5);
 box(m,{0,-.47f,1.03f},{8.24f,.056f,.032f},1,6);
 for(int slot=0;slot<counterStockSize;++slot){
  float pos=(slot-(counterStockSize-1)*.5f)*slotPitch;
  bool selected=slot==counterSelection;
  box(m,{pos,-.026f,.02f},{1.37f,.048f,1.37f},selected?1:.09f,selected?6:8);
  box(m,{pos,.005f,.02f},{1.26f,.017f,1.25f},.74f,8);
  int item=counterItemAt(court.floor,court.seed,slot,counterShelf);
  if(ownsCounterItem(item)){
   box(m,{pos,.047f,.02f},{.69f,.058f,.36f},.24f,8);
   box(m,{pos,.08f,.02f},{.44f,.024f,.093f},1,6);
   continue;
  }
  float turn=selected&&!accessibilityMode?.47f+sinf(screenAge*1.7f)*.38f:.44f;
  if(item==KikoItem){
   spriteRight={1,0,0};
   piece(sprites,{pos,.026f,.02f},{0,4.0f,7.8f},-.44f,4,PieceSize::Pawn,0);
   continue;
  }
  mat4 pose=glm::rotate(glm::translate(mat4(1),{pos,.025f,0}),turn,{0,1,0});
  if(item==ScooterItem)pose=glm::rotate(glm::scale(pose,vec3(.67f)),.64f,{0,1,0});
  for(auto vertex:models[item]){
   vertex.p=worldAt(pose,vertex.p);m.push_back(vertex);
  }
 }
 float aspect=width/height;
 float halfWidth=.5f*slotPitch*counterStockSize*width/(width+counterTabGap),halfHeight=halfWidth/aspect;
 mat4 vp=glm::ortho(-halfWidth,halfWidth,-halfHeight,halfHeight,.1f,30.f)*
         glm::lookAt(vec3(0,4.0f,7.8f),vec3(0,.05f,0),vec3(0,1,0));
 glViewport(int(x*fw/uw),int((uh-y-height)*fh/uh),int(width*fw/uw),int(height*fh/uh));
 glEnable(GL_DEPTH_TEST);useFlatInk(vp);drawMesh(1,m);
 if(!sprites.empty()){
  glUseProgram(prog);glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3f(uEye,0,4.0f,7.8f);
  drawMesh(4,sprites);
 }
 glDisable(GL_DEPTH_TEST);glViewport(0,0,fw,fh);
}
