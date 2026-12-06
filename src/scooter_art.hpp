#pragma once

static Mesh makeScooter(){
 Mesh mesh;
 for(float z:{-.73f,.98f}){
  tube(mesh,{-.132f,.20f,z},{.132f,.20f,z},.20f,.20f,12,.14f,8);
  tube(mesh,{-.142f,.20f,z},{.142f,.20f,z},.11f,.11f,10,.88f,8);
  tube(mesh,{-.152f,.20f,z},{.152f,.20f,z},.042f,.042f,8,1,6);
 }
 box(mesh,{0,.23f,.04f},{.36f,.15f,1.48f},.84f,8);
 box(mesh,{0,.312f,.01f},{.31f,.026f,1.25f},.29f,8);
 box(mesh,{0,.25f,-.58f},{.38f,.045f,.115f},1,6);
 for(float x:{-.095f,.095f})tube(mesh,{x,.19f,.99f},{x,.46f,.92f},.043f,.044f,7,.54f,8);
 tube(mesh,{0,.35f,.86f},{0,1.10f,.78f},.05f,.06f,8,.69f,8);
 tube(mesh,{-.43f,1.10f,.78f},{.43f,1.10f,.78f},.046f,.046f,8,.27f,8);
 for(float x:{-.37f,.37f})box(mesh,{x,1.10f,.78f},{.18f,.085f,.10f},.43f,8);
 box(mesh,{0,.96f,.86f},{.24f,.15f,.12f},.74f,8);
 box(mesh,{0,.96f,.93f},{.16f,.083f,.021f},1,6);
 return mesh;
}
static void drawScooter(Mesh& mesh,vec3 player){
 static const Mesh model=makeScooter();
 mat4 pose=glm::rotate(glm::translate(mat4(1),player),scooter.yaw,{0,1,0});
 for(auto vertex:model){
  vertex.p=worldAt(pose,vertex.p);mesh.push_back(vertex);
 }
 vec2 heading=scooterDirection(scooter.yaw);
 vec3 dir(heading.x,0,heading.y),side(dir.z,0,-dir.x);
 for(int i=-1;i<=1;i+=2){
  float beat=.64f+.32f*sinf(g.clock*23.f+i);
  vec3 from=player-dir*.77f+side*(i*.20f)+vec3(0,.034f,0);
  tri(mesh,from-side*.027f,from+side*.027f,from-dir*beat,1,6);
 }
}
