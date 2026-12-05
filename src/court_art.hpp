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
static void royalBoard(Mesh& m){
 if(court.warning<=0&&court.strike<=0)return;
 for(auto cell:court.target){
  float x=Dungeon::center(cell.x),z=Dungeon::center(cell.z),h=Dungeon::tile*.5f-.045f;
  auto mark=[&](float a,float b,float w,float d,float height,int ink,float tone){
   quad(m,{a,height,b},{a+w,height,b},{a+w,height,b+d},{a,height,b+d},tone,ink);
  };
  if(court.strike>0)mark(x-h,z-h,2*h,2*h,.025,6,1);
  else{
   mark(x-h,z-h,2*h,2*h,.021,10,.12);
   for(float sign:{-1.f,1.f}){
    mark(x-h,z+sign*(h-.025f)-.025f,2*h,.05f,.029,6,1);
    mark(x+sign*(h-.025f)-.025f,z-h,.05f,2*h,.029,6,1);
   }
   float arm=.12f+.25f*(1-court.warning);
   mark(x-arm,z-.035f,2*arm,.07f,.035,7,1);mark(x-.035f,z-arm,.07f,2*arm,.035,7,1);
  }
 }
}
static void royalPiece(Mesh& m,const Unit& king){
 static const Mesh model=makeIronKing();
 float fall=king.hp<=0?1-king.dead/1.2f:0;
 mat4 t=glm::translate(mat4(1),{king.x,.02f-.3f*fall,king.z});
 t=glm::rotate(t,.32f,vec3(0,1,0));t=glm::rotate(t,fall*1.35f,vec3(0,0,1));
 for(auto v:model){v.p=worldAt(t,v.p);if(king.dust>.105f&&v.ink.y==8)v.ink.y=6;m.push_back(v);}
}
static void drawLoot(Mesh& m){
 for(const auto& d:drops){
  float h=.15f+.045f*sinf(g.clock*3+d.x);
  float x=d.x,z=d.z;
  if(d.type==Loot::Shard){
   vec3 top{x,h+.15f,z},bottom{x,h-.12f,z};
   vec3 corners[]={{x-.12f,h,z},{x,h,z+.12f},{x+.12f,h,z},{x,h,z-.12f}};
   for(int j=0;j<4;j++){tri(m,top,corners[j],corners[(j+1)%4],.15,j==0?6:8);tri(m,bottom,corners[j],corners[(j+1)%4],.28,8);}
  }else if(d.type==Loot::Repair){
   box(m,{x,h,z},{.40f,.13f,.37f},.15,8);box(m,{x,h+.075f,z},{.25f,.03f,.085f},1,6);box(m,{x,h+.078f,z},{.085f,.03f,.25f},1,6);
  }else if(d.type==Loot::Seal){
   tube(m,{x,h-.06f,z},{x,h+.045f,z},.28f,.28f,8,.11f,8);
   tube(m,{x,h+.049f,z},{x,h+.072f,z},.235f,.235f,8,1,6);
   box(m,{x,h+.087f,z},{.23f,.025f,.075f},1,5);
  }else{
   tube(m,{x,h,z},{x,h+.18f,z},.28f,.4f,8,.15f,8);
   for(int j=0;j<5;j++){float a=j*2*Pi/5;vec3 p{x+.30f*cosf(a),h+.17f,z+.30f*sinf(a)};
    tube(m,p,p+vec3(0,.27,0),.10f,.025f,5,1,6);}
   ring(m,{x,.025f,z},.58f+.045f*sinf(4*g.clock),.045f,0,2*Pi,1,6);
  }
 }
}
