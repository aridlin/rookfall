#pragma once

static void drawBombBody(Mesh& mesh,vec3 p,int skin){
 if(skin>=4&&skin<=6){
  static const Mesh bodies[]={finishes::bombBody(4),finishes::bombBody(5),finishes::bombBody(6)};
  appendPosedWeapon(mesh,bodies[skin-4],glm::translate(mat4(1),p));
 }else if(skin==1){
  for(float side:{-.100f,.100f}){
   tube(mesh,p+vec3(side,-.09f,0),p+vec3(side,.105f,0),.090f,.090f,7,.62f,8);
   tube(mesh,p+vec3(side,.042f,0),p+vec3(side,.062f,0),.095f,.095f,7,1,6);
  }
  box(mesh,p+vec3(0,.087f,0),{.23f,.053f,.12f},.10f,8);
 }else if(skin==2){
  box(mesh,vec3(0),{.31f,.29f,.31f},.71f,8,glm::rotate(glm::translate(mat4(1),p),.29f,vec3(0,1,0)));
  box(mesh,p+vec3(0,.014f,0),{.34f,.055f,.34f},1,6);
 }else if(skin==3){
  tube(mesh,p+vec3(0,-.139f,0),p+vec3(0,-.101f,0),.21f,.197f,10,1,6);
  tube(mesh,p+vec3(0,-.101f,0),p+vec3(0,-.016f,0),.197f,.131f,10,.48f,8);
  tube(mesh,p+vec3(0,-.016f,0),p+vec3(0,.124f,0),.131f,.079f,10,.82f,8);
  tube(mesh,p+vec3(0,-.178f,0),p+vec3(0,-.137f,0),.038f,.049f,7,1,7);
  for(int rib=0;rib<5;++rib){
   const auto& radial=unitCircle(5)[rib];
   const vec3 side(radial.x,0,radial.y);
   tube(mesh,p+side*.085f+vec3(0,.102f,0),p+side*.139f-vec3(0,.013f,0),.017f,.018f,5,1,7);
   tube(mesh,p+side*.139f-vec3(0,.013f,0),p+side*.194f-vec3(0,.092f,0),.018f,.019f,5,1,7);
  }
 }else{
  tube(mesh,p-vec3(0,.14f,0),p-vec3(0,.065f,0),.063f,.15f,12,.27f,8);
  tube(mesh,p-vec3(0,.065f,0),p+vec3(0,.057f,0),.15f,.15f,12,.45f,8);
  tube(mesh,p+vec3(0,.057f,0),p+vec3(0,.136f,0),.15f,.060f,12,.63f,8);
 }
 tube(mesh,p+vec3(0,.117f,0),p+vec3(0,.189f,0),.063f,.04f,7,1,7);
 tube(mesh,p+vec3(0,.189f,0),p+vec3(.055f,.24f,0),.013f,.009f,5,1,6);
}
static void drawBombBlast(Mesh& mesh,vec3 center,vec3 eye,float age){
 const float beat=age/.48f;
 if(beat>=1)return;
 const float spread=bombReach()*(1.f-std::pow(1.f-clamp(.045f+beat*1.35f),3.f));
 const float fade=1.f-beat;
 ring(mesh,center,spread,.11f+.27f*fade,0,2*Pi,.22f+.73f*fade,39);
 if(beat<.65f)ring(mesh,center+vec3(0,.015f,0),spread*.76f,.19f*fade,0,2*Pi,.76f*fade,10);

 const auto& circle=unitCircle(10);
 const vec3 right=spriteRight*vec3(1,0,1);
 for(int i=0;i<20;++i){
  const float angle=i*2.399963f,r=spread*(.12f+.76f*hash(i+89));
  const vec3 direction(std::cos(angle),0,std::sin(angle));
  const vec3 ground=center+direction*r;
  if(!dungeon.clear(center.x,center.z,ground.x,ground.z,.04f))continue;
  const float lift=(.24f+.23f*(i%5))*(.42f+.87f*std::sin(Pi*beat*.81f));
  const vec3 at=ground+vec3(0,lift,0);
  const vec3 up=glm::normalize(glm::cross(right,eye-at));
  const float size=(.70f+.27f*(i%4))*(.54f+beat*.88f);
  for(int j=0;j<10;++j){
   auto point=[&](int k){
    const float edge=.74f+.27f*hash(i*19+k%10);
    return at+size*edge*(right*circle[k].x+up*(circle[k].y*.86f));
   };
   tri(mesh,at,point(j),point(j+1),fade*(.60f+.38f*hash(i+16)),i%3==0?39:10);
  }
  if(i<14&&beat<.67f){
   const vec3 side(direction.z,0,-direction.x),tip=at+direction*(.47f+.58f*beat);
   const vec3 tail=at-direction*.24f-vec3(0,.23f,0);
   tri(mesh,tip,tail+side*.08f*fade,tail-side*.08f*fade,1,i%3==0?7:6);
  }
 }
 if(beat<.23f){
  const vec3 at=center+vec3(0,.62f,0);
  const vec3 up=glm::normalize(glm::cross(right,eye-at));
  const float size=1.1f+beat*2.6f;
  for(int i=0;i<10;++i){
   const vec3 inner=at+(right*circle[i].x+up*circle[i].y)*size*.38f;
   const vec3 next=at+(right*circle[i+1].x+up*circle[i+1].y)*size*.38f;
   const vec3 point=at+(right*(circle[i].x+circle[i+1].x)+up*(circle[i].y+circle[i+1].y))*(size*.56f);
   tri(mesh,at,inner,next,1,5);
   tri(mesh,inner,point,next,1,6);
  }
 }
}
static void drawBombSmoke(Mesh& smoke,vec3 center,vec3 eye,float age){
 const float rise=1.f-std::exp(-age*1.6f);
 const float opacity=smooth(.04f,.36f,age)*(1.f-smooth(.62f,bombBlastDuration,age));
 if(opacity<=.015f)return;
 for(int i=0;i<13;++i){
  const float angle=i*2.399963f;
  const float drift=bombReach()*(.13f+.54f*hash(i+11))*(.43f+rise*.57f);
  const vec3 ground=center+vec3(cosf(angle)*drift,0,sinf(angle)*drift);
  if(!dungeon.clear(center.x,center.z,ground.x,ground.z,.06f))continue;
  const vec3 at=ground+vec3(.18f*rise,.25f+rise*(.42f+.76f*hash(i+21)),0);
  const float size=(.74f+.49f*hash(i+54))*(.52f+rise*.60f);
  const vec3 right=glm::normalize(glm::cross(eye-at,vec3(0,1,0))+vec3(.0001f))*size;
  const vec3 up=glm::normalize(glm::cross(right,eye-at))*(size*.68f);
  quad(smoke,at-right-up,at+right-up,at+right+up,at-right+up,opacity*.72f,38);
 }
}
static void drawBombReady(Mesh& mesh,vec3 rook,float age){
 const auto& circle=unitCircle(8);
 for(int i=0;i<8;++i){
  const float life=accessibilityMode?.5f:std::fmod(age*2.15f+.38f*i,1.f);
  const float fade=sinf(Pi*life);
  const vec3 radial(circle[i].x,0,circle[i].y),across(radial.z,0,-radial.x);
  const vec3 root=rook+radial*(.55f+.40f*life)+vec3(0,.14f+.20f*fade,0);
  const vec3 tip=root+radial*(.12f+.21f*fade)+across*.045f+vec3(0,.12f*fade,0);
  tri(mesh,root-across*.036f,root+across*.036f,tip,1,6);
 }
}
static void drawBombAttack(Mesh& mesh,Mesh& smoke,vec3 eye,const ViewVolume& view){
 vec3 center(bomb.target.x,.025f,bomb.target.y);
 if(!view.containsSphere(center,bombReach()+2.f))return;
 if(bomb.age<bombFuse){
  const float t=bomb.age/bombFuse;
  const auto flight=[&](float at){
   const vec2 p=glm::mix(bomb.origin,bomb.target,at*(1.35f-.35f*at));
   return vec3(p.x,.20f+.60f*(1-at)+1.40f*sinf(Pi*at),p.y);
  };
  const vec3 body=flight(t);
  drawBombBody(mesh,body,equippedWeapon(BombSlot));
  addKit(mesh,glm::translate(mat4(1),body),BombSlot,mastery.form[BombSlot]);
  if(!accessibilityMode&&t>.08f){
   const vec3 tail=flight(std::max(0.f,t-.14f));
   const vec3 middle=flight(std::max(0.f,t-.065f));
   const vec3 side=glm::normalize(spriteRight+vec3(.001f,0,0));
   tri(mesh,body+side*.07f,body-side*.07f,middle,1,6);
   tri(mesh,middle+side*.043f,middle-side*.043f,tail,.35f,10);
  }
  // Four timing marks contract towards the landing point; the outer ring
  // stays put so the blast radius remains readable throughout the fuse.
  const float approach=accessibilityMode?.72f:1.f-t;
  const float radius=.21f+bombReach()*.63f*approach;
  const auto& circle=unitCircle(4);
  for(int i=0;i<4;i++){
   vec3 inward(circle[i].x,0,circle[i].y),side(inward.z,0,-inward.x);
   vec3 at=center+inward*radius;
   tri(mesh,at+side*.12f,at-side*.12f,at-inward*.27f,1,6);
  }
  ring(mesh,center,bombReach(),.046f,0,2*Pi,.26f,10);
  return;
 }
 const float age=bomb.age-bombFuse;
 const float after=age-bombRepeatDelay;
 if(ranks[Overclock]&&after>=0&&after<.26f){
  // The repeated impact has full blast reach. Two thin rings carry the
  // second beat without stacking a second smoke cloud over the fight.
  const float t=accessibilityMode?1.f:smooth(0.f,.21f,after);
  const float radius=bombReach()*(.13f+.87f*t);
  ring(mesh,center+vec3(0,.035f,0),radius,.09f,0,2*Pi,1,6);
  if(!accessibilityMode)ring(mesh,center+vec3(0,.046f,0),radius*.91f,.035f,0,2*Pi,1,7);
 }
 if(accessibilityMode){
  if(age<.4f)ring(mesh,center,bombReach(),.065f,0,2*Pi,1,6);
  return;
 }
 drawBombBlast(mesh,center,eye,age);
 drawBombSmoke(smoke,center,eye,age);
}
