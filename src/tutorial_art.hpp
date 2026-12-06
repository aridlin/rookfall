#pragma once

static void lessonBeacon(Mesh& m,vec2 at,float span){
 float rise=accessibilityMode?0:std::sin(g.clock*4)*.06f;
 vec3 p(at.x,.10f+rise,at.y);
 for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
  vec3 corner=p+vec3(x*span,0,z*span);
  auto bar=[&](vec3 shift){
   box(m,corner+shift*.5f,{std::abs(shift.x)+.046f,.026f,std::abs(shift.z)+.046f},1,7);
   box(m,corner+shift*.5f+vec3(0,.022f,0),{std::abs(shift.x)+.025f,.016f,std::abs(shift.z)+.025f},1,5);
  };
  bar({-x*.20f,0,0});bar({0,0,-z*.20f});
 }
}
static void drawLessonCues(Mesh& m,const ViewVolume& view){
 if(auto* seal=firstLessonSeal())if(view.containsSphere({seal->x,.2f,seal->z},.90f))
  lessonBeacon(m,{seal->x,seal->z},.37f);
 if(needsLesson(FindLesson)){
  const vec2 rook(g.x,g.z);
  for(int i=0;i<2;++i){
   vec2 at=discoveryCenters[i];
   if(!discoveryOpened(i)&&glm::distance(rook,at)<5.2f&&dungeon.clear(rook.x,rook.y,at.x,at.y,.03f)&&
      view.containsSphere({at.x,.3f,at.y},.83f))lessonBeacon(m,at,.54f);
  }
 }
 vec2 rook(g.x,g.z),safe=suggestedDodge(),offset=safe-rook;
 float span=glm::length(offset);
 if(span<.20f)return;
 vec2 forward=offset/span,across(-forward.y,forward.x);
 auto point=[&](float along,float side,float height){
  vec2 p=rook+forward*along+across*side;
  return vec3(p.x,height,p.y);
 };
 for(float fraction:{.60f,.89f}){
  float tip=span*fraction,back=std::max(.08f,tip-.34f);
  tri(m,point(tip,0,.056f),point(back,.24f,.056f),point(back,-.24f,.056f),1,7);
  tri(m,point(tip-.075f,0,.059f),point(back+.037f,.145f,.059f),point(back+.037f,-.145f,.059f),1,5);
 }
}
