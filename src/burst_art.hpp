#pragma once

// Ground-plane marks stay legible in the ceiling view. No new entities are
// spawned: each mark replaces the sparks in one slot of the existing ring.
static bool drawImpactMark(Mesh& mesh,const WorldBurst& burst,float time){
 const auto kind=burst.kind;
 if(kind<BurstKind::Ram&&kind!=BurstKind::Repair&&kind!=BurstKind::Royal)return false;
 const vec2 bias=burst.bias;
 const float len2=glm::dot(bias,bias);
 const vec2 axis=len2>.0001f?bias*(1.f/std::sqrt(len2)):vec2(0,-1);
 const vec3 along(axis.x,0,axis.y),side(axis.y,0,-axis.x);
 const float beat=accessibilityMode?.55f:time*(2-time);
 const float width=accessibilityMode?.055f:.074f-.045f*time;
 const vec3 center(burst.point.x,.075f,burst.point.z);
 auto point=[&](float x,float y){return center+side*x+along*y;};
 auto line=[&](vec3 a,vec3 b,float w,int ink){
  const vec3 d=b-a;
  const float length=std::sqrt(d.x*d.x+d.z*d.z);
  if(length<.001f)return;
  const vec3 edge=vec3(d.z,0,-d.x)*(w/length);
  quad(mesh,a-edge,a+edge,b+edge,b-edge,1,ink);
 };
 const float r=.36f+.54f*beat;
 switch(kind){
 case BurstKind::Ram:
 case BurstKind::Fold:
 case BurstKind::Fork:{
  for(float sign:{-1.f,1.f}){
   if(kind==BurstKind::Ram){
    line(point(sign*.25f,-r),point(sign*.25f,.31f),width,6);
    line(point(sign*.47f,.17f),point(0,.61f),width,7);
   }else if(kind==BurstKind::Fold){
    line(point(sign*r,-.50f),point(sign*.19f,.04f),width,6);
    line(point(sign*.19f,.04f),point(sign*r,.26f),width,7);
   }else line(point(0,-.08f),point(sign*r,.78f),width,6);
  }
  if(kind==BurstKind::Fork)line(point(0,-.55f),point(0,-.08f),width,7);
  break;
 }
 case BurstKind::Staple:
  for(float sign:{-1.f,1.f})line(point(sign*.34f,.39f),point(sign*.34f,-.41f),width,7);
  line(point(-.34f,.39f),point(.34f,.39f),width*1.6f,6);
  break;
 case BurstKind::ShortCircuit:
  line(point(-r,-.32f),point(-.05f,.24f),width,6);
  line(point(-.05f,.24f),point(.02f,-.10f),width,7);
  line(point(.02f,-.10f),point(r,.38f),width,6);
  break;
 case BurstKind::Snare:
 case BurstKind::Bellows:{
  const auto& circle=unitCircle(4);
  const float outside=kind==BurstKind::Bellows?2.45f:1.04f;
  for(int i=0;i<4;i++){
   vec3 dir(circle[i].x,0,circle[i].y),across(dir.z,0,-dir.x);
   const vec3 tip=center+dir*(outside*(.85f-.56f*beat));
   line(tip,tip+dir*.32f+across*.16f,width,6);
   line(tip,tip+dir*.32f-across*.16f,width,6);
  }
  break;
 }
 case BurstKind::Guard:
 case BurstKind::Seal:{
  for(float sign:{-1.f,1.f}){
   const float span=kind==BurstKind::Guard?.68f:.33f;
   line(point(sign*span,0),point(0,r),width,6);
   line(point(sign*span,0),point(0,-r),width,7);
  }
  break;
 }
 case BurstKind::Repair:
  // Keep the pickup symbol outside the rook's base.
  for(float sign:{-1.f,1.f}){
   const float x=sign*(.62f+.14f*beat);
   line(point(x-.13f,0),point(x+.13f,0),width,6);
   line(point(x,-.14f),point(x,.14f),width,6);
  }
  break;
 case BurstKind::CrownBreak:
 case BurstKind::Royal:{
  const auto& circle=unitCircle(6);
  for(int i=0;i<6;i++){
   const vec3 d(circle[i].x,0,circle[i].y),cross(d.z,0,-d.x);
   vec3 root=center+d*(kind==BurstKind::CrownBreak?.5f+beat:r);
   tri(mesh,root+cross*.13f,root-cross*.13f,root+d*.30f+vec3(0,.14f,0),1,i%2?7:6);
  }
  break;
 }
 default:break;
 }
 return true;
}
static void drawWorldBursts(Mesh& mesh,const ViewVolume& view){
 const auto& circle=unitCircle(14);
 // Keep simultaneous crowd hits from covering the silhouettes. Marks carry
 // gameplay information and always draw. Spend the spark budget newest first.
 int sparkBudget=accessibilityMode?18:72;
 for(unsigned offset=0;offset<worldBursts.size();++offset){
  const auto& burst=worldBursts[(nextWorldBurst+worldBursts.size()-1-offset)%worldBursts.size()];
  const auto& style=burstStyles[int(burst.kind)];
  if(burst.age>=style.lifetime||!view.containsSphere(burst.point,2.4f))continue;
  const float time=burst.age/style.lifetime,fade=1.f-time;
  const float travel=1.f-fade*fade;
  if(drawImpactMark(mesh,burst,time))continue;
  if(accessibilityMode&&burst.kind==BurstKind::Dust)continue;
  const int rays=std::min(sparkBudget,accessibilityMode?std::min(style.rays,3):style.rays);
  if(rays<3)continue;
  sparkBudget-=rays;
  int phase=int(burst.seed%14);
  for(int i=0;i<rays;i++){
   const auto& angle=circle[(i*14/rays+phase)%14];
   const float size=.64f+.53f*hash(int(burst.seed%104729)*19+i);
   vec3 radial(angle.x,0,angle.y),side(-angle.y,0,angle.x);
   const float raise=(.35f+.5f*size)*travel-.72f*time*time;
   vec3 head=burst.point+((radial+vec3(burst.bias.x,0,burst.bias.y)*.25f)*(travel*style.travel*size));
   head.y=std::max(.05f,head.y+raise);
   vec3 tail=head-radial*(style.streak*size*(.35f+fade));
   tail.y=std::max(.04f,tail.y-.12f*fade);
   float width=.054f*fade+.012f;
   tri(mesh,head,tail-side*width,tail+side*width,1,i%3==0?7:6);
   if(!accessibilityMode&&style.dust>0&&i%2==0){
    float distance=style.dust*travel;
    vec3 at(burst.point.x+radial.x*distance,.055f,burst.point.z+radial.z*distance);
    float mark=.14f+.26f*travel;
    quad(mesh,at-side*mark,at+side*mark,at+side*mark+radial*.27f,at-side*mark+radial*.27f,fade*.56f,10);
   }
  }
 }
}
