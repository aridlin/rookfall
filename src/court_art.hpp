#pragma once
static Mesh makeIronKing(){
 Mesh mesh;
 auto band=[&](float y,float h,float r,float R,float t){
  tube(mesh,{0,y,0},{0,y+h,0},r,R,14,t,8);
 };
 band(.02,.13,.64,.66,.13);band(.15,.07,.66,.53,.9);band(.22,.12,.58,.49,.21);
 band(.34,.08,.51,.47,.77);band(.42,.64,.43,.20,.18);band(1.06,.08,.22,.38,.9);
 band(1.14,.11,.38,.31,.16);band(1.25,.04,.32,.30,.78);band(1.29,.19,.24,.38,.27);
 band(1.48,.08,.38,.33,.10);tube(mesh,{0,1.56f,0},{0,1.62f,0},.33f,.23f,14,1,6);
 box(mesh,{0,1.83f,0},{.13f,.46f,.14f},.11f,8);
 box(mesh,{0,1.88f,0},{.46f,.13f,.14f},.11f,8);
 return mesh;
}
static Mesh makeGlassRegent(){
 Mesh mesh;
 auto band=[&](float y,float h,float r,float R,float tone,int ink=8){
  tube(mesh,{0,y,0},{0,y+h,0},r,R,8,tone,ink);
 };
 band(.02,.12,.58,.67,.20);band(.14,.08,.67,.56,.92);
 band(.22,.06,.55,.49,1,6);band(.28,.11,.52,.45,.34);
 band(.39,.55,.45,.17,.91);band(.94,.11,.17,.21,.23);
 band(1.05,.10,.26,.38,.84);band(1.15,.06,.38,.25,.16);
 band(1.21,.26,.22,.35,.76);band(1.47,.07,.35,.37,.09);
 for(int i=0;i<6;i++){
  float a=2*Pi*i/6;
  vec3 radial{std::cos(a),0,std::sin(a)},cross{-radial.z,0,radial.x};
  vec3 center=vec3(0,1.53f,0)+radial*.28f;
  vec3 tip=center+radial*.14f+vec3(0,.39f,0);
  vec3 ridge=center+radial*.12f+vec3(0,.14f,0);
  tri(mesh,center-cross*.16f,ridge,tip,.24f,8);
  tri(mesh,tip,ridge,center+cross*.16f,.69f,8);
  tri(mesh,center+cross*.16f,center-cross*.16f,tip,.32f,8);
  tube(mesh,tip-vec3(0,.027f,0),tip+vec3(0,.035f,0),.044f,.034f,6,.14f,8);
 }
 band(1.52,.17,.12,.16,.9);band(1.69,.13,.06,.14,1,6);band(1.82,.15,.14,0,1,6);
 return mesh;
}
static void royalFoot(Mesh& m){
 tube(m,{0,.02f,0},{0,.13f,0},.61f,.65f,12,.24f,8);
 tube(m,{0,.13f,0},{0,.21f,0},.65f,.56f,12,.95f,8);
 tube(m,{0,.21f,0},{0,.28f,0},.56f,.55f,12,.16f,8);
 tube(m,{0,.28f,0},{0,.39f,0},.55f,.42f,12,.78f,8);
}
static size_t balanceBeam,firstPan;
static Mesh makeArbiter(){
 Mesh m;royalFoot(m);
 tube(m,{0,.39f,0},{0,1.10f,0},.42f,.14f,12,.79f,8);
 tube(m,{0,1.10f,0},{0,1.21f,0},.33f,.29f,12,.18f,8);
 tube(m,{0,1.21f,0},{0,1.52f,0},.16f,.24f,10,.88f,8);
 tube(m,{0,1.52f,0},{0,1.96f,0},.24f,.025f,10,.24f,8);
 balanceBeam=m.size();
 box(m,{0,1.61f,0},{1.35f,.078f,.105f},.12f,8);
 firstPan=m.size();
 for(float x:{-.57f,.57f}){
  for(float sign:{-1.f,1.f})
   tube(m,{x,1.61f,0},{x+sign*.204f,1.10f,0},.018f,.018f,5,.18f,8);
  tube(m,{x,.99f,0},{x,1.11f,0},.063f,.24f,10,1,6);
  tube(m,{x,1.11f,0},{x,1.14f,0},.24f,.24f,10,1,6);
 }
 return m;
}
static Mesh makeGatekeeper(){
 Mesh m;royalFoot(m);
 tube(m,{0,.39f,0},{0,1.20f,0},.44f,.36f,12,.86f,8);
 tube(m,{0,1.20f,0},{0,1.32f,0},.41f,.59f,12,.18f,8);
 tube(m,{0,1.32f,0},{0,1.39f,0},.59f,.59f,12,1,6);
 tube(m,{0,1.39f,0},{0,1.51f,0},.59f,.59f,12,.37f,8);
 for(int i=0;i<6;++i){
  float a=i*Pi/3;
  vec3 radial(sinf(a),0,cosf(a));
  tube(m,radial*.45f+vec3(0,1.50f,0),radial*.45f+vec3(0,1.78f,0),.16f,.17f,4,.62f,8);
  tube(m,radial*.42f+vec3(0,.39f,0),radial*.35f+vec3(0,1.20f,0),.06f,.046f,5,.23f,8);
 }
 return m;
}
static Mesh makeHollowKnight(){
 Mesh m;royalFoot(m);
 // Closed, tapered sections keep the horse solid from above and behind.
 tube(m,{0,.39f,0},{0,1.31f,-.21f},.41f,.24f,9,.69f,8);
 tube(m,{0,1.29f,-.22f},{0,1.55f,.055f},.245f,.29f,9,.79f,8);
 tube(m,{0,1.55f,.055f},{0,1.18f,.64f},.29f,.19f,9,.76f,8);
 tube(m,{0,1.25f,.53f},{0,1.20f,.61f},.218f,.21f,9,.16f,8);
 for(int i=0;i<6;++i){
  float y=.66f+.16f*i;
  tube(m,{0,y,-.28f},{0,y+.11f,-.57f},.15f,.085f,6,.16f,8);
 }
 for(float side:{-1.f,1.f}){
  tube(m,{side*.14f,1.66f,-.02f},{side*.21f,1.97f,-.14f},.103f,.012f,6,.24f,8);
  tube(m,{side*.22f,1.53f,.12f},{side*.285f,1.53f,.12f},.088f,.10f,7,.13f,8);
  tube(m,{side*.285f,1.53f,.12f},{side*.30f,1.53f,.12f},.066f,.066f,7,1,6);
 }
 tube(m,{0,.39f,0},{0,.47f,0},.44f,.42f,12,1,6);
 return m;
}
static const Mesh& royalModel(int phase){
 static const Mesh iron=makeIronKing(),glass=makeGlassRegent(),arbiter=makeArbiter(),
                   gate=makeGatekeeper(),knight=makeHollowKnight();
 switch(phase){
  case -1:return glass;
  case -2:return arbiter;
  case -3:return gate;
  case -4:return knight;
  default:return iron;
 }
}
static void variantTell(Mesh& m,const Unit& enemy,vec3 base,bool clipToWalls=false){
 if(enemy.wind<=0&&enemy.burst<=0)return;
 const auto& attack=variantAttack(int(enemy.kind));
 const bool live=enemy.burst>0;
 base.y=.038f;
 if(enemy.kind==SweeperKind){
  const float angle=atan2f(enemy.az,enemy.ax);
  const auto point=[&](float at,float radius){
   const vec3 direction(cosf(at),0,sinf(at));
   if(clipToWalls){
    const auto edge=base+radius*direction;
    if(!dungeon.clear(base.x,base.z,edge.x,edge.z,.06f)){
     float low=0,high=radius;
     for(int step=0;step<5;++step){
      const float middle=(low+high)*.5f;
      const auto probe=base+middle*direction;
      if(dungeon.clear(base.x,base.z,probe.x,probe.z,.06f))low=middle;
      else high=middle;
     }
     radius=low;
    }
   }
   return base+radius*direction;
  };
  constexpr int wedges=12;
  for(int i=0;i<wedges;++i){
   const float a=angle-sweeperHalfArc+2*sweeperHalfArc*i/wedges;
   const float b=angle-sweeperHalfArc+2*sweeperHalfArc*(i+1)/wedges;
   const vec3 left=point(a,sweeperReach),right=point(b,sweeperReach);
   tri(m,base,left,right,live?.45f:.15f,10);
   quad(m,glm::mix(left,base,.024f),glm::mix(right,base,.024f),right,left,1,6);
  }
  return;
 }
 const bool mortar=enemy.kind==MortarKind;
 const float radius=mortar?mortarRadius:bellRadius;
 if(mortar)base={enemy.ax,.039f,enemy.az};
 const float charge=live?1.f:1.f-enemy.wind/attack.wind;
 ring(m,base,radius,.06f,0,2*Pi,1,6);
 ring(m,base+vec3(0,.01f,0),mortar?radius*(1.f-.62f*charge):radius*(.21f+.72f*charge),
      live?.10f:.045f,0,2*Pi,1,mortar?7:6);
 if(mortar){
  for(float sign:{-1.f,1.f}){
   const vec3 at=base+vec3(sign*.32f,.013f,0);
   quad(m,at+vec3(-.14f,0,-.045f),at+vec3(.14f,0,-.045f),
          at+vec3(.14f,0,.045f),at+vec3(-.14f,0,.045f),1,6);
  }
  if(!live&&!accessibilityMode&&charge>.56f){
   const float progress=(charge-.56f)/.44f;
   const vec3 origin(enemy.x,.78f,enemy.z);
   const auto at=[&](float t){return glm::mix(origin,base,t)+vec3(0,4.1f*t*(1-t),0);};
   const vec3 slug=at(progress);
   tube(m,at(std::max(0.f,progress-.10f)),slug,.020f,.055f,6,.64f,8);
   box(m,slug,{.12f,.10f,.12f},1,6);
  }
 }

}
static void enemyTell(Mesh& m,const Unit& enemy,vec3 base){
 combatMotion::skid(m,enemy,base);
 if(variantKind(enemy.kind)){variantTell(m,enemy,base,true);return;}
 if(elite(enemy)&&enemy.hp>0){
  vec3 center=base+vec3(0,.026f,0);
  for(float sign:{-1.f,1.f}){
   quad(m,center+vec3(.62f*sign,0,0),center+vec3(.39f*sign,0,.24f),
          center+vec3(.27f*sign,0,0),center+vec3(.39f*sign,0,-.24f),1,6);
  }
 }
 if(enemy.kind==1&&enemy.phase<0&&(enemy.wind>0||enemy.burst>0)){
  vec3 direction{enemy.ax,0,enemy.az},cross{-enemy.az,0,enemy.ax};
  bool live=enemy.burst>0;
  const float width=pinWidth(enemy);
  base.y+=.04f;
  // The dashed outer rails mark the actual hit width. The center lights only
  // when the shot releases, so the warning never reads as an ongoing hit.
  const float range=pinRange(enemy);
  for(float at=0;at<range;at+=.35f){
   const vec3 a=base+direction*at;
   const vec3 b=base+direction*std::min(range,at+(live?.35f:.23f));
   if(!dungeon.fits(b.x,b.z,.09f))break;
   if(live)quad(m,a-cross*width,a+cross*width,b+cross*width,b-cross*width,.30f,10);
   for(float sign:{-1.f,1.f}){
    const vec3 edge=cross*(sign*width);
    constexpr float rail=.023f;
    quad(m,a+edge-cross*rail,a+edge+cross*rail,b+edge+cross*rail,b+edge-cross*rail,1,6);
   }
   if(live)quad(m,a-cross*.036f,a+cross*.036f,b+cross*.036f,b-cross*.036f,1,6);
  }
  return;
 }
 if(enemy.wind<=0&&!(enemy.kind==3&&enemy.burst>0))return;
 vec3 path(enemy.ax,0,enemy.az),side(-enemy.az,0,enemy.ax);
 base.y+=.028f;
 if(enemy.kind==3){
  const float flight=enemy.wind>0?1.f:enemy.burst/enemyBurst(3,false,false);
  vec3 landing=base+path*(hopperReach*flight);landing.y=.038f;
  ring(m,landing,hopperRadius,.055f,0,2*Pi,1,6);
  const float remaining=(std::max(0.f,enemy.wind)+flight*enemyBurst(3,false,false))/
                        (enemyWind(3,false,false)+enemyBurst(3,false,false));
  ring(m,landing,hopperRadius*(.16f+.79f*remaining),.034f,0,2*Pi,1,7);
 }else{
  bool ram=enemy.kind==2;int dashes=ram?8:6;
  float reach=chargeRange(enemy);
  if(ram){
   for(float sign:{-1.f,1.f}){
    vec3 a=base+side*sign*.32f;
    quad(m,a,a+side*.035f,a+side*.035f+path*reach,a+path*reach,1,7);
   }
  }
  for(int j=1;j<=dashes;j++){
   vec3 a=base+path*((j-.5f)*reach/dashes);
   if(ram)tri(m,a-side*.16f,a+side*.16f,a+path*.18f,1,6);
   else quad(m,a-side*.045f,a+side*.045f,a+side*.045f+path*.21f,a-side*.045f+path*.21f,1,6);
  }
 }
}
static void royalBoard(Mesh& m){
 if(court.defeated||(court.warning<=0&&court.strike<=0))return;
 for(auto cell:court.target){
  float x=Dungeon::center(cell.x),z=Dungeon::center(cell.z),h=Dungeon::tile*.5f-.045f;
  auto mark=[&](float a,float b,float w,float d,float height,int ink,float tone){
   quad(m,{a,height,b},{a+w,height,b},{a+w,height,b+d},{a,height,b+d},tone,ink);
  };
  if(court.strike>0){
   if(accessibilityMode){
    // Retain every dangerous square with a stable hatched fill and dark bars.
    mark(x-h,z-h,2*h,2*h,.025f,10,.34f);
    for(float lane:{-.52f,0.f,.52f})mark(x+h*lane-.034f,z-h,.068f,2*h,.032f,7,1);
   }else mark(x-h,z-h,2*h,2*h,.025,royalRush()?10:6,royalRush()?.36f:1.f);
  }else{
   mark(x-h,z-h,2*h,2*h,.021,10,.12);
   for(float sign:{-1.f,1.f}){
    mark(x-h,z+sign*(h-.025f)-.025f,2*h,.05f,.029,6,1);
    mark(x+sign*(h-.025f)-.025f,z-h,.05f,2*h,.029,6,1);
   }
   if(regentSlide()&&court.target.size()>=2){
    vec3 path=glm::normalize(vec3(court.target.back().x-court.target.front().x,0,court.target.back().z-court.target.front().z));
    vec3 side{-path.z,0,path.x},middle{x,.035f,z};
    tri(m,middle+path*.30f,middle-side*.19f-path*.12f,middle+side*.19f-path*.12f,1,7);
    continue;
   }
   if(court.gatekeeper()){
    for(float bar:{-.28f,0.f,.28f})mark(x+bar-.035f,z-h,.07f,2*h,.035,6,1);
    continue;
   }
   if(knightLeap()){
    ring(m,{x,.035f,z},h*.60f,.046f,0,2*Pi,1,6);
    continue;
   }
   float arm=.12f+.25f*(1-court.warning);
   mark(x-arm,z-.035f,2*arm,.07f,.035,7,1);mark(x-.035f,z-arm,.07f,2*arm,.035,7,1);
  }
 }
}
// The four broken plates retain this monarch's silhouette and surface detail.
// Separate the die immediately on the lethal tick, then clear the center for the crown.
static void brokenRoyal(Mesh& mesh,const Mesh& model,const Unit& boss){
 const float age=std::max(0.f,bossBreakDuration-boss.dead);
 const float split=accessibilityMode?1.f:smooth(0.f,.31f,age);
 const float flatten=accessibilityMode?1.f:smooth(.045f,.46f,age);
 const float remain=accessibilityMode?1.f:1.f-smooth(.53f,.91f,age);
 if(remain<=0)return;
 const vec3 directions[]={{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}};
 std::array<mat4,4> poses;
 for(int i=0;i<4;i++){
  const vec3 outward=directions[i],hinge(outward.z,0,-outward.x);
  const float arc=accessibilityMode?0.f:.21f*std::sin(split*Pi);
  const vec3 root=vec3(boss.x,.025f+arc,boss.z)+outward*(.38f+.52f*split);
  mat4 pose=glm::translate(mat4(1),root);
  pose=glm::scale(pose,vec3(remain,remain*(.77f-.58f*flatten),remain));
  poses[i]=glm::rotate(pose,.35f+flatten*(i%2?.87f:1.04f),hinge);
 }
 // Assign whole triangles to plates so the cross, battlements and knight's
 // visor actually part. No debris entities or temporary mesh are needed.
 for(size_t n=0;n+2<model.size();n+=3){
  const vec3 center=model[n].p+model[n+1].p+model[n+2].p;
  const int plate=std::abs(center.x)>std::abs(center.z)?(center.x>=0?0:1):(center.z>=0?2:3);
  for(unsigned j=0;j<3;j++){
   auto v=model[n+j];v.p=worldAt(poses[plate],v.p);
   if(v.kind==6){v.kind=8;v.tone=.30f;}
   mesh.push_back(v);
  }
 }
}
static void royalPiece(Mesh& m,const Unit& king){
 const Mesh& model=royalModel(court.bossPhase());
 if(king.hp<=0){brokenRoyal(m,model,king);return;}
 const auto lift=king.wait>0?royalEntrance::draw(m,king):royalEntrance::Lift{};
 if(lift.rise<=-2.64f)return;
 mat4 t=glm::translate(mat4(1),{king.x,.02f+king.y+lift.rise,king.z});
 float wind=std::clamp(1.f-court.warning,0.f,1.f);
 float charge=court.warning>0?wind*wind:0;
 float snap=court.strike>0?sinf(Pi*std::clamp(court.strike/royalStrikeTime(),0.f,1.f)):0;
 float facing=court.hollowKnight()?.91f:.32f;
 if(royalRush()&&!court.target.empty()){
  auto end=court.target.back();facing=atan2f(Dungeon::center(end.x)-king.ax,Dungeon::center(end.z)-king.az);
 }
 t=glm::rotate(t,facing+lift.turn+(court.regent()?.38f*charge:0),vec3(0,1,0));
 t=glm::rotate(t,lift.pitch+charge*-.12f+snap*.17f,vec3(1,0,0));
 const float recoil=accessibilityMode?0:combatMotion::beat(.18f-king.dust,-.01f,.03f,.16f);
 const float press=.16f*charge-.10f*snap+lift.squat+.086f*recoil;
 t=glm::scale(t,vec3(1+.58f*press,1-press,1+.58f*press));
 if(plated()){
  for(int j=0;j<8;j++){
   mat4 plate=glm::rotate(t,j*Pi/4,vec3(0,1,0));
   box(m,{0,.83f,.52f},{.42f,.61f,.088f},.23f,8,plate);
   box(m,{0,1.10f,.58f},{.45f,.085f,.06f},1,6,plate);
   box(m,{0,.69f,.57f},{.41f,.08f,.041f},.82f,8,plate);
   box(m,{0,.88f,.59f},{.096f,.11f,.05f},1,5,plate);
  }
 }
 int fracture=fractureStage(king.hp,float(court.kingHealth));
 const float sine=sinf(lift.scales),cosine=cosf(lift.scales);
 for(size_t i=0;i<model.size();++i){
  auto v=model[i];
  if(lift.scales!=0&&i>=balanceBeam){
   // The chains stay vertical while their suspension points follow the beam.
   const float x=i<firstPan?v.p.x:copysignf(.57f,v.p.x);
   const float y=i<firstPan?v.p.y-1.61f:0;
   v.p.x+=x*(cosine-1)-y*sine;
   v.p.y+=x*sine+y*(cosine-1);
  }
  if(fracture>0){
   // Project the same pixel mask in model space so the scars stay on the
   // piece through wind-up, rotation, and knockback.
   v.setSpriteCorner(glm::clamp(vec2(.50f+(v.p.x+.42f*v.p.z)*.59f,.93f-v.p.y*.43f),
                               vec2(0),vec2(1)));
   v.variant=static_cast<unsigned char>(fracture);
  }
  v.p=worldAt(t,v.p);
  if(king.dust>.105f&&v.kind==8)v.kind=6;
  m.push_back(v);
 }
}
static Mesh makeLootModel(Loot type){
 Mesh model;
 switch(type){
 case Loot::Shard:{
  const vec3 top(0,.15f,0),bottom(0,-.12f,0);
  const vec3 corners[]={{-.12f,0,0},{0,0,.12f},{.12f,0,0},{0,0,-.12f}};
  for(int j=0;j<4;j++){
   tri(model,top,corners[j],corners[(j+1)%4],.15,j==0?6:8);
   tri(model,bottom,corners[j],corners[(j+1)%4],.44f,8);
  }
  break;
 }
 case Loot::Repair:
  box(model,{0,0,0},{.40f,.13f,.37f},.56f,8);
  box(model,{0,.075f,0},{.25f,.03f,.085f},1,6);
  box(model,{0,.078f,0},{.085f,.03f,.25f},1,6);break;
 case Loot::Seal:
  tube(model,{0,-.06f,0},{0,.045f,0},.28f,.28f,8,.54f,8);
  tube(model,{0,.049f,0},{0,.072f,0},.235f,.235f,8,1,6);
  box(model,{0,.087f,0},{.23f,.025f,.075f},1,5);break;
 case Loot::Crown:
  tube(model,{0,-.045f,0},{0,.065f,0},.39f,.50f,10,.52f,8);
  tube(model,{0,.065f,0},{0,.14f,0},.50f,.49f,10,1,6);
  tube(model,{0,.14f,0},{0,.22f,0},.49f,.52f,10,.27f,8);
  for(int j=0;j<5;++j){
   float angle=(j+.5f)*2*Pi/5;
   vec3 radial(cosf(angle),0,sinf(angle)),side(-radial.z,0,radial.x);
   vec3 base=radial*.46f+vec3(0,.18f,0),tip=radial*.63f+vec3(0,.58f,0);
   vec3 left=base-side*.24f,right=base+side*.24f,ridge=radial*.52f+vec3(0,.27f,0);
   tri(model,tip,left,ridge,.8f,8);
   tri(model,tip,ridge,right,.34f,8);
   tri(model,tip,right,left,1,6);
   tube(model,tip-vec3(0,.01f,0),tip+vec3(0,.087f,0),.048f,.031f,5,1,6);
  }
  break;
 }
 return model;
}
static void drawLoot(Mesh& m,const ViewVolume& view){
 static const Mesh models[]={makeLootModel(Loot::Shard),makeLootModel(Loot::Repair),
   makeLootModel(Loot::Seal),makeLootModel(Loot::Crown)};
 for(const auto& d:drops){
  const bool crown=d.type==Loot::Crown;
  if(!view.containsSphere({d.x,crown?.9f:.25f,d.z},crown?1.4f:.82f))continue;
  vec3 center(d.x,.15f+.045f*sinf(g.clock*3+d.x),d.z);
  if(crown){
   const float t=std::clamp(d.age/crownSettleTime,0.f,1.f);
   // Lift free of the broken shell, land precisely when collection unlocks.
   center.y=accessibilityMode?.24f:.17f+(1-t)*(1.02f+2.35f*t);
  }
  for(auto vertex:models[static_cast<int>(d.type)]){
   vertex.p+=center;
   m.push_back(vertex);
  }
  if(crown){
   const float land=accessibilityMode?1.f:smooth(.15f,crownSettleTime,d.age);
   const float radius=.65f+.35f*(1.f-land);
   const int ink=d.age<crownSettleTime?7:6;
   ring(m,{d.x,.025f,d.z},radius,.045f,0,2*Pi,1,ink);
  }
 }
}

static void drawHotPlates(Mesh& m,const ViewVolume& view){
 if(route!=Route::Foundry)return;
 for(auto& plate:hotPlates()){
  const vec3 p(plate.center.x,0,plate.center.y);
  if(!view.containsSphere(p,1.5f))continue;
  float t=platePhase(plate);
  bool running=consequences.power!=PowerMode::Cut&&!court.defeated&&court.arrival<=0;
  float charge=running?clamp((t-2.7f)/1.3f,0,1):0;
  float jet=running&&t<.35f?sinf(Pi*t/.35f):0;
  auto strip=[&](float x,float y,float z,float w,float h,float d,float tone,int mat){
   box(m,p+vec3(x,y,z),{w,h,d},tone,mat);
  };
  strip(0,.026f,0,2*plateHalf,.05f,2*plateHalf,.18f,8);
  for(float sign:{-1.f,1.f}){
   strip(sign*.855f,.06f,0,.09f,.02f,1.8f,1,charge>0?6:5);
   strip(0,.06f,sign*.855f,1.60f,.02f,.09f,1,charge>0?6:5);
  }
  for(int i=-3;i<=3;i++){
   strip(0,.058f,i*.22f,1.46f,.012f,.106f,.76f,8);
   if(charge>0)strip(0,.074f,i*.22f,1.46f*charge,.012f,.106f,1,6);
   if(jet>0&&i%2==0)for(int j=-2;j<=2;++j){
    vec3 base=p+vec3(j*.31f,.08f,i*.22f);
    float h=jet*(.35f+.17f*((j+2+i+4)%3));
    tube(m,base,base+vec3(0,h,0),.095f,.008f,5,1,6);
    tube(m,base+vec3(0,h+.04f,0),base+vec3(0,h+.16f,0),.041f,.005f,4,.35f,8);
   }
  }
 }
}
