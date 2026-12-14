#pragma once

// Solid silhouettes shared by the workshop turntable and the combat models.
// Material 8 keeps the same ordered screen-space dither as the dungeon.
namespace finishes {
static void strut(Mesh& m,vec3 a,vec3 b,float r,int ink=8,float tone=.47f){
 tube(m,a,b,r,r,7,ink==8?tone:1.f,ink);
}
static void orb(Mesh& m,vec3 center,float radius,float tone){
 for(int band=-3;band<3;++band){
  const float a=band*Pi/6,b=a+Pi/6;
  tube(m,center+vec3(0,radius*sinf(a),0),center+vec3(0,radius*sinf(b),0),
   radius*std::max(.01f,cosf(a)),radius*std::max(.01f,cosf(b)),14,tone+.055f*band,8);
 }
}
static void hammerHead(Mesh& m,int style){
 auto drum=[&](float a,float b,float r,float R,int ink,float shade=.52f){
  tube(m,{1.36f,0,a},{1.36f,0,b},r,R,16,ink==8?shade:1.f,ink);
 };
 if(style==5){ // Big Top
  drum(-.42f,.42f,.35f,.35f,8,.86f);
  for(int j=0;j<12;j+=2){
   const auto& circle=unitCircle(12);
   auto point=[&](int i,float z){return vec3(1.36f+.362f*circle[i].x,.362f*circle[i].y,z);};
   quad(m,point(j,-.41f),point(j+1,-.41f),point(j+1,.41f),point(j,.41f),1,6);
  }
  for(float sign:{-1.f,1.f}){
   drum(.38f*sign,.47f*sign,.40f,.40f,8,.18f);
   drum(.47f*sign,.52f*sign,.40f,.32f,6);
   drum(.52f*sign,.53f*sign,.22f,.22f,5);
   drum(.53f*sign,.54f*sign,.105f,.105f,6);
  }
 }else if(style==6){ // Eight Ball
  orb(m,{1.36f,0,0},.49f,.20f);
  strut(m,{.79f,0,0},{.95f,0,0},.117f,6);
  for(float s:{-1.f,1.f}){
   drum(.415f*s,.496f*s,.24f,.227f,5);
   for(float h:{-.074f,.074f}){
    vec3 p(1.36f,h,.49f*s);
    tube(m,p,p+vec3(0,0,.019f*s),.089f,.089f,10,1,7);
    tube(m,p,p+vec3(0,0,.022f*s),.039f,.039f,8,1,5);
   }
  }
 }else{ // The Verdict
  drum(-.19f,.19f,.235f,.235f,8,.38f);
  for(float s:{-1.f,1.f}){
   drum(.15f*s,.21f*s,.285f,.285f,6);
   drum(.21f*s,.35f*s,.258f,.18f,8,.57f);
   drum(.35f*s,.39f*s,.22f,.32f,8,.16f);
   drum(.39f*s,.50f*s,.32f,.32f,8,.45f);
   drum(.5f*s,.54f*s,.32f,.295f,8,.14f);
   drum(.54f*s,.55f*s,.225f,.225f,6);
  }
  strut(m,{.95f,0,0},{1.18f,0,0},.11f,8,.23f);
 }
}
static Mesh seat(int style){
 Mesh m;
 if(style==5){ // Diner booth with a ribbed vinyl cushion and chrome pedestal
  tube(m,{.10f,0,0},{.21f,0,0},.40f,.19f,12,.46f,8);
  strut(m,{.19f,0,0},{.76f,0,0},.097f);
  box(m,{.74f,0,0},{.135f,.93f,.77f},.23f,8);
  box(m,{.865f,0,0},{.14f,.92f,.77f},1,6);
  box(m,{1.12f,0,.342f},{.79f,.935f,.18f},.28f,8);
  for(int j=-2;j<=2;++j){
   box(m,{1.205f,j*.18f,.271f},{.58f,.158f,.29f},.81f,8);
   box(m,{1.45f,j*.18f,.267f},{.14f,.16f,.31f},1,6);
  }
 }else if(style==6){ // Swivel
  strut(m,{.21f,0,0},{.79f,0,0},.075f,6);
  for(int j=0;j<5;++j){
   auto p=unitCircle(5)[j];vec3 end(.165f,.42f*p.x,.42f*p.y);
   strut(m,{.31f,0,0},end,.052f);orb(m,end,.085f,.17f);
  }
  tube(m,{.70f,0,0},{.84f,0,0},.39f,.39f,10,.26f,8);
  strut(m,{.75f,0,.32f},{1.39f,0,.48f},.055f);
  box(m,{1.31f,0,.39f},{.37f,.71f,.13f},1,6);
  for(float y:{-.37f,.37f}){
   strut(m,{.77f,y,0},{1.025f,y,0},.034f);
   box(m,{1.01f,y,.03f},{.074f,.092f,.45f},.29f,8);
  }
 }else{ // Director
  for(float s:{-1.f,1.f}){
   for(float v:{-1.f,1.f})strut(m,{.08f,s*.38f,v*.34f},{.81f,-s*.38f,v*.34f},.042f);
   strut(m,{.72f,.4f*s,.32f},{1.53f,.4f*s,.32f},.038f);
   strut(m,{.75f,.4f*s,-.25f},{1.05f,.4f*s,-.25f},.032f);
   box(m,{1.05f,.4f*s,.04f},{.07f,.083f,.64f},.19f,8);
   box(m,{.77f,0,.32f*s},{.07f,.86f,.076f},.4f,8);
  }
  box(m,{.81f,0,0},{.048f,.8f,.68f},.21f,8);
  box(m,{1.35f,0,.32f},{.27f,.82f,.052f},.18f,8);
  for(int i=-2;i<=2;++i)
   box(m,{1.443f,.152f*i,.32f},{.075f,.101f,.07f},1,5);
  box(m,{1.23f,0,.32f},{.05f,.83f,.066f},1,6);
 }
 return m;
}
static Mesh reel(int style){
 Mesh m;
 if(style==4){
  box(m,{0,0,0},{.68f,.135f,.43f},.24f,8);
  box(m,{0,0,-.033f},{.605f,.14f,.24f},.86f,8);
  box(m,{0,0,.148f},{.43f,.15f,.063f},1,6);
  for(float x:{-.15f,.15f}){
   tube(m,{x,-.078f,-.04f},{x,.078f,-.04f},.092f,.092f,10,1,7);
   tube(m,{x,-.08f,-.04f},{x,.08f,-.04f},.044f,.044f,6,1,5);
  }
 }else if(style==5){
  orb(m,vec3(0),.216f,.64f);
  const auto& circle=unitCircle(24);
  for(int j=0;j<24;j++){
   auto p=[&](int i,float r){return vec3(circle[i].x*r,.4f*circle[i].x*r,circle[i].y*r);};
   quad(m,p(j,.23f),p(j,.345f),p(j+1,.345f),p(j+1,.23f),1,6);
   quad(m,p(j,.36f),p(j,.39f),p(j+1,.39f),p(j+1,.36f),1,7);
  }
 }else{
  tube(m,{0,-.035f,0},{0,.035f,0},.287f,.287f,18,.5f,8);
  tube(m,{0,-.085f,0},{0,.085f,0},.155f,.155f,12,1,6);
  tube(m,{0,-.09f,0},{0,.09f,0},.077f,.077f,6,1,7);
  for(int j=0;j<12;j++){
   const auto& a=unitCircle(12)[j];const auto& b=unitCircle(12)[j+1];
   for(float y:{-.03f,.03f})tri(m,{.26f*a.x,y,.26f*a.y},{.38f*a.x,y,.38f*a.y},{.26f*b.x,y,.26f*b.y},.25f,8);
  }
 }
 return m;
}
static Mesh rivet(int style){
 Mesh m;
 box(m,{.018f,-.12f,0},{.163f,.29f,.138f},.19f,8);
 if(style==4){
  box(m,{.093f,0,0},{.39f,.32f,.36f},.43f,8);
  for(float z:{-.135f,0.f,.135f}){
   strut(m,{.23f,0,z},{.68f,0,z},.06f);
   box(m,{.688f,0,z},{.154f,.29f,.126f},.19f,8);
   box(m,{.769f,0,z},{.05f,.31f,.115f},1,6);
  }
 }else if(style==5){
  tube(m,{-.106f,0,0},{.012f,0,0},.232f,.226f,12,1,6);
  tube(m,{0,0,0},{.35f,0,0},.113f,.147f,12,.45f,8);
  tube(m,{.32f,0,0},{.418f,0,0},.147f,.255f,12,1,6);
  tube(m,{.416f,0,0},{.83f,0,0},.065f,.01f,8,.23f,8);
 }else{
  strut(m,{-.18f,0,0},{.51f,0,0},.055f);
  tube(m,{.46f,0,0},{.69f,0,0},.064f,.14f,12,.62f,8);
  tube(m,{.69f,0,0},{.79f,0,0},.14f,.27f,12,.48f,8);
  tube(m,{.79f,0,0},{.828f,0,0},.28f,.28f,12,1,6);
  tube(m,{.827f,0,0},{.83f,0,0},.226f,.226f,12,.16f,8);
  const auto& loop=unitCircle(14);
  auto bend=[&](int i){return vec3(.258f+loop[i].x*.196f,-.096f+loop[i].y*.189f,0);};
  for(int i=0;i<14;i++)strut(m,bend(i),bend(i+1),.039f,8,.34f);
 }
 return m;
}
static Mesh arc(int style){
 Mesh m;
 if(style==5){
  strut(m,{.33f,0,-.17f},{.33f,0,.17f},.062f,6);
  for(float z:{-.17f,.17f}){
   box(m,{.59f,0,z},{.53f,.104f,.072f},.67f,8);
   box(m,{.82f,0,z},{.09f,.123f,.092f},1,6);
  }
 }else if(style==6){
  tube(m,{.25f,0,0},{.84f,0,0},.108f,.041f,9,.21f,8);
  for(float s:{-1.f,1.f}){
   vec3 a(.2f,0,0),b(.28f,.124f,.285f*s),c(.52f,.10f,.232f*s),d(.824f,.195f,.414f*s),e(.707f,0,0);
   tri(m,a,b,c,.24f,8);quad(m,a,c,d,e,.71f,8);
   strut(m,a,b,.015f,7);strut(m,b,c,.015f,7);strut(m,c,d,.017f,7);strut(m,d,e,.017f,7);
   tube(m,{.616f,.085f,.23f*s},{.616f,.16f,.23f*s},.078f,.077f,10,1,6);
   strut(m,e,{.84f,.07f,.146f*s},.013f,6);
  }
 }else{
  for(int j=0;j<3;j++){
   float x=.31f+.076f*j;
   tube(m,{x,0,0},{x+.045f,0,0},.196f,.196f,9,j==1?1.f:.32f,j==1?6:8);
  }
  for(float z:{-.036f,.036f}){
   quad(m,{.453f,.01f,z},{.49f,.142f,z},{.752f,.212f,z},{.615f,-.044f,z},1,6);
   tri(m,{.615f,.023f,z},{.49f,-.19f,z},{.868f,0,z},1,6);
  }
 }
 return m;
}
static Mesh bombBody(int style){
 Mesh m;
 if(style==4){
  orb(m,vec3(0,-.014f,0),.167f,.8f);
  tube(m,{0,.084f,0},{0,.13f,0},.149f,.11f,14,1,6);
  tube(m,{.1f,0,0},{.19f,.05f,0},.078f,.047f,8,.35f,8);
  tube(m,{.18f,.04f,0},{.24f,.144f,0},.044f,.058f,8,.61f,8);
  const auto& loop=unitCircle(16);
  auto grip=[&](int i){return vec3(-.14f+loop[i].x*.095f,.015f+loop[i].y*.104f,0);};
  for(int i=4;i<12;i++)strut(m,grip(i),grip(i+1),.027f,8,.19f);
 }else if(style==5){
  box(m,{0,-.04f,0},{.35f,.254f,.31f},.78f,8);
  box(m,{0,.09f,0},{.379f,.07f,.335f},.28f,8);
  box(m,{0,-.02f,0},{.071f,.30f,.34f},1,6);
  box(m,{0,-.02f,0},{.387f,.30f,.071f},1,6);
  for(float s:{-1.f,1.f}){
   vec3 a(0,.134f,0),b(.098f*s,.203f,0),c(.135f*s,.141f,0);
   strut(m,a,b,.021f,6);strut(m,b,c,.021f,6);strut(m,c,a,.018f,6);
  }
 }else{
  tube(m,{0,0,-.09f},{0,0,.09f},.161f,.161f,16,.21f,8);
  for(float s:{-1.f,1.f}){
   const float z=.102f*s;
   tube(m,{0,0,z*.8f},{0,0,z},.141f,.141f,16,1,5);
   strut(m,{0,0,z},{-.062f,.068f,z},.013f,7);
   strut(m,{0,0,z},{.086f,.049f,z},.011f,7);
   strut(m,{s*.074f,-.115f,0},{s*.12f,-.19f,0},.019f);
   tube(m,{s*.105f,.129f,0},{s*.156f,.203f,0},.088f,.046f,10,1,6);
  }
 }
 return m;
}
} // namespace finishes
