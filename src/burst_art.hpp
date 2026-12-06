#pragma once

static void drawWorldBursts(Mesh& mesh,const ViewVolume& view){
 const auto& circle=unitCircle(14);
 for(const auto& burst:worldBursts){
  const auto& style=burstStyles[int(burst.kind)];
  if(burst.age>=style.lifetime||!view.containsSphere(burst.point,2.4f))continue;
  const float time=burst.age/style.lifetime,fade=1.f-time;
  const float travel=1.f-fade*fade;
  int phase=int(burst.seed%14);
  for(int i=0;i<style.rays;i++){
   const auto& angle=circle[(i*14/style.rays+phase)%14];
   const float size=.64f+.53f*hash(int(burst.seed%104729)*19+i);
   vec3 radial(angle.x,0,angle.y),side(-angle.y,0,angle.x);
   const float raise=(.35f+.5f*size)*travel-.72f*time*time;
   vec3 head=burst.point+((radial+vec3(burst.bias.x,0,burst.bias.y)*.25f)*(travel*style.travel*size));
   head.y=std::max(.05f,head.y+raise);
   vec3 tail=head-radial*(style.streak*size*(.35f+fade));
   tail.y=std::max(.04f,tail.y-.12f*fade);
   float width=.054f*fade+.012f;
   tri(mesh,head,tail-side*width,tail+side*width,1,i%3==0?7:6);
   if(style.dust>0&&i%2==0){
    float distance=style.dust*travel;
    vec3 at(burst.point.x+radial.x*distance,.055f,burst.point.z+radial.z*distance);
    float mark=.14f+.26f*travel;
    quad(mesh,at-side*mark,at+side*mark,at+side*mark+radial*.27f,at-side*mark+radial*.27f,fade*.56f,10);
   }
  }
 }
}
