#pragma once
static Mesh makeSpoolModel(int finish=0){
 Mesh mesh;
 auto band=[&](float a,float b,float r,float R,int ink){tube(mesh,{0,a,0},{0,b,0},r,R,12,1,ink);};
 band(-.06f,.06f,.105f,.105f,7); // axle visible between the two flared cheeks
 for(float side:{-1.f,1.f}){
  band(side*.035f,side*.11f,.16f,.31f,7);
  band(side*.11f,side*.15f,.31f,.29f,6);
  band(side*.15f,side*.155f,.24f,.24f,5);
  band(side*.155f,side*.17f,.065f,.065f,7);
  for(int i=0;i<3;i++){
   float a=2*Pi*i/3,y=side*.16f;
   tri(mesh,{.08f*cosf(a),y,.08f*sinf(a)},{.235f*cosf(a),y,.235f*sinf(a)},
       {.215f*cosf(a+.58f),y,.215f*sinf(a+.58f)},1,7);
  }
 }
 finishWeapon(mesh,0,finish);
 return mesh;
}
static void drawSpool(Mesh& m){
 static const auto models=[]{
  std::array<Mesh,weaponStyleCount> all;
  for(int style=0;style<weaponStyleCount;++style)all[style]=makeSpoolModel(style);
  return all;
 }();
 const auto& model=models[equippedWeapon(SpoolSlot)];
 vec3 dir(g.dirX,0,g.dirZ);
 float phase=g.phase;
 float unload=smooth(0,spoolLaunch,phase);
 float rise=.45f*sinf(Pi*glm::clamp((phase-spoolLaunch)/(spoolTurn-spoolLaunch),0.f,1.f));
 float catchLift=.20f*smooth(spoolReturn,spoolCatch,phase);
 vec3 hand=vec3(g.x,.80f,g.z)+dir*.28f;
 vec3 bob=vec3(spool.x,.55f+rise+catchLift,spool.z)+dir*((1-unload)*-.24f);
 vec3 mid=.5f*(hand+bob);
 mid.y-=.14f*(1.f-smooth(spoolLaunch,spoolTurn,phase))+.045f;
 // Two bent sections form a thin taut cord. The drum rotates on its axle.
 tube(m,hand,mid,.014f,.014f,3,1,7);tube(m,mid,bob,.014f,.014f,3,1,7);
 mat4 pose=glm::translate(mat4(1),bob);
 pose=glm::rotate(pose,atan2f(g.dirX,g.dirZ),vec3(0,1,0));
 pose=glm::rotate(pose,1.04f+.21f*sinf(9.f*phase),vec3(0,0,1));
 float spin=phase<spoolReturn?phase:2*spoolReturn-phase;
 pose=glm::rotate(pose,spin*23,vec3(0,1,0));
 for(auto v:model){v.p=worldAt(pose,v.p);m.push_back(v);}
}

static vec3 drawRivetTool(Mesh& m,vec3 grip,vec3 direction,int finish){
 size_t first=m.size();
 vec3 tip=grip+direction*.80f;
 tube(m,grip,tip,.123f,.083f,8,.64f,8);
 tube(m,tip-direction*.16f,tip+direction*.055f,.106f,.096f,8,.17f,8);
 tube(m,grip+direction*.18f,grip+direction*.30f,.13f,.12f,8,1,6);
 finishWeapon(m,first,finish);
 return tip;
}
