#pragma once

// The collider slot and any driven-piece flight may outlive the capture cue.
// Sample the original atlas so even a pawn and a knight break differently.
static constexpr float captureFragmentTime=.32f;
static void captureFragments(Mesh& sprites,const Unit& unit,int slot,vec3 base,vec3 eye,bool steady){
 const float age=std::max(0.f,unitDeathHold-unit.dead);
 if(unit.hp>0||unit.dead<=0||age>=(steady?.20f:captureFragmentTime))return;
 const float t=age/captureFragmentTime;
 const size_t first=sprites.size();
 piece(sprites,base,eye,unit.heading,int(unit.kind),unit.kind?PieceSize::Opponent:PieceSize::Pawn,0,14,3);
 const auto bottom=sprites[first],right=sprites[first+1],top=sprites[first+5];
 sprites.erase(sprites.begin()+first,sprites.end());
 const vec3 across=right.p-bottom.p,rise=top.p-bottom.p;
 const float width=glm::length(across),height=glm::length(rise);
 if(width<.001f||height<.001f)return;
 const vec3 axis=across/width,up=rise/height;
 // Two broken halves of the cast base and the ejected cap. The gaps are
 // already open on the lethal frame, including a frame held by hit-stop.
 constexpr vec2 fragments[][4]={
  {{0,0},{.44f,0},{.52f,.46f},{0,.38f}},
  {{.48f,0},{1,0},{1,.56f},{.56f,.48f}},
  {{0,.46f},{1,.63f},{1,1},{0,1}}
 };
 const float flight=steady?.42f:t*(2-t);
 const float size=steady?.62f:.78f*(1.f-smooth(.53f,1.f,t));
 const float hand=slot%2?1.f:-1.f;
 for(int i=0;i<3;++i){
  const float side=i==0?-1.f:i==1?1.f:hand;
  const bool cap=i==2;
  const vec2 pivot=(fragments[i][0]+fragments[i][1]+fragments[i][2]+fragments[i][3])*.25f;
  const float spread=cap?.37f:.28f;
  const float offset=side*((cap?.16f:.20f)+spread*flight);
  const float turn=side*((cap?.85f:.38f)+(steady?0.f:flight*(cap?1.80f:1.04f)));
  const float lift=steady?(cap?.28f:.11f):(cap?.47f:.19f)*(1.f-t)+(cap?.30f:.18f)*4*t*(1-t);
  const vec3 center=base+vec3(0,lift+unit.y,0)+axis*offset;
  const float c=std::cos(turn),s=std::sin(turn);
  const vec3 localX=(axis*c+up*s)*(size*width),localY=(up*c-axis*s)*(size*height);
  Vertex corners[]={bottom,bottom,bottom,bottom};
  for(int j=0;j<4;++j){
   const vec2 uv=fragments[i][j],local=uv-pivot;
   auto& corner=corners[j];
   corner.p=center+localX*local.x+localY*local.y;
   corner.u=uint8_t(std::lround(bottom.u+(right.u-bottom.u)*uv.x));
   corner.v=uint8_t(std::lround(bottom.v+(top.v-bottom.v)*uv.y));
   // Detached cutouts have no volume from the unbroken atlas depth map.
   corner.variant=static_cast<uint8_t>(PieceSize::Flat);
  }
  for(int j:{0,1,2,0,2,3})sprites.push_back(corners[j]);
 }
}

// Pile Driver can launch a captured piece. Keep the shot readable as a
// traveling steel slug for the whole flight, even after its cap breaks away.
static void drivenTrail(Mesh& mesh,const Unit& unit,vec3 base,bool steady){
 const float speed=glm::length(vec2(unit.vx,unit.vz));
 if(speed<.05f)return;
 const vec3 dir(unit.vx/speed,0,unit.vz/speed),side(dir.z,0,-dir.x);
 const vec3 at=base+vec3(0,.15f+unit.y,0);
 const float length=steady?.32f:std::min(1.34f,.18f*speed);
 for(float sign:{-1.f,1.f}){
  const vec3 edge=at+side*(.18f*sign);
  tri(mesh,edge-side*.062f,edge+side*.062f,edge-dir*length,1,6);
 }
 if(unit.hp<=0){
  const vec3 nose=at+dir*.21f+vec3(0,.08f,0);
  tri(mesh,at-side*.17f,at+side*.17f,nose,1,7);
  tri(mesh,at-side*.17f,at+dir*.21f,nose,1,6);
 }
}
