#pragma once

// The anchor and cord show where a second press will actually land. In a
// doorway the mark stops at the near wall, just as the real blink would.
static void drawBlink(Mesh& m,vec3 p){
 const auto& skill=pieceMove;
 if(skill.anchorLeft>0){
  PieceMove preview=skill;preview.rewind=true;
  vec3 mark=p;bool crossed=false;
  blinkStep(preview,mark.x,mark.z,{},1,ranks[IllegalMove]!=0,crossed);
  mark.y=.038f;
  const vec3 axis=p+vec3(0,mark.y,0)-mark;
  const float distance=glm::length(axis);
  if(distance>.56f){
   const vec3 dir=axis/distance,side(-dir.z*.026f,0,dir.x*.026f);
   for(float d=.45f;d<distance-.62f;d+=.32f){
    const vec3 a=mark+dir*d,b=a+dir*.19f;
    quad(m,a-side,a+side,b+side,b-side,1,6);
   }
   ring(m,mark,.32f,.048f,0,2*Pi,1,7);
   ring(m,mark,.39f,.055f,-Pi/2,2*Pi*skill.anchorLeft/PieceMove::anchorTime,1,6);
   for(int i=0;i<4;i++){
    const vec3 d(cosf(Pi*(i+.5f)*.5f),0,sinf(Pi*(i+.5f)*.5f)),s(-d.z,0,d.x);
    tri(m,mark+d*.27f-s*.075f,mark+d*.27f+s*.075f,mark+d*.04f,1,6);
   }
  }
 }
 if(skill.trail<=0||accessibilityMode)return;
 const vec2 gap=skill.to-skill.from;
 if(glm::dot(gap,gap)<.01f)return;
 const float life=skill.trail/.30f;
 const vec3 a(skill.from.x,.06f,skill.from.y),b(skill.to.x,.06f,skill.to.y);
 const vec3 side=glm::normalize(vec3(-gap.y,0,gap.x));
 for(int i=-1;i<=1;i++){
  const vec3 lift(0,(i+1)*.26f*life,0);
  const vec3 tip=b+lift,tail=glm::mix(b,a,life)+lift+side*(i*.21f);
  tri(m,tip-side*(.068f*life),tip+side*(.068f*life),tail,1,i?7:6);
 }
}

static void drawParry(Mesh& m,vec3 p){
 const auto& skill=pieceMove;
 if(castleTime>0){
  const float held=1-castleTime/PieceMove::braceTime;
  const float width=.74f+.18f*(1-smooth(0,.24f,held));
  // A segmented shield closes around the pawn. The gaps leave the
  // attacker's wind-up visible even at floor level.
  for(int i=0;i<12;i++){
   const float angle=i*Pi/6;
   const vec3 d(cosf(angle),0,sinf(angle)),s(-d.z,0,d.x);
   const vec3 root=p+d*width+vec3(0,.07f,0);
   const vec3 top=root+d*.058f+vec3(0,(i%3?.50f:.72f)*(1-.22f*held),0);
   quad(m,root-s*.135f,root+s*.135f,top+s*.15f,top-s*.15f,.46f,15);
   const vec3 border=top-s*.15f;
   quad(m,root-s*.16f,root-s*.135f,border,border-s*.024f,1,7);
   quad(m,top-s*.15f,top+s*.15f,top+s*.15f+vec3(0,.085f,0),top-s*.15f+vec3(0,.085f,0),1,6);
  }
 }
 if(skill.pulse<=0)return;
 const float age=1-skill.pulse/.36f;
 const float r=skill.pulseRadius*(1-(1-age)*(1-age));
 const vec3 base(skill.impact.x,.044f,skill.impact.y);
 ring(m,base,r,.085f*(1-age),0,2*Pi,1,6);
 if(!accessibilityMode)for(int i=0;i<16;++i){
  const float a=i*Pi/8;
  const vec3 d(cosf(a),0,sinf(a)),s(-d.z,0,d.x);
  const vec3 edge=base+d*r;
  const float size=(1-age)*(skill.blocked?.95f:.48f);
  tri(m,edge-s*size*.21f,edge+s*size*.21f,edge-d*size*.38f+vec3(0,size*(i%2?.55f:1),0),1,i%2?7:6);
 }
}
// The character is an orthographic plate in a perspective room. Use the
// plate's own view and depth ramp so the trail stays on the steel at both
// low angles and overhead. Collision and wall tests stay in world space.
static void drawScoop(Mesh& m,vec3 p,vec3 eye){
 if(castleTime<=0||g.hp<=0)return;
 const int frame=PieceMove::scoopFrame(castleTime);
 if(frame<1||frame>6)return;
 const float phase=PieceMove::scoopPhase(castleTime);
 const float tip=PieceMove::scoopStart+(PieceMove::scoopEnd-PieceMove::scoopStart)*frame/6;
 const float tail=std::max(PieceMove::scoopStart,phase-.31f);
 const float life=1-smooth(PieceMove::scoopEnd,.91f,phase);
 const float reach=hasRelic(LongStep)?1.33f:1.f;
 const float radius=PieceMove::scoopRadius(reach);
 const bool charged=pieceMove.blocked;
 const float width=(charged?.51f:.34f)*life*(accessibilityMode?.58f:1.f);
 const auto pose=combatMotion::fighter(guestFighterActive,walkVelocity);
 const vec3 base=p+pose.shift;
 const auto facing=pieceView(base+vec3(0,.8f,0),eye);
 const float heading=atan2f(castleDirection.x,castleDirection.y);
 const float az=std::round((facing.azimuth-heading)*4.f/Pi)*(Pi*.25f);
 constexpr float elevations[]={10,30,50,74,86};
 const float el=elevations[facing.tier]*Pi/180.f;
 const vec3 lateral(cosf(az),0,-sinf(az)),normal(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el));
 const vec3 vertical=glm::cross(normal,lateral);
 const vec3 right=(facing.right*cosf(pose.lean)-facing.up*sinf(pose.lean))*(1+pose.press);
 const vec3 up=(facing.up*cosf(pose.lean)+facing.right*sinf(pose.lean))*(1-pose.press);
 auto project=[&](vec3 at){
  const vec3 q=base+right*glm::dot(at,lateral)+up*glm::dot(at,vertical);
  return q+glm::normalize(eye-q)*(glm::dot(at,normal)-.17f);
 };
 // Bowl centres measured on the seven action poses of the original rig.
 static const vec3 bowl[]={{-2.28f,1.13f,.43f},{-2.15f,.81f,.82f},{-1.58f,.84f,1.65f},
                           {-.22f,.99f,2.23f},{1.2f,1.17f,1.79f},{1.81f,1.33f,1.01f},{1.9f,1.46f,.62f}};
 const int slices=std::max(3,int(std::ceil((tip-tail)*76)));
 std::array<vec3,6> last;
 bool connected=false;
 for(int i=0;i<=slices;++i){
  const float u=float(i)/slices,t=tail+(tip-tail)*u;
  const vec2 ray=PieceMove::scoopRay(castleDirection,PieceMove::scoopAngle(t));
  const vec2 edge=vec2(p.x,p.z)+ray*radius;
  if(crossesShutter(p.x,p.z,edge.x,edge.y)||!dungeon.clear(p.x,p.z,edge.x,edge.y,.05f)){
   connected=false;continue;
  }
  const float f=std::clamp(6*(t-PieceMove::scoopStart)/(PieceMove::scoopEnd-PieceMove::scoopStart),0.f,6.f);
  const int k=std::min(5,int(f));
  // Catmull-Rom passes directly through the stepped poses without a
  // kink in the arc at each key, even when the camera is edge-on.
  const vec3 a=bowl[std::max(k-1,0)],b=bowl[k],c=bowl[k+1],e=bowl[std::min(k+2,6)];
  const float h=f-k;
  const vec3 point=(2.f*b+h*((c-a)+h*((2.f*a-5.f*b+4.f*c-e)+h*(3.f*(b-c)+e-a))))*.36f;
  const vec3 d=glm::normalize(vec3(point.x,.28f,point.z));
  const float w=width*u*(1.15f-.46f*smooth(.69f,1,u));
  const vec3 outer=point+d*(.16f+.15f*(1-u)+(reach-1)*1.6f*(1-u*u));
  const vec3 cut=d*w;
  const std::array<vec3,6> line={project(outer),project(outer-cut*.20f),project(outer-cut*.51f),
                                project(outer-cut),project(outer-cut*1.34f),project(outer-cut*1.47f)};
  if(connected){
   auto stripe=[&](int j,int ink){quad(m,last[j],line[j],line[j+1],last[j+1],1,ink);};
   stripe(0,7);stripe(1,5);stripe(2,6);
   if(!accessibilityMode&&u>.20f&&u<.91f)stripe(4,charged?5:7);
  }
  connected=true;last=line;
 }
}
static void drawOrbit(Mesh& m,vec3 p,vec3 eye){
 const auto& skill=pieceMove;
 if(skill.orbitLeft<=0)return;
 const float reach=hasRelic(LongStep)?1.33f:1.f;
 const float radius=skill.radius(reach);
 constexpr int actors[]={rookAtlasActor,3,1};
 for(int i=0;i<PieceMove::followers;++i){
  const vec2 point=skill.follower({p.x,p.z},i,reach);
  if(!dungeon.clear(p.x,p.z,point.x,point.y,.08f))continue;
  const float angle=skill.rotation+i*2*Pi/PieceMove::followers;
  vec3 base(point.x,.034f,point.y);
  contact(m,base,.25f);
  ring(m,base,.24f,.042f,0,2*Pi,1,6);
  if(!accessibilityMode){
   vec3 prev=base+vec3(0,.25f,0);
   for(int j=1;j<=6;++j){
    const float a=angle-j*.115f;
    const vec3 next=p+vec3(cosf(a)*radius,.25f-j*.022f,sinf(a)*radius);
    const vec3 up(0,.016f,0);
    quad(m,prev,prev+up*float(7-j),next+up*float(6-j),next,1,6);
    prev=next;
   }
  }
  const float height=accessibilityMode?.18f:.23f+.042f*sinf(2*angle);
  piece(actorSprites,base+vec3(0,height,0),eye,-angle,actors[i],PieceSize::Pawn,0,runRookMaterial(0),0,0,.59f);
 }
}

static void drawCrownRush(Mesh& m){
 const auto& r=pieceMove.rush;
 if(r.flare<=0)return;
 const float life=r.flare/CrownRush::duration;
 for(int i=0;i<r.count;i++){
  const auto& line=r.strokes[i];
  const vec3 a(line.a.x,.055f,line.a.y),b(line.b.x,.055f,line.b.y);
  const vec3 axis=glm::normalize(b-a),side(-axis.z,0,axis.x);
  // A cut in three inks, with detached shards rising along the strike.
  auto cut=[&](float width,float height,int ink){
   const vec3 edge=side*(width*life),lift(0,height,0);
   quad(m,a+lift-edge,a+lift+edge,b+lift+edge,b+lift-edge,1,ink);
  };
  cut(.31f,0,7);cut(.22f,.01f,6);cut(.085f,.02f,5);
  if(accessibilityMode)continue;
  for(int k=0;k<4;k++){
   const vec3 c=glm::mix(a,b,(k+.6f)*.25f)+side*((k%2?1:-1)*.20f);
   const float h=life*(k%2?.54f:.84f);
   tri(m,c-axis*(h*.22f),c+axis*(h*.22f),c+vec3(0,h,0)+axis*.24f,1,k%2?7:6);
  }
 }
}

static void drawPieceMove(Mesh& m,vec3 p,vec3 eye){
 if(g.hp<=0||ridingScooter())return;
 drawCrownRush(m);
 switch(activeRole()){
 case PieceRole::Bishop:drawBlink(m,p);break;
 case PieceRole::Pawn:drawParry(m,p);break;
 case PieceRole::Queen:drawOrbit(m,p,eye);break;
 case PieceRole::Fishguy:drawScoop(m,p,eye);break;
 default:break;
 }
}
