#pragma once

// The horse keeps its directional atlas. The flourish is a small, jointed
// silhouette in its own tilted plane so it reads even at a steep CCTV angle.
static void drawFlourish(Mesh& m,vec3 p,vec3 eye,const KnightHop& hop){
 if(hop.settle<=0)return;
 const auto view=pieceView(p,eye);
 vec3 r=view.right,u=view.up;
 const vec3 n=glm::cross(r,u);
 // Project the actual contact into this camera. An untargeted finish (or
 // the Spillway) keeps the original flourish.
 const vec3 origin=p+vec3(0,.82f,0);
 const float aim=combatMotion::beat(hop.pokeAge,0,.045f,.24f);
 float reach=0;
 if(aim>0){
  const vec3 gap=hop.pokeContact-origin;
  const vec2 projected(glm::dot(gap,r),glm::dot(gap,u));
  const float angle=atan2f(projected.y,projected.x)*aim;
  r=view.right*cosf(angle)+view.up*sinf(angle);
  u=view.up*cosf(angle)-view.right*sinf(angle);
  reach=std::clamp(glm::length(projected)-.54f,.65f,1.94f);
 }
 const float size=smooth(0,.14f,hop.spin)*smooth(0,.18f,hop.settle);
 if(size<.01f)return;
 const float time=std::fmod(hop.spin,trickCycle);
 const float pulse=combatMotion::beat(time,2.32f,2.57f,2.91f);
 const float punch=combatMotion::beat(time,2.46f,pokePeak,2.82f);
 const float wind=combatMotion::beat(time,2.24f,2.45f,2.56f);
 // The gesture spans six beats. Hold the silhouettes at each catch,
 // reverse on the second roll and let the last beat travel toward the lens.
 struct Key {float at,roll,spread,tip,dx,dy;};
 static constexpr Key moves[]={
  {0,.28f,.14f,0,0,0},{.105f,-.41f,.56f,-.41f,-.10f,-.12f},
  {.33f,5.08f,2.38f,.76f,.19f,.32f},{.48f,6.84f,.14f,.22f,.13f,.24f},
  {.59f,6.84f,.14f,.22f,.13f,.24f},{.83f,1.26f,1.72f,-.6f,.06f,-.14f},
  {.99f,-.89f,.15f,-.17f,-.05f,.04f},{1.13f,-.44f,.13f,.17f,0,.03f},
  {1.38f,3.98f,2.72f,.81f,.25f,.31f},{1.53f,5.33f,.19f,.09f,.07f,.23f},
  {1.69f,5.33f,.19f,.09f,.07f,.23f},{1.91f,9.12f,2.14f,-.73f,.23f,-.04f},
  {2.16f,13.07f,.16f,.19f,.11f,.19f},{2.31f,13.07f,.16f,.19f,.11f,.19f},
  {2.46f,12.41f,.15f,-.26f,-.04f,-.07f},{2.59f,12.76f,.13f,.45f,.13f,.06f},
  {trickCycle,4*Pi+.28f,.14f,0,0,0}
 };
 int i=1;
 while(i+1<int(std::size(moves))&&moves[i].at<time)++i;
 const Key& a=moves[i-1];const Key& z=moves[i];
 const float t=smooth(a.at,z.at,time);
 auto blend=[&](float x,float y){return x+(y-x)*t;};
 const float roll=accessibilityMode?.28f:blend(a.roll,z.roll)+1.23f*pulse;
 const float fan=accessibilityMode?.14f:blend(a.spread,z.spread);
 const float tip=accessibilityMode?0:blend(a.tip,z.tip);
 const float speed=accessibilityMode?0:std::clamp((z.roll-a.roll)*t*(1-t),-1.f,1.f);
 const float extension=.80f+blend(a.dx,z.dx)+.46f*punch-.16f*wind;
 const vec3 pivot=origin+r*glm::mix(extension,reach,aim)
                  +u*(.12f+blend(a.dy,z.dy)+.12f*wind)*(1-aim)+n*(.20f+punch*.43f);
 const vec3 b=u*cosf(tip)+n*sinf(tip);
 auto ray=[&](float a){return size*(b*cosf(a)+r*sinf(a));};
 // Broken motion streaks run behind the rotating prop.
 if(std::abs(speed)>.12f){
  for(int j=0;j<2;++j){
   const float radius=j?.50f:.61f;
   const float start=roll-(j?2.54f:0);
   vec3 base=pivot-n*.09f;
   for(int k=0;k<8;++k){
    vec3 a=ray(start-.20f*speed*k),z=ray(start-.20f*speed*(k+1));
    float w=(8-k)*.0042f;
    quad(m,base+a*radius,base+z*radius,base+z*(radius-w+.004f),base+a*(radius-w),1,j?7:6);
   }
  }
 }
 if(punch>0)for(int j=-1;j<=1;++j){
  const vec3 tip=pivot+u*(.10f*j);
  tri(m,tip,tip-r*(.66f*punch)+u*.022f,tip-r*(.66f*punch)-u*.022f,1,j?6:7);
 }
 for(int j:{-1,1}){
  const float a=roll+Pi+j*fan+(j==1?.44f:-.16f)*speed;
  const vec3 axis=ray(a),w=ray(a+Pi*.5f),q=pivot+n*(j*.025f);
  auto bar=[&](float width,float bottom,float top,int ink,float layer){
   vec3 from=q+axis*bottom+n*layer,to=q+axis*top+n*layer;
   quad(m,from-w*width,from+w*width,to+w*width,to-w*width,1,ink);
  };
  bar(.066f,-.025f,.51f,7,0);bar(.032f,.066f,.477f,j==1?6:5,.007f);
  for(int i=0;i<3;++i)bar(.019f,.17f+i*.09f,.211f+i*.09f,7,.011f);
 }
 // A short, chess-piece gauntlet snaps forward on the sixth beat.
 if(pulse>.01f){
  const vec3 at=pivot-r*.20f+n*.125f;
  auto band=[&](float a,float b,float w,float h,float tone,int ink){
   tube(m,at+r*(a*pulse),at+r*(b*pulse),w*pulse,h*pulse,8,tone,ink);
  };
  band(-.36f,-.21f,.09f,.14f,.22f,8);
  band(-.23f,-.15f,.161f,.161f,1,6);
  band(-.16f,.09f,.14f,.155f,1,7);
  for(int j=-1;j<=1;++j){
   const vec3 knuckle=at+(u*(.084f*j)+r*.042f+n*.118f)*pulse;
   tube(m,knuckle,knuckle+r*(.08f*pulse),.041f*pulse,.038f*pulse,6,1,5);
  }
 }
 const vec3 blade=ray(roll),edge=ray(roll+Pi*.5f),base=pivot+n*.066f;
 auto point=[&](float x,float y,float depth){return base+blade*y+edge*x+n*depth;};
 quad(m,point(-.078f,0,0),point(.081f,0,0),point(.081f,.39f,0),point(-.066f,.625f,0),1,7);
 quad(m,point(-.048f,.07f,.006f),point(.047f,.07f,.006f),point(.047f,.378f,.006f),point(-.038f,.552f,.006f),1,5);
 tri(m,point(-.04f,.09f,.011f),point(.011f,.09f,.011f),point(-.038f,.48f,.011f),.63f,8);
 const float shine=combatMotion::beat(time,.43f,.51f,.64f)+combatMotion::beat(time,1.5f,1.59f,1.73f);
 if(shine>0&&!accessibilityMode){
  const vec3 at=point(-.04f,.54f,.03f);
  for(vec3 d:{r,-r,u,-u})tri(m,at+d*(.16f*shine),at-glm::cross(n,d)*.031f,at+glm::cross(n,d)*.031f,1,6);
 }
 tube(m,base-n*.03f,base+n*.02f,.092f*size,.092f*size,9,1,7);
 tube(m,base+n*.02f,base+n*.03f,.052f*size,.052f*size,8,1,6);
}

// The pressure front curls up from the floor. Both skirts are cut away
// against the same walls that stop the travelling damage.
static void drawHammerWave(Mesh& m){
 const auto& wave=hammerWave;
 if(wave.age>=HammerWave::duration)return;
 const float t=wave.age/HammerWave::duration;
 const float radius=wave.radius(),power=smooth(0,.13f,t)*(1-smooth(.40f,1.f,t));
 if(power<.005f)return;
 const vec3 origin(wave.center.x,.045f,wave.center.y),up(0,1,0);
 constexpr int segments=48;
 const auto& circle=unitCircle(segments);
 struct Slice {vec3 foot,lip,rim,inner;bool open;};
 Slice prev{};
 for(int i=0;i<=segments;++i){
  const vec3 d(circle[i].x,0,circle[i].y);
  const float f=hash((i%segments)+318);
  const float high=power*(.65f+.19f*f+.18f*sinf(i*(Pi/4)-6*t))*(accessibilityMode?.46f:1.f);
  Slice s;
  s.foot=origin+d*radius;
  s.lip=s.foot-d*(radius*.085f)+up*high;
  s.rim=s.lip-d*(.095f*power)-up*(.07f*power);
  s.inner=origin+d*(radius*.61f);
  s.open=dungeon.clear(origin.x,origin.z,s.foot.x,s.foot.z,.04f);
  if(i&&s.open&&prev.open){
   quad(m,prev.foot,s.foot,s.lip,prev.lip,power*.54f,69);
   quad(m,prev.inner,s.inner,s.rim,prev.rim,power*.23f,69);
   quad(m,prev.rim,s.rim,s.lip,prev.lip,1,i%12<8?6:7);
   if(i%8<6){
    auto curl=[&](const Slice& q,float band){
     return glm::mix(q.inner,q.rim,.40f+band)+up*(power*.12f);
    };
    quad(m,curl(prev,0),curl(s,0),curl(s,.085f),curl(prev,.085f),1,7);
   }
   if(i%3==0&&!accessibilityMode){
    const vec3 chip=s.lip+up*(.08f+f*.42f)*power;
    const vec3 w=vec3(-d.z,0,d.x)*(.073f*power);
    tri(m,chip-w,chip+w,chip+up*(power*.135f),1,7);
    tri(m,chip-w,chip+w,chip-d*(.17f*power),1,6);
    tri(m,s.inner-w*.36f,s.inner+w*.36f,s.lip,1,7);
   }
  }
  prev=s;
 }
}

static void hopPose(Mesh& m,combatMotion::Pose& pose,vec3 foot,const KnightHop& hop,vec2 travel){
 const float speed=glm::length(travel);
 const vec3 dir=vec3(travel.x,0,travel.y)/std::max(.1f,speed);
 if(hop.air<=0){
  const float t=KnightHop::late-hop.grace;
  pose.press+=.21f*(1.f-smooth(0,.095f,t))-.043f*combatMotion::beat(t,.046f,.109f,.17f);
  pose.weight(dir,.18f*(1-smooth(0,.14f,t)));
  return;
 }
 const float phase=1.f-hop.air/KnightHop::flight;
 const float spring=combatMotion::beat(phase,0,.19f,.44f);
 const float dive=smooth(.52f,.94f,phase);
 pose.press+=.22f*(1.f-smooth(0,.095f,phase))-.14f*spring+.087f*dive;
 pose.weight(dir,-.21f*spring+.25f*dive,.081f*dive-.04f*spring);
 pose.turn+=.18f*sinf(phase*Pi*2);
 if(hop.streak==0||speed<3.f)return;
 const vec3 side(-dir.z,0,dir.x);
 const float length=smooth(3,6.1f,speed)*smooth(0,.21f,phase)*(1-smooth(.70f,1,phase));
 if(length<.025f)return;
 for(int k=-1;k<=1;++k){
  const vec3 at=foot+side*(.24f*k)-dir*.18f+vec3(0,.24f+.10f*k,0);
  const vec3 edge=vec3(0,.03f*length,0);
  tri(m,at-edge,at+edge,at-(dir+vec3(0,.62f-phase,0))*(length*(1.12f-.24f*k*k)),1,k?7:6);
 }
}
