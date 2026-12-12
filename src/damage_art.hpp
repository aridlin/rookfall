#pragma once

// Expose the torn backing, fixing holes and one dangling corner of the frame.
static void bakeBrokenFixture(FloorRelief& p,size_t slot){
 const float lean=slot%2?1.f:-1.f;
 p.plate(-.89f,1.43f,1.78f,1.21f,8,.84f);
 p.stroke({-.94f,2.64f},{.94f,2.64f},.07f,8,.82f);
 for(float side:{-1.f,1.f}){
  p.disk({side*.73f,2.5f},.052f,7);
  p.stroke({side*.87f,2.63f},{side*.94f,side==lean?1.87f:2.41f},.065f,8,.86f);
 }
 p.face({lean*.86f,2.64f},{lean*.32f,2.64f},{lean*.8f,2.22f},8,.63f,.056f);
 p.stroke({lean*.57f,2.36f},{lean*.85f,2.06f},.048f,6,1,.07f);
 for(int i=0;i<5;++i){
  vec2 root(0,1.98f);
  vec2 d(cosf(i*1.257f),sinf(i*1.257f));
  vec2 bend=root+d*.32f,end=bend+vec2(d.x-.32f*d.y,d.y+.32f*d.x)*.39f;
  p.stroke(root,bend,.055f,7);
  p.stroke(bend,end,.03f,7);
  p.face(end,end+d*.36f,end+vec2(-d.y,d.x)*.035f,7);
 }
 for(int j=0;j<10;++j){
  float x=((j*7+slot)%11-5.f)*.17f;
  float z=.18f+((j*3+slot)%7)*.105f;
  vec3 center=p.at({x,.045f},z);
  vec3 a=center-p.right*.12f,b=center+p.right*.12f,c=center+p.normal*.12f;
  vec3 peak=center+vec3(0,.09f+.047f*(j%4),0);
  tri(p.mesh,a,peak,c,.74f,8);
  tri(p.mesh,c,peak,b,j%3?.38f:1.f,j==3?6:8);
  tri(p.mesh,b,peak,a,.55f,8);
 }
}
static void bakeBlastMarks(Mesh& mesh){
 for(auto m:battleDamage.marks)if(m){
  vec2 origin=blastCenter(m);
  auto at=[&](vec2 v){return vec3(origin.x+v.x,.019f,origin.y+v.y);};
  const auto& circle=unitCircle(16);
  for(int j=0;j<16;++j){
   vec2 d(circle[j].x,circle[j].y),e(circle[j+1].x,circle[j+1].y);
   unsigned seed=(m*2654435761u)^(unsigned(j)*2246822519u);
   auto edge=[&](int i){return .26f+.03f*float(((unsigned(i%16)*2246822519u)^(m*2654435761u))>>29);};
   vec2 a=d*edge(j),b=e*edge(j+1);
   tri(mesh,at({}),at(b),at(a),.52f,8);
   if(seed&0x20000000)tri(mesh,at(a),at(b),at(a*1.52f),.77f,8);
   if((seed>>26)%3)continue;
   vec2 side(-d.y,d.x);
   vec2 kink=a*1.5f+side*.09f;
   vec2 tip=kink+d*(.16f+.033f*(seed>>29))-side*.12f;
   tri(mesh,at(a),at(a+side*.05f),at(kink),.2f,8);
   tri(mesh,at(kink),at(kink+side*.038f),at(tip),.27f,8);
   tri(mesh,at(kink),at(kink+side*.03f),at(kink+d*.14f+side*.21f),.39f,8);
  }
 }
}
