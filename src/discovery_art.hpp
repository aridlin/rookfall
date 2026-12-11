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
static void drawDiscoveries(Mesh& m,const ViewVolume& view){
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
