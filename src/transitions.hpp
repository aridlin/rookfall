#pragma once

// One layer of flat ink over the feed. Keep the centre readable first.
static void irisOpen(vec2 center,float progress){
 // Keep the shared midpoint clock running. Only the local shutter is optional.
 if(accessibilityMode||progress>=1.f)return;
 if(progress<=0.f){rect(0,0,uw,uh,blackout);return;}
 const auto& circle=unitCircle(40);
 float reach=glm::length(vec2(std::max(center.x,uw-center.x),std::max(center.y,uh-center.y)));
 float radius=(reach+3.f)*(1.f-(1.f-progress)*(1.f-progress)*(1.f-progress));
 float outer=reach*1.35f;
 for(int i=0;i<40;i++){
  vec2 a(circle[i].x,circle[i].y),b(circle[i+1].x,circle[i+1].y);
  vec2 left=center+a*radius,right=center+b*radius;
  vec2 lipL=center+a*(radius+1.4f),lipR=center+b*(radius+1.4f);
  quad(ui,vec3(lipL,0),vec3(lipR,0),vec3(center+b*outer,0),vec3(center+a*outer,0),1,blackout);
  quad(ui,vec3(left,0),vec3(right,0),vec3(lipR,0),vec3(lipL,0),1,red);
 }
}
static void cutToCards(float age){
 if(age>=.17f)return;
 float settle=1.f-smooth(0.f,.17f,age);
 registrationCorners(3.f+settle*3,3.f+settle*3,uw-6-settle*6,uh-6-settle*6,5+15*settle,red);
}
