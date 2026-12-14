#pragma once

// Replace complete runs of floor tiles. The walking plane stays at y=0,
// including across the grates and the glass over the irrigation channels.
namespace floorSections {
struct Channel {vec3 center;float length;};
static std::vector<Channel> water;
static Mesh sections;
static std::array<unsigned char,Dungeon::area> deck;
static void panel(Mesh& m,float left,float right,float z0,float z1,float y,float t,int ink=8){
 quad(m,{left,y,z0},{left,y,z1},{right,y,z1},{right,y,z0},t,ink);
}
static void trench(Mesh& m,vec3 center,float length,FloorTheme t){
 constexpr float half=Dungeon::tile*.5f;
 const float x=center.x,z=center.z,a=z-length*.5f,b=z+length*.5f;
 const bool pool=t==FloorTheme::Conservatory;
 const float width=pool?.48f:.39f;
 float l=x-width,r=x+width,bed=pool?-.27f:-.61f;
 panel(m,x-half,l,a,b,0,1,12);
 panel(m,r,x+half,a,b,0,1,12);
 panel(m,l,r,a,b,bed,pool?.54f:.14f);
 for(float sign:{-1.f,1.f}){
  float side=x+sign*width,end=z+sign*length*.5f;
  quad(m,{side,0,z-length*.5f*sign},{side,bed,z-length*.5f*sign},
       {side,bed,z+length*.5f*sign},{side,0,z+length*.5f*sign},sign<0?.41f:.22f,8);
  quad(m,{x+sign*width,0,end},{x+sign*width,bed,end},
       {x-sign*width,bed,end},{x-sign*width,0,end},.26f,8);
  panel(m,side-.043f,side+.043f,a,b,.002f,.22f);
  panel(m,side-.014f,side+.014f,a,b,.003f,.76f);
  if(!pool){
   float px=x+sign*.17f;
   tube(m,{px,-.32f,a},{px,-.32f,b},.132f,.132f,8,.68f,8);
   for(float h=a+.22f;h<b;h+=1.35f)
    tube(m,{px,-.32f,h},{px,-.32f,h+.092f},.149f,.149f,8,.3f,sign<0&&t==FloorTheme::Boilerworks?6:8);
  }
 }
 if(pool){
  water.push_back({center,length});
  for(float h=a+.33f;h<b-.32f;h+=Dungeon::tile){
   for(float w:{.018f,.077f}){
    float y=h+w;
    quad(m,{l,.001f,y},{l,.001f,y+w*.5f},{r,.001f,y+.4f+w*.5f},{r,.001f,y+.4f},.91f,8);
   }
  }
  for(float h=a+.45f;h<b-.3f;h+=1.06f){
   int id=int(h*29)+int(x*47);
   float ox=x+.19f*cosf(h*3);
   for(int j=0;j<2;++j){
    vec3 pad(ox+j*.19f-.11f,-.21f+j*.018f,h+j*.19f);
    float radius=.12f+.089f*hash(id+j);
    for(int k=0;k<11;k++){
     auto edge=[&](int i){
      auto v=unitCircle(12)[(i+(unsigned(id)%12))%12];
      return pad+vec3(v.x*radius,0,v.y*radius);
     };
     tri(m,pad,edge(k+1),edge(k),j?.38f:.24f,8);
    }
   }
   if(hash(id)>.34f)for(int j=0;j<6;++j){
    auto v=unitCircle(6)[j];
    vec3 axis(v.x,0,v.y),side(-v.y,0,v.x),c(ox-.11f,-.174f,h);
    quad(m,c,c+axis*.06f+side*.039f,c+axis*.117f,c+axis*.06f-side*.039f,1,6);
   }
  }
 }else{
  int n=int(roundf(length/Dungeon::tile))*7;
  for(int j=0;j<n;++j){
   float h=a+(j+.5f)*length/n;
   panel(m,l,r,h-.051f,h+.051f,0,.76f);
   quad(m,{l,-.076f,h+.051f},{r,-.076f,h+.051f},{r,0,h+.051f},{l,0,h+.051f},.25f,8);
   quad(m,{r,-.076f,h-.051f},{l,-.076f,h-.051f},{l,0,h-.051f},{r,0,h-.051f},.32f,8);
  }
 }
 for(float h=a;h<=b+.01f;h+=Dungeon::tile){
  panel(m,l,r,std::max(a,h-.039f),std::min(b,h+.039f),.004f,.27f);
 }
}

// The lift floor is cut into a stone compass. Keep its radius larger than
// the player's cooldowns and use only alternating stone for the points.
static void rose(Mesh& m,vec3 at,bool vault){
 const float r=vault?2.16f:1.75f;
 auto point=[&](int i,float radius){
  auto v=unitCircle(32)[i%32];
  return at+vec3(v.x*radius,0,v.y*radius);
 };
 auto band=[&](int i,float a,float b,float t,int ink=8){
  quad(m,point(i,a),point(i+1,a),point(i+1,b),point(i,b),t,ink);
 };
 for(int i=0;i<32;++i){
  float inner=r*.49f;
  auto tip=point(i,r*(i%2?.68f:i%4?.83f:.96f));
  auto next=point(i+1,r*((i+1)%2?.68f:(i+1)%4?.83f:.96f));
  quad(m,point(i,inner),point(i+1,inner),next,tip,i%2?.79f:.58f,8);
  quad(m,tip,next,point(i+1,r),point(i,r),.94f,8);
  band(i,r,r+.046f,.29f);
  band(i,r+.046f,r+.133f,(i/2)%2?.94f:.48f);
  band(i,r+.133f,r+.157f,.29f);
  if(i%8==0){
   auto v=unitCircle(32)[i];vec3 a(v.x,0,v.y),s(v.y,0,-v.x);
   quad(m,at+a*(r+.18f),at+a*(r+.3f)-s*.109f,at+a*(r+.47f),at+a*(r+.3f)+s*.109f,1,6);
  }
 }
}
static void aisle(Mesh& m,vec3 c,float radius,bool chapel){
 // A runner recessed between two stone borders, with narrow woven selvedges.
 float a=c.z-radius,b=c.z+radius;
 panel(m,c.x-1.11f,c.x+1.11f,a,b,.002f,chapel?.76f:.82f);
 for(float s:{-1.f,1.f}){
  auto edge=[&](float x,float w,float y,float t,int ink=8){
   panel(m,c.x+s*x-w*.5f,c.x+s*x+w*.5f,a,b,y,t,ink);
  };
  edge(1.11f,.044f,.004f,.24f);edge(1.f,.084f,.004f,.41f);
  edge(.88f,.022f,.005f,.95f);
  for(float z=a+.16f;z<b;z+=.3375f){
   vec3 p(c.x+s,.006f,z);
   quad(m,p-vec3(.049f,0,0),p+vec3(0,0,.089f),p+vec3(.049f,0,0),p-vec3(0,0,.089f),1,chapel?6:5);
  }
 }
}
static void chamber(Mesh& m,const Dungeon::Room& room,FloorTheme t){
 using R=Dungeon::Role;
 using T=FloorTheme;
 vec3 c(Dungeon::center(room.center.x),.006f,Dungeon::center(room.center.z));
 if(room.role==R::Entrance&&(t==T::Gallery||t==T::CrownVault||t==T::Calibration))
  rose(m,c,t==T::CrownVault);
 if((t==T::Chapel||t==T::Records)&&(room.role==R::Entrance||room.role==R::Arena)){
  int length=0;
  while(length<4){
   int next=length+1;
   bool fits=true;
   for(int x=-1;x<=1;x++)for(int s:{-1,1})
    if(!dungeon.open(room.center.x+x,room.center.z+s*next))fits=false;
   if(!fits)break;
   length=next;
  }
  if(length>=2)aisle(m,c,(length+.5f)*Dungeon::tile,t==T::Chapel);
 }
 if(room.role==R::Arena||room.role==R::Junction){
  // The perimeter of the fighting square, inset into the room itself.
  float r=room.role==R::Arena?3.46f:1.86f;
  for(float s:{-1.f,1.f})for(float d:{0.f,.122f}){
   float width=d==0?.062f:.025f;
   float x=c.x+s*(r+d),z=c.z+s*(r+d);
   panel(m,x-width,x+width,c.z-r-d,c.z+r+d,.007f,d==0?.42f:.35f);
   if(t!=T::Chapel&&t!=T::Records)
    panel(m,c.x-r-d,c.x+r+d,z-width,z+width,.007f,d==0?.42f:.35f);
  }
 }
}
static void prepare(FloorTheme theme){
 Mesh& m=sections;
 m.clear();water.clear();deck=dungeon.floor;
 using T=FloorTheme;
 bool pool=theme==T::Conservatory;
 if(!dungeon.authored)return;
 for(auto& room:dungeon.rooms)chamber(m,room,theme);
 if(!pool&&theme!=T::Boilerworks&&theme!=T::Signals)return;
 for(auto& room:dungeon.rooms){
  using R=Dungeon::Role;
  if(room.role!=R::Entrance&&room.role!=R::Arena&&room.role!=R::Junction&&room.role!=R::Combat)continue;
  for(int sign:{-1,1}){
   int x=room.center.x+sign*(room.role==R::Entrance&&!foundryWorks()?1:2),z=room.center.z;
   int radius=0;
   while(radius<3&&dungeon.open(x,z-radius-1)&&dungeon.open(x,z+radius+1))++radius;
   if(!radius)continue;
   if(!dungeon.open(x,z))continue;
   bool clear=true;
   for(int row=z-radius;row<=z+radius;++row)if(!deck[Dungeon::index(x,row)])clear=false;
   if(!clear)continue;
   const size_t first=architecture::shell.size();
   trench(architecture::shell,{Dungeon::center(x),0,Dungeon::center(z)},(2*radius+1)*Dungeon::tile,theme);
   unsigned id=architecture::finishSpan(first);
   for(int row=z-radius;row<=z+radius;++row){
    deck[Dungeon::index(x,row)]=0;
    architecture::adjacent[Dungeon::index(x,row)][4]=id;
   }
  }
 }
}
static void ripples(Mesh& m,const ViewVolume& view){
 for(auto& channel:water){
  if(!view.containsSphere(channel.center,channel.length*.5f+.6f))continue;
  float time=accessibilityMode?0.f:g.clock;
  for(int i=0;i<18;i++){
   float z=channel.center.z+(hash(i*79)-.5f)*(channel.length-.33f);
   float x=channel.center.x+(hash(i*37)-.5f)*.6f+.054f*sinf(time+z);
   float w=.085f+.058f*sinf(time*1.52f+i);
   panel(m,x-w,x+w,z,z+.016f,-.135f,.93f);
  }
 }
}
}
