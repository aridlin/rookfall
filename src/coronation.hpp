#pragma once

// Stage the winners in the cleared arena without moving either fighter.
// All transforms are functions of the ending clock, even when the game is paused.
namespace coronation {
static bool visible(){return screen==Screen::Victory&&!accessibilityMode&&victoryClock()>=0;}
static float age(){return std::min(victoryClock(),victoryResultsAt);}
static vec3 stage(){
 const auto c=dungeon.roomWith(Dungeon::Role::Arena).center;
 return {Dungeon::center(c.x),0,Dungeon::center(c.z)};
}
static mat4 camera(float aspect,vec3& eye){
 const float t=age();
 const float ease=1.f-std::pow(1.f-std::min(t/victoryResultsAt,1.f),3.f);
 const float angle=-.64f+.84f*ease,range=5.8f-1.08f*ease+.25f*smooth(1.05f,2.4f,t);
 const float distance=range*std::max(1.f,(coopActive?.91f:.56f)/aspect);
 const float hit=combatMotion::beat(t,victoryLanding-.01f,victoryLanding+.04f,victoryLanding+.22f);
 eye=stage()+vec3(distance*sinf(angle),2.88f-1.62f*ease,distance*cosf(angle));
 const vec3 look=stage()+vec3(0,1.35f+.17f*ease-.08f*hit,0);
 return glm::perspective(glm::radians(41.f),aspect,.06f,92.f)*glm::lookAt(eye,look,vec3(0,1,0));
}
static void crown(Mesh& m,vec3 p,float turn){
 auto point=[&](int i,float y,float radius){
  const float a=turn+Pi*i/8.f;
  return p+vec3(radius*sinf(a),y,radius*cosf(a));
 };
 for(int i=0;i<16;++i){
  auto tooth=[&](int j,float inset){return point(j,j%2?.19f:.47f-inset,j%2?.415f:.50f-inset*.35f);};
  quad(m,point(i,0,.39f),point(i+1,0,.39f),tooth(i+1,0),tooth(i,0),1,7);
  quad(m,point(i,.045f,.401f),point(i+1,.045f,.401f),tooth(i+1,.083f),tooth(i,.083f),1,6);
  if(i%2==0){
   const auto at=point(i,.158f,.461f);
   quad(m,at-vec3(0,.068f,0),point(i+1,.158f,.505f)*.29f+at*.71f,
        at+vec3(0,.085f,0),point(i-1,.158f,.505f)*.29f+at*.71f,1,5);
  }
 }
 const vec3 up(0,1,0);
 tube(m,p,p+up*.08f,.441f,.441f,24,1,7);
 tube(m,p+up*.019f,p+up*.059f,.448f,.448f,24,1,6);
}
static void draw(Mesh& m,vec3 eye){
 const float t=age(),dt=t-victoryLanding;
 const vec3 base=stage(),up(0,1,0);
 const float rise=smooth(0,.58f,t),hit=combatMotion::beat(dt,-.015f,.042f,.18f);
 const float width=coopActive?1.90f:1.41f;
 for(int k=0;k<3;++k){
  const float y=.105f*k*rise,r=width-k*.154f;
  auto at=[&](float h){return base+up*(y+rise*h);};
  tube(m,at(0),at(.105f),r,r,32,.84f,8);
  tube(m,at(.043f),at(.075f),r+.004f,r+.004f,32,1,6);
  ring(m,at(.106f),r-.021f,.034f,0,2*Pi,1,7);
 }
 for(int sign:{-1,1}){
  // Two pennants unfurl in time with the platform.
  const vec3 pole=base+vec3(sign*(width+.39f),0,-1.34f);
  tube(m,pole,pole+up*4.35f,.036f,.036f,8,1,7);
  const float bottom=4.25f-3.59f*smooth(.05f,.91f,t);
  auto edge=[&](int i,float h){
   float f=i/8.f;
   return pole+vec3((f-.5f)*.97f,h,.13f*sinf(f*Pi*3+t*4));
  };
  for(int j=0;j<8;++j){
   auto low=[&](int i){return edge(i,bottom+std::abs(i-4)*.085f);};
   quad(m,edge(j,4.65f),edge(j+1,4.65f),low(j+1),low(j),.68f+.22f*cosf(j+t*4),8);
   quad(m,low(j),low(j+1),low(j+1)+up*.14f,low(j)+up*.14f,1,6);
   if(j==3||j==4){
    const vec3 lip(0,0,.009f);
    quad(m,low(j)+lip,low(j+1)+lip,edge(j+1,4.6f)+lip,edge(j,4.6f)+lip,1,6);
   }
  }
 }
 for(int seat=0;seat<(coopActive?2:1);++seat){
  const vec3 at=base+up*(.315f*rise+.014f)+vec3(coopActive?(seat?.65f:-.65f):0,0,0);
  contact(m,at,.52f);
  const int skin=coopActive?coopSkins[seat]:equippedRook();
  piece(actorSprites,at,eye,seat?-.68f:.68f,playerActor(roles[seat],rookActor(skin)),
        PieceSize::Rook,0,runRookMaterial(skin),0,hit*.108f);
  const float top=actorSprites.back().p.y;
  const float fall=1.f-smooth(.28f,victoryLanding,t);
  const float bounce=dt>0?.17f*std::abs(sinf(dt*12))*expf(-dt*5):0;
  crown(m,{at.x,top-.041f+fall*2.15f+bounce,at.z},.52f*fall+.12f*t);
 }
}
}
