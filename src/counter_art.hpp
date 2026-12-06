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

 }
 return m;
}

static void drawCounterStage(float x,float y,float width,float height){
 static const auto models=[]{
  std::array<Mesh,std::size(counterOffers)> all;
  for(size_t i=0;i<all.size();++i)all[i]=counterModel(int(i));
  return all;
 }();
 Mesh m,sprites;
 box(m,{0,-.52f,-.03f},{8.9f,.70f,2.1f},.17f,8);
 box(m,{0,-.17f,.0f},{9.0f,.26f,2.16f},1,5);
 box(m,{0,-.47f,1.03f},{8.8f,.056f,.032f},1,6);
 for(int slot=0;slot<counterStockSize;++slot){
  float pos=(slot-2)*1.68f;
  bool selected=slot==counterSelection;
  box(m,{pos,-.026f,.02f},{1.37f,.048f,1.37f},selected?1:.09f,selected?6:8);
  box(m,{pos,.005f,.02f},{1.26f,.017f,1.25f},.74f,8);
  int item=counterItemAt(court.floor,court.seed,slot);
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
 float halfWidth=std::max(4.66f,1.34f*aspect),halfHeight=halfWidth/aspect;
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
