#pragma once

static Mesh makeChairModel(int style){
 if(style>=5)return finishes::seat(style);
 Mesh model;
 const mat4 pose(1);
 if(style==1){
  // An open wrestling chair with a rounded back and crossed tubular feet.
  for(float side:{-.30f,.30f}){
   limb(model,pose,{.13f,side,-.55f},{1.35f,side,.24f},.043f,.043f,.77f,8,7);
   limb(model,pose,{.22f,side,.48f},{1.19f,side,-.52f},.035f,.035f,.25f,8,7);
   limb(model,pose,{1.27f,side,.28f},{1.50f,side,.39f},.043f,.034f,.78f,8,7);
   limb(model,pose,{1.50f,side,.39f},{1.55f,side*.73f,.61f},.034f,.034f,.78f,8,7);
  }
  tube(model,{1.55f,-.22f,.61f},{1.55f,.22f,.61f},.035f,.035f,7,.80f,8);
  tube(model,{.29f,-.30f,.38f},{.29f,.30f,.38f},.035f,.035f,7,.35f,8);
  box(model,{.83f,0,-.08f},{.091f,.55f,.49f},.31f,8);
  box(model,{.882f,0,-.08f},{.016f,.41f,.39f},1,6);
 }else if(style==4){
  // A broad shield back, three riveted ribs and angled legs.
  for(float side:{-.35f,.35f}){
   limb(model,pose,{.14f,side,-.55f},{1.25f,side,.25f},.049f,.052f,.58f,8,6);
   limb(model,pose,{.17f,side,.40f},{.91f,side,-.41f},.048f,.049f,.43f,8,6);
   limb(model,pose,{1.25f,side,.25f},{1.60f,side*.73f,.48f},.049f,.048f,.79f,8,6);
  }
  box(model,{.80f,0,-.17f},{.086f,.74f,.52f},.57f,8);
  mat4 shield=glm::rotate(mat4(1),-.48f,vec3(0,1,0));
  box(model,{1.08f,0,-.23f},{.49f,.74f,.090f},.61f,8,shield);
  box(model,{1.08f,0,-.18f},{.39f,.66f,.037f},.83f,8,shield);
  for(float y:{-.234f,0.f,.234f})
   box(model,{1.08f,y,-.146f},{.43f,.056f,.032f},1,6,shield);
 }else if(style==3){
  // A round folding stool with crossed tubular supports.
  vec3 center(.74f,0,0);
  tube(model,center-vec3(.043f,0,0),center+vec3(.043f,0,0),.34f,.34f,14,.83f,8);
  for(float side:{-.23f,.23f}){
   tube(model,{.75f,side,-.21f},{.03f,side,.24f},.041f,.039f,7,.55f,8);
   tube(model,{.75f,side,.21f},{.03f,side,-.24f},.041f,.039f,7,.72f,8);
  }
  box(model,{.31f,0,0},{.072f,.66f,.075f},1,6);
 }else if(style==2){
  // Four heavy legs, two armrests and a crenellated high back.
  for(float side:{-.30f,.30f}){
   box(model,{.43f,side,-.38f},{.76f,.094f,.10f},.29f,8);
   box(model,{.56f,side,.26f},{1.00f,.105f,.105f},.37f,8);
   box(model,{1.14f,side,.02f},{.11f,.11f,.55f},.77f,8);
   box(model,{1.31f,side,.25f},{.23f,.096f,.17f},.34f,8);
  }
  box(model,{.86f,0,-.03f},{.15f,.64f,.65f},.35f,8);
  box(model,{.949f,0,-.06f},{.052f,.46f,.48f},1,6);
  box(model,{1.28f,0,.273f},{.58f,.60f,.135f},.66f,8);
  box(model,{1.29f,0,.197f},{.33f,.41f,.023f},.31f,8);
  for(float tooth:{-.25f,0.f,.25f})box(model,{1.63f,tooth,.273f},{.20f,.125f,.151f},.87f,8);
 }else{
  for(float side:{-.28f,.28f}){
   limb(model,pose,{.12f,side,-.58f},{1.37f,side,.24f},.036f,.036f,.18,8);
   limb(model,pose,{.27f,side,.42f},{.93f,side,-.55f},.032f,.032f,.24,8);
  }
  box(model,{.79f,0,-.12f},{.086f,.64f,.57f},.49f,8);
  box(model,{1.27f,0,.24f},{.32f,.64f,.085f},.79f,8);
 }
 return model;
}
static void chair(Mesh& mesh,const mat4& pose,int style){
 static const auto models=[]{
  std::array<Mesh,weaponStyleCount> all;
  for(int style=0;style<weaponStyleCount;++style)all[style]=makeChairModel(style);
  return all;
 }();
 appendPosedWeapon(mesh,models[style],pose);
}

// The folded chair rotates around its grip and sweeps horizontally through
// the firing direction on the hit tick. The two rails trace the actual seat.
static mat4 chairSweepPose(vec3 position,float heading,float phase){
 const float wind=smooth(0.f,.17f,phase),strike=smooth(.16f,.30f,phase);
 const float settle=smooth(.31f,.55f,phase);
 const float yaw=heading-Pi*.5f+.24f+1.23f*wind-2.94f*strike+.54f*settle;
 const float lift=.42f*wind-.53f*strike+.16f*settle;
 mat4 grip=glm::rotate(glm::translate(mat4(1),position+vec3(0,.68f,0)),yaw,{0,1,0});
 grip=glm::rotate(grip,lift,{0,0,1});
 grip=glm::rotate(grip,.98f-.24f*wind,{1,0,0});
 const float appear=smooth(0.f,.047f,phase)*(1.f-smooth(.46f,.61f,phase));
 return glm::scale(grip,vec3(appear));
}
static void drawChairSweep(Mesh& mesh,vec3 position,float heading,float phase){
 const auto pose=chairSweepPose(position,heading,phase);
 chair(mesh,pose,equippedWeapon(Chair));
 addKit(mesh,pose,Chair,mastery.form[Chair]);
 if(accessibilityMode||phase<.18f||phase>.36f)return;
 std::array<mat4,6> poses;
 for(size_t i=0;i<poses.size();++i)
  poses[i]=chairSweepPose(position,heading,phase-.075f+.015f*i);
 for(float rail:{-.24f,.24f}){
  for(int i=1;i<6;++i){
   const float width=.008f*i;
   vec3 a{1.30f-width,rail,.28f},b{1.30f+width,rail,.28f};
   quad(mesh,worldAt(poses[i-1],a),worldAt(poses[i-1],b),worldAt(poses[i],b),worldAt(poses[i],a),1,rail>0?6:7);
  }
 }
}

static Mesh makeSpoolModel(int style){
 if(style>=4)return finishes::reel(style);
 Mesh mesh;
 auto band=[&](float a,float b,float r,float R,int ink){tube(mesh,{0,a,0},{0,b,0},r,R,12,1,ink);};
 if(style==1){
  // Open flywheel flanges leave real holes between the spokes.
  band(-.16f,.16f,.081f,.081f,7);
  const auto& circle=unitCircle(14);
  for(float side:{-1.f,1.f}){
   const float bottom=side*.09f,top=side*.156f;
   for(int i=0;i<14;++i){
    const auto& a=circle[i];const auto& b=circle[i+1];
    const auto point=[](const CirclePoint& at,float r,float y){return vec3(at.x*r,y,at.y*r);};
    quad(mesh,point(a,.248f,bottom),point(b,.248f,bottom),point(b,.248f,top),point(a,.248f,top),.36f,8);
    quad(mesh,point(a,.326f,bottom),point(b,.326f,bottom),point(b,.326f,top),point(a,.326f,top),.69f,8);
    quad(mesh,point(a,.248f,top),point(b,.248f,top),point(b,.326f,top),point(a,.326f,top),1,6);
    quad(mesh,point(a,.248f,bottom),point(b,.248f,bottom),point(b,.326f,bottom),point(a,.326f,bottom),.28f,8);
   }
   for(int i=0;i<5;++i){
    auto pose=glm::rotate(mat4(1),2*Pi*i/5,vec3(0,1,0));
    box(mesh,{.17f,side*.12f,0},{.23f,.06f,.055f},.83f,8,pose);
   }
  }
  return mesh;
 }
 if(style==2){
  // Thick hex flanges and six raised clamps give this reel a tool-like silhouette.
  band(-.11f,.11f,.115f,.115f,7);
  for(float side:{-1.f,1.f}){
   tube(mesh,{0,side*.075f,0},{0,side*.15f,0},.238f,.329f,6,.47f,8);
   tube(mesh,{0,side*.15f,0},{0,side*.183f,0},.329f,.299f,6,.71f,8);
   tube(mesh,{0,side*.184f,0},{0,side*.225f,0},.103f,.085f,6,1,6);
   for(int i=0;i<6;++i){
    mat4 brace=glm::rotate(mat4(1),i*2*Pi/6,vec3(0,1,0));
    box(mesh,{.267f,side*.184f,0},{.160f,.075f,.085f},.31f,8,brace);
   }
  }
  return mesh;
 }
 if(style==3){
  // A spool suspended inside a spherical cage, with an open belt channel.
  band(-.18f,.18f,.084f,.084f,7);
  for(float side:{-1.f,1.f}){
   tube(mesh,{0,side*.087f,0},{0,side*.114f,0},.178f,.206f,10,.64f,8);
   tube(mesh,{0,side*.266f,0},{0,side*.305f,0},.097f,.067f,8,1,6);
  }
  for(int rib=0;rib<6;++rib){
   const auto& radial=unitCircle(6)[rib];
   auto point=[&](int step){
    const float a=step*Pi/6;
    const float r=.08f+.245f*sinf(a);
    return vec3(r*radial.x,.277f*cosf(a),r*radial.y);
   };
   for(int step=0;step<6;++step)
    tube(mesh,point(step),point(step+1),.023f,.023f,5,.80f,8);
   vec3 stud=point(3);
   tube(mesh,stud*.94f,stud*1.12f,.044f,.034f,6,1,6);
  }
  return mesh;
 }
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
 return mesh;
}
static void drawSpool(Mesh& m,vec3 position){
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
 vec3 hand=position+vec3(0,.80f,0)+dir*.28f;
 vec3 bob=vec3(spool.x,.55f+rise+catchLift,spool.z)+dir*((1-unload)*-.24f);
 vec3 mid=.5f*(hand+bob);
 const bool returning=phase>=spoolReturn;
 const float tension=smooth(spoolLaunch,spoolTurn,phase)*(1.f-smooth(spoolReturn,spoolCatch,phase));
 mid.y-=.043f+.22f*(1.f-tension);
 if(returning&&!accessibilityMode){
  const float snap=std::sin((phase-spoolReturn)*27.f)*(1.f-smooth(spoolReturn,spoolCatch,phase));
  mid+=vec3(dir.z,0,-dir.x)*(.13f*snap);
 }
 // Two bent sections form a thin taut cord. The drum rotates on its axle.
 tube(m,hand,mid,.018f,.018f,3,1,7);tube(m,mid,bob,.018f,.018f,3,1,returning?6:7);
 if(returning){
  vec3 stop=glm::mix(hand,mid,.30f),start=glm::mix(hand,mid,.22f);
  tube(m,start,stop,.045f,.035f,4,1,6);
 }
 mat4 pose=glm::translate(mat4(1),bob);
 pose=glm::rotate(pose,atan2f(g.dirX,g.dirZ),vec3(0,1,0));
 pose=glm::rotate(pose,1.04f+.21f*sinf(9.f*phase),vec3(0,0,1));
 float spin=phase<spoolReturn?phase:2*spoolReturn-phase;
 pose=glm::rotate(pose,spin*23,vec3(0,1,0));
 appendPosedWeapon(m,model,pose);
 addKit(m,pose,SpoolSlot,mastery.form[SpoolSlot]);
}

static Mesh makeRivetTool(int style){
 if(style>=4)return finishes::rivet(style);
 Mesh model;
 auto barrel=[&](float a,float b,float r,float R,int sides,float tone,int ink){
  tube(model,{a,0,0},{b,0,0},r,R,sides,tone,ink);
 };
 if(style==1){
  barrel(-.11f,.74f,.098f,.067f,8,.52f,8);
  barrel(.71f,.855f,.108f,.093f,8,.68f,8);
  barrel(-.13f,.073f,.171f,.141f,8,.36f,8);
  for(int i=0;i<5;++i){
   float at=.13f+.112f*i;
   barrel(at,at+.052f,.148f,.148f,10,.88f,i%2?7:6);
  }
  for(float side:{-.14f,.14f})box(model,{.40f,-.073f,side},{.55f,.036f,.036f},.65f,8);
  box(model,{-.01f,-.129f,0},{.15f,.26f,.13f},.24f,8);
 }else if(style==2){
  barrel(.05f,.82f,.089f,.060f,8,.46f,8);
  box(model,{.16f,0,0},{.43f,.29f,.39f},.45f,8);
  box(model,{.06f,-.18f,0},{.18f,.28f,.14f},.23f,8);
  for(float side:{-.153f,.153f}){
   box(model,{.49f,0,side},{.36f,.25f,.11f},.72f,8);
   box(model,{.71f,0,side},{.24f,.174f,.075f},.32f,8);
   box(model,{.833f,0,side},{.019f,.148f,.075f},1,6);
  }
  box(model,{-.105f,.064f,0},{.16f,.145f,.22f},.68f,8);
 }else if(style==3){
  // An upright staple magazine and exposed breech sit beneath the barrel.
  barrel(-.12f,.80f,.083f,.054f,8,.35f,8);
  barrel(.77f,.855f,.096f,.074f,8,1,6);
  box(model,{.06f,.085f,0},{.34f,.23f,.25f},.69f,8);
  box(model,{.07f,-.20f,0},{.16f,.37f,.14f},.39f,8);
  for(float side:{-.127f,.127f}){
   tube(model,{.14f,.09f,side},{.76f,-.055f,side},.045f,.030f,6,.83f,8);
   box(model,{.47f,-.16f,side},{.38f,.078f,.066f},.65f,8);
   for(float x:{.36f,.47f,.58f})
    box(model,{x,-.06f,side},{.035f,.17f,.036f},1,6);
  }
  box(model,{.65f,-.09f,0},{.09f,.16f,.27f},.59f,8);
 }else{
  barrel(0,.80f,.123f,.083f,8,.64f,8);
  barrel(.64f,.855f,.106f,.096f,8,.17f,8);
  barrel(.18f,.30f,.13f,.12f,8,1,6);
 }
 return model;
}
static vec3 drawRivetTool(Mesh& mesh,vec3 grip,vec3 direction,int style){
 static const auto models=[]{
  std::array<Mesh,weaponStyleCount> all;
  for(int style=0;style<weaponStyleCount;++style)all[style]=makeRivetTool(style);
  return all;
 }();
 auto pose=glm::rotate(glm::translate(mat4(1),grip),atan2f(-direction.z,direction.x),vec3(0,1,0));
 appendPosedWeapon(mesh,models[style],pose);
 return grip+direction*.80f;
}
