#pragma once
static vec3 onFloor(vec2 p,float h=.04f){return {p.x,h,p.y};}

static void drawScreen(Mesh& m,int i){
 if(hauling(i)&&field.braked<=0){
  vec2 dir=convoyRoad().tangent(field.travelled+yokeLead);
  mat4 pose=glm::rotate(glm::translate(mat4(1),onFloor(pieceAt(units[i]),units[i].y)),
    atan2f(dir.x,dir.y),vec3(0,1,0));
  for(float sign:{-1.f,1.f}){
   auto half=glm::rotate(pose,sign*.40f,vec3(0,1,0));
   box(m,{0,.43f,.44f},{.365f,.56f,.06f},.24f,8,half);
   box(m,{0,.70f,.45f},{.387f,.09f,.08f},1,6,half);
   box(m,{0,.35f,.48f},{.13f,.13f,.02f},1,5,half);
  }
  return;
 }
 if(!screens[i].formed||units[i].kind!=0)return;
 auto& pawn=units[i];
 auto& bishop=units[screens[i].partner-1];
 if(bishop.hp<=0||bishop.stun>0)return;
 vec2 dir=pieceAt(pawn)-pieceAt(bishop);
 dir/=std::max(.01f,glm::length(dir));
 vec3 front=onFloor(dir,0),side(-dir.y,0,dir.x),up(0,1,0);
 vec3 foot=onFloor(pieceAt(pawn)),back=onFloor(pieceAt(bishop));
 for(float sign:{-1.f,1.f}){
  vec3 edge=side*(sign*.24f);
  quad(m,foot+edge,foot+edge*1.22f,back+edge*1.22f,back+edge,1,7);
 }
 // Faceted buckler. Leave the pawn's crown and the bishop's pin rails clear.
 for(int j=-2;j<2;j++){
  auto edge=[&](int n){return foot+front*(.45f-.055f*n*n)+side*(n*.21f);};
  vec3 a=edge(j),b=edge(j+1);
  quad(m,a+up*(.07f+.065f*std::abs(j)),b+up*(.07f+.065f*std::abs(j+1)),b+up*.48f,a+up*.48f,.33f,8);
  quad(m,a+up*.48f,b+up*.48f,b+up*.55f,a+up*.55f,1,6);
 }
 vec3 center=foot+front*.46f+up*.32f;
 quad(m,center+up*.14f,center+side*.10f,center-up*.14f,center-side*.10f,1,5);
}

static void drawCascades(Mesh& m,const ViewVolume& view){
 for(size_t i=0;i<field.fall.size();i++){
  if(field.fall[i]<=0)continue;
  const auto& bay=wallFixtures()[i];
  vec3 hinge=onFloor(bay.center+bay.inward*.18f,.12f);
  if(!view.containsSphere(hinge,2.4f))continue;
  const float t=.64f-field.fall[i],w=bay.widthScale;
  mat4 base=glm::rotate(glm::translate(mat4(1),hinge),atan2f(bay.inward.x,bay.inward.y),vec3(0,1,0));
  const float turn=std::min(t/.34f,1.f);
  mat4 pose=glm::rotate(base,1.57f*turn*turn,vec3(1,0,0));
  float sink=clamp((t-.44f)*5,0,1);
  if(!accessibilityMode){
   pose[3].y-=sink*.46f;
   for(float sign:{1.f,-1.f})box(m,{sign*w*.91f,1,0},{.09f,2,.08f},.23f,8,pose);
   for(int j=0;j<4;j++)box(m,{0,.26f+.52f*j,0},{1.78f*w,.32f,.11f},j%2?.54f:.82f,8,pose);
  }
  if(t<.34f)for(int j=0;j<4;j++)box(m,{0,-.076f,.33f+j*.52f},{w*1.93f,.02f,.06f},1,6,base);
 }
 for(auto& bolt:discharges)if(bolt.life>0){
  vec3 last=onFloor(bolt.from,.51f);
  if(!view.containsSphere(last,3))continue;
  for(int j=1;j<=6;j++){
   vec3 next=onFloor(glm::mix(bolt.from,bolt.to,j/6.f),.51f+(j==6?0:j%2?.18f:-.17f));
   tube(m,last,next,.041f,.029f,4,1,6);last=next;
  }
 }
}

static void drawWagon(Mesh& m,const ConvoyRoad& road){
 vec2 p=road.at(field.travelled),f=road.tangent(field.travelled);
 float roll=field.travelled/.235f;
 mat4 t=glm::rotate(glm::translate(mat4(1),onFloor(p,0)),atan2f(f.x,f.y),vec3(0,1,0));
 if(road.narrow)t=glm::scale(t,vec3(.68f,.84f,.68f));
 auto part=[&](vec3 at,vec3 size,float tint,int ink=8){box(m,at,size,tint,ink,t);};
 auto shaft=[&](vec3 a,vec3 b,float ra,float rb,float tone,int ink=8){
  tube(m,worldAt(t,a),worldAt(t,b),ra,rb,10,tone,ink);
 };
 contact(m,onFloor(p,.009f),.68f);
 for(float s:{-1.f,1.f})for(float z:{-.48f,.48f}){
  shaft({s*.43f,.25f,z},{s*.566f,.25f,z},.25f,.25f,.15f);
  shaft({s*.57f,.25f,z},{s*.58f,.25f,z},.18f,.18f,.82f);
  mat4 axle=glm::translate(t,{s*.59f,.25f,z});
  for(int j=0;j<3;j++)
   box(m,{0,0,0},{.035f,.40f,.043f},.17f,8,glm::rotate(axle,roll+j*Pi/3,vec3(1,0,0)));
  shaft({s*.60f,.25f,z},{s*.64f,.25f,z},.085f,.078f,1,6);
 }
 part({0,.42f,0},{1.02f,.16f,1.6f},.22f);
 part({0,.56f,0},{.93f,.15f,1.48f},1,6);
 part({0,.745f,0},{.98f,.28f,1.56f},.68f);
 part({0,.90f,0},{1.04f,.082f,1.64f},.16f);
 for(float s:{-1.f,1.f}){
  for(float z:{-.64f,.64f})part({s*.48f,.7f,z},{.088f,.58f,.10f},.18f);
  part({s*.505f,.71f,0},{.042f,.35f,.48f},.11f);
  part({s*.531f,.71f,0},{.03f,.23f,.33f},1,5);
  part({s*.55f,.71f,0},{.02f,.25f,.095f},1,6);
  for(int j=0;j<3;j++){
   float h=.10f+.055f*((j+(s>0))%3);
   part({s*.213f,.95f+h*.5f,(j-1)*.43f},{.36f,h,.39f},.97f);
   part({s*.213f,.96f+h*.5f,(j-1)*.43f},{.10f,h+.025f,.4f},1,6);
  }
 }
 // Counterweighted bell on a yoke above the load.
 for(float s:{-1.f,1.f})part({s*.44f,1.25f,-.52f},{.056f,.74f,.067f},.16f);
 part({0,1.62f,-.52f},{.96f,.065f,.08f},.21f);
 float swing=accessibilityMode?0:.074f*sinf(roll*.38f);
 shaft({0,1.60f,-.52f},{swing,1.36f,-.52f},.075f,.164f,1,6);
 shaft({swing,1.36f,-.52f},{swing,1.31f,-.52f},.195f,.20f,.2f);
 shaft({swing,1.31f,-.52f},{2*swing,1.235f,-.52f},.045f,.055f,.19f);
 for(int i=0;i<2;i++)if(hauling(i)&&units[i].hp>0){
  vec3 a=worldAt(t,{i?.33f:-.33f,.51f,.72f}),b=onFloor(pieceAt(units[i]),.35f);
  if(glm::length(b-a)<2.85f&&dungeon.clear(a.x,a.z,b.x,b.z,.04f))tube(m,a,b,.035f,.035f,5,.25f,8);
 }
}

static void drawField(Mesh& m,const ViewVolume& view){
 if(!fieldEnabled())return;
 drawCascades(m,view);
 if(!delivering())return;
 const auto& road=convoyRoad();
 for(size_t i=1;i<road.points.size();i++){
  float end=i*Dungeon::tile;
  if(end<field.travelled-1)continue;
  vec3 a=onFloor(road.points[i-1],.026f),b=onFloor(road.points[i],.026f);
  if(!view.containsSphere(a,1.7f))continue;
  vec3 f=(b-a)/Dungeon::tile,side(-f.z,0,f.x);
  for(float sign:{-1.f,1.f}){
   vec3 edge=side*(sign*.35f);
   quad(m,a+edge,a+edge*1.16f,b+edge*1.16f,b+edge,.38f,8);
   vec3 tip=a+f*.79f,wing=tip-f*.18f+side*(sign*.18f);
   quad(m,tip,tip+f*.095f,wing+f*.095f,wing,1,6);
  }
 }
 if(canCut()||field.cut){
  vec3 p=onFloor(road.lever,.08f);
  ring(m,p,.76f,.075f,0,2*Pi,1,field.cut?7:6);
  if(!field.cut){
   float h=accessibilityMode?1.12f:1.10f+.058f*sinf(g.clock*5);
   vec3 tip=p+vec3(0,h,0);
   for(float sign:{-1.f,1.f}){
    vec3 out=tip+vec3(sign*.19f,.17f,0);
    quad(m,tip,out,out+vec3(0,.1f,0),tip+vec3(0,.1f,0),1,6);
   }
  }
  box(m,p,{.69f,.16f,.60f},.21f,8);
  box(m,p+vec3(0,.1f,0),{.56f,.08f,.50f},1,6);
  vec3 end=p+vec3(field.cut?.22f:-.22f,.62f,0);
  tube(m,p,end,.073f,.05f,6,.16f,8);
  tube(m,end-vec3(0,0,.18f),end+vec3(0,0,.18f),.092f,.092f,6,1,6);
 }
 if(view.containsSphere(onFloor(road.at(field.travelled),.85f),1.85f))drawWagon(m,road);
}
