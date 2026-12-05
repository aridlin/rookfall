#pragma once
static void drawMint(Mesh &m){
 if(glm::length(mintCenter-vec2(g.x,g.z))>13.f)return;
 mat4 frame=glm::translate(mat4(1),vec3(mintCenter.x,0,mintCenter.y));
 if(mintTurned)frame=glm::rotate(frame,Pi*.5f,{0,1,0});
 auto block=[&](vec3 at,vec3 size,int ink){b(m,frame,at,size,1,ink);};
 // Two die beds separated by a raised brass seam.
 block({0,.028f,0},{2.59f,.04f,2.59f},7);
 for(int side:{-1,1}){
  bool live=mintSide()==side&&(mint.warning>0||mintStrike>0);
  float x=.625f*side;
  block({x,.058f,0},{1.19f,.04f,2.42f},live?6:5);
  for(int j=0;j<4;j++){
   vec3 a(x-.48f,.083f,-.89f+j*.52f),b=a+vec3(.95f,0,.32f);
   vec3 width(0,0,live?.075f:.025f);
   quad(m,worldAt(frame,a),worldAt(frame,a+width),worldAt(frame,b+width),worldAt(frame,b),1,live?7:6);
  }
 }
 // The press sits behind the plate so the moving die cannot hide the rook.
 for(float side:{-1.f,1.f}){
  block({side*.99f,.4f,-1.30f},{.16f,.8f,.17f},7);
  block({side*.99f,.46f,-1.30f},{.075f,.57f,.19f},5);
 }
 block({0,.87f,-1.30f},{2.20f,.22f,.28f},7);
 block({0,.89f,-1.30f},{1.94f,.065f,.30f},6);
 for(int side:{-1,1}){
  float slide=side==mintSide()?std::min(1.f,mintStrike/.055f):0.f;
  float y=.54f-.36f*slide;
  block({side*.59f,(.8f+y)*.5f,-1.21f},{.13f,.8f-y,.13f},7);
  block({side*.59f,y,-1.21f},{.76f,.18f,.48f},7);
  block({side*.59f,y+.02f,-1.21f},{.61f,.07f,.50f},5);
 }
 for(int j=0;j<5;j++){
  bool filled=mint.charge>=j+1.f;
  block({(j-2)*.40f,.085f,1.14f},{.28f,.02f,.10f},filled?6:7);
 }
}
