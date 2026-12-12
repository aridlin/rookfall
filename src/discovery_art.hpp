#pragma once

static Mesh discoveryModel(bool field,bool opened){
 Mesh m;
 mat4 frame(1.f);
 auto plate=[&](vec3 at,vec3 size,int surface){
  const float tone=surface==5?.81f:landmarkTone(surface);
  b(m,frame,at,size,tone,landmarkMaterial(surface));
 };
 // The camera's enamel housing, exposed brackets and black recessed fittings
 // repeat here at a smaller scale. The top silhouette identifies the contents.
 for(float side:{-.39f,.39f}){
  plate({side,.08f,0},{.17f,.16f,.60f},7);
  plate({side,.17f,0},{.115f,.025f,.48f},8);
 }
 plate({0,.23f,0},{.88f,.30f,.58f},7);
 plate({0,.25f,.307f},{.71f,.20f,.044f},8);
 plate({0,.19f,.331f},{.63f,.030f,.045f},6);
 for(float side:{-.29f,.29f}){
  plate({side,.276f,.336f},{.08f,.055f,.025f},7);
  plate({side,.276f,.354f},{.036f,.027f,.009f},5);
 }
 if(opened){
  plate({0,.394f,0},{.77f,.022f,.47f},7);
  plate({0,.55f,-.292f},{.90f,.33f,.08f},8);
  plate({0,.563f,-.246f},{.73f,.22f,.024f},7);
  plate({0,.69f,-.237f},{.67f,.032f,.037f},6);
  return m;
 }
 plate({0,.40f,0},{.96f,.15f,.65f},8);
 plate({0,.48f,0},{.80f,.02f,.49f},5);
 for(float side:{-.34f,.34f})plate({side,.485f,0},{.06f,.025f,.60f},7);
 if(field){
  plate({0,.50f,0},{.28f,.02f,.082f},6);
  plate({0,.51f,0},{.082f,.025f,.25f},6);
 }else{
  for(int j=0;j<3;++j)plate({(j-1)*.12f,.501f,0},{.059f,.026f,.23f},j==1?6:7);
 }
 return m;
}
static void drawTreasure(Mesh& m,const ViewVolume& view){
 vec3 p(treasure.at.x,0,treasure.at.y);
 if(!chestPresent()||!view.containsSphere(p,2.f))return;
 const bool opened=discoveryOpened(chestBit);
 const float t=treasure.age;
 const float lift=opened?(accessibilityMode?1.f:smooth(chestStop,.36f,t)):0.f;
 const mat4 frame=glm::translate(mat4(1),p);
 const auto hinge=glm::rotate(glm::translate(frame,{0,.48f,-.37f}),-lift*1.94f,vec3(1,0,0));
 auto plate=[&](const mat4& model,vec3 pos,vec3 size,int ink){
  b(m,model,pos,size,landmarkTone(ink),landmarkMaterial(ink));
 };
 plate(frame,{0,.23f,0},{1.25f,.42f,.74f},7);
 plate(frame,{0,.45f,0},{1.31f,.07f,.80f},5);
 plate(frame,{0,.49f,0},{1.12f,.025f,.61f},7);
 plate(frame,{0,.22f,.378f},{1.10f,.23f,.025f},8);
 plate(hinge,{0,.11f,.37f},{1.29f,.22f,.76f},8);
 plate(hinge,{0,.24f,.37f},{1.20f,.065f,.57f},5);
 for(float x:{-.46f,.46f}){
  plate(frame,{x,.23f,0},{.11f,.46f,.81f},6);
  plate(hinge,{x,.14f,.37f},{.11f,.29f,.79f},6);
 }
 plate(hinge,{0,.0f,.78f},{.24f,.30f,.065f},5);
 plate(hinge,{0,.01f,.82f},{.09f,.13f,.025f},7);
 if(opened&&!treasure.prize&&t>=chestFlash&&t<1.46f&&!accessibilityMode){
  const float a=smooth(chestFlash,.64f,t),fade=1-smooth(1.f,1.46f,t);
  for(int i=0;i<7;i++){
   float h=(.42f+.66f*a-.16f*abs(i-3))*fade;
   if(h<=0)continue;
   auto ray=glm::rotate(glm::translate(frame,{(i-3)*.10f,.50f,0}),.19f*(3-i),vec3(0,0,1));
   plate(ray,{0,h*.5f,0},{.045f,h,.045f},i%2?5:6);
  }
  auto token=glm::rotate(glm::translate(frame,{0,.62f+.68f*a,.02f}),t*6.f,vec3(0,1,0));
  plate(token,{0,0,0},{.4f*fade,.50f*fade,.08f},7);
  for(float z:{-.05f,.05f})plate(token,{0,0,z},{.22f*fade,.3f*fade,.03f},6);
 }
}
static void drawDiscoveries(Mesh& m,const ViewVolume& view){
 drawTreasure(m,view);
 static const Mesh models[]={discoveryModel(false,false),discoveryModel(false,true),
                            discoveryModel(true,false),discoveryModel(true,true)};
 for(int i=0;i<2;++i){
  auto p=discoveryCenters[i];
  if(!view.containsSphere({p.x,.30f,p.y},.85f))continue;
  for(auto v:models[2*i+int(discoveryOpened(i))]){
   v.p+=vec3(p.x,0,p.y);
   m.push_back(v);
  }
 }
}
