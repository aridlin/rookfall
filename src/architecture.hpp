#pragma once

// Solid tiles contain the architecture. A bay's X axis runs along its wall,
// Y is up, and positive Z points into play. Recesses go into the masonry,
// leaving the movement grid, camera boom and enemy spawn lanes unchanged.
namespace architecture {
struct Span {
 unsigned first,count;
 bool visible=false,submitted=false;
 vec3 lo{100},hi{-100};
};
static Mesh shell;
static unsigned vertexCount=0;
static std::vector<Span> spans;
// Four wall faces and one stretch of floor channel per open tile.
static std::array<std::array<unsigned,5>,Dungeon::area> adjacent;
static std::array<bool,Dungeon::area> pillars;
static GLuint elements;
static int lastEye=-1;
static std::vector<uint32_t> indices;
static void init(){glGenBuffers(1,&elements);}
static unsigned finishSpan(size_t first){
 spans.push_back({unsigned(first),unsigned(shell.size()-first)});
 auto& span=spans.back();
 for(size_t i=first;i<shell.size();++i){
  span.lo=glm::min(span.lo,shell[i].p);
  span.hi=glm::max(span.hi,shell[i].p);
 }
 return unsigned(spans.size());
}
static void upload(){
 glBindBuffer(GL_ARRAY_BUFFER,buffers[architectureBuffer]);
 glBufferData(GL_ARRAY_BUFFER,shell.size()*sizeof(Vertex),shell.data(),GL_STATIC_DRAW);
 vertexCount=unsigned(shell.size());
 // Only span bounds and indices are needed on the CPU between floors.
 Mesh().swap(shell);
 lastEye=-1;
}

// Flood the four quadrants, clipping an interval of ray slopes at every open
// cell. A slope is dz/(dx+dz). Allow a whole cell of uncertainty at each
// crossing so the list is conservative for every lens position in the tile.
// The geometry stays resident; the portal test runs only on tile crossings.
static void visibleFrom(Dungeon::Cell origin){
 for(auto& span:spans)span.visible=false;
 struct Range {float lo=1,hi=0;};
 for(int sx:{-1,1})for(int sz:{-1,1}){
  std::array<Range,Dungeon::side> prev{};
  for(int z=0;z<Dungeon::side;z++){
   Range left;
   bool any=false;
   for(int x=0;x<Dungeon::side;x++){
    int i=origin.x+sx*x,j=origin.z+sz*z;
    Range above=prev[x],r;
    // The camera can see around the narrow waist of a freestanding pier.
    if(i<0||j<0||i>=Dungeon::side||j>=Dungeon::side)break;
    if(dungeon.open(i,j)||pillars[Dungeon::index(i,j)]){
     if(x+z==0)r={0,1};
     else{
      float inv=1.f/(x+z);
      r.lo=std::max(std::min(left.lo,above.lo),(z-1)*inv);
      r.hi=std::min(std::max(left.hi,above.hi),(z+1)*inv);
     }
     if(r.lo<=r.hi+.00001f){
      any=true;
      for(auto id:adjacent[Dungeon::index(i,j)])if(id)spans[id-1].visible=true;
     }else r={};
    }
    prev[x]=left=r;
   }
   if(!any)break;
  }
 }
}
static void draw(const mat4& vp,vec3 eye,bool inside){
 auto cell=Dungeon::cell(eye.x,eye.z);
 glBindVertexArray(vertexArrays[architectureBuffer]);
 ++perf.calls;
 if(!inside||!dungeon.open(cell.x,cell.z)){
  glDrawArrays(GL_TRIANGLES,0,vertexCount);
  perf.triangles+=int(vertexCount/3);
  return;
 }
 int at=Dungeon::index(cell.x,cell.z);
 if(lastEye!=at)visibleFrom(cell);
 const ViewVolume view(vp);
 bool changed=lastEye<0;
 for(auto& span:spans){
  bool show=span.visible;
  if(show)for(const auto& plane:view.planes){
   vec3 p(plane.x>0?span.hi.x:span.lo.x,plane.y>0?span.hi.y:span.lo.y,plane.z>0?span.hi.z:span.lo.z);
   if(glm::dot(vec3(plane),p)+plane.w<-.01f){show=false;break;}
  }
  changed|=show!=span.submitted;
  span.submitted=show;
 }
 lastEye=at;
 if(changed){
  indices.clear();
  for(auto& span:spans)if(span.submitted)
   for(unsigned i=0;i<span.count;i++)indices.push_back(span.first+i);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(uint32_t),indices.data(),GL_STREAM_DRAW);
 }
 glDrawElements(GL_TRIANGLES,indices.size(),GL_UNSIGNED_INT,nullptr);
 perf.triangles+=int(indices.size()/3);
}
struct Bay {
 Mesh& m;
 vec3 base,right,normal;
 float half,depth;
 int id;
 FloorTheme theme;
 vec3 p(float x,float y,float z)const{return base+right*x+vec3(0,y,0)+normal*z;}
 void rect(float l,float r,float low,float high,float z,float tone,int ink=8)const{
  quad(m,p(l,low,z),p(r,low,z),p(r,high,z),p(l,high,z),tone,ink);
 }
 // Extrude the actual section, including the lit top and dark underside.
 void ledge(float l,float r,float y,float h,float back,float front,float tone,int ink=8)const{
  rect(l,r,y,y+h,front,tone,ink);
  quad(m,p(l,y+h,front),p(r,y+h,front),p(r,y+h,back),p(l,y+h,back),std::min(.99f,tone+.21f),ink);
  quad(m,p(l,y,back),p(r,y,back),p(r,y,front),p(l,y,front),tone*.6f,ink);
 }
 void beam(vec2 a,vec2 b,float width,float z,float t,int ink=8)const{
  vec2 s=glm::normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
  auto at=[&](vec2 v){return p(v.x,v.y,z);};
  quad(m,at(a-s),at(b-s),at(b+s),at(a+s),t,ink);
 }
 void post(float x,float y,float w,float h,float back,float front,float tone)const{
  float l=x-w*.5f,r=x+w*.5f;
  rect(l,r,y,y+h,front,tone);
  quad(m,p(l,y,back),p(l,y,front),p(l,y+h,front),p(l,y+h,back),tone*.64f,8);
  quad(m,p(r,y,front),p(r,y,back),p(r,y+h,back),p(r,y+h,front),tone*.43f,8);
 }
 void circle(float x,float y,float r,float z,float t,int ink=8,int n=16)const{
  auto& arc=unitCircle(n);
  auto at=[&](int i){return p(x+r*arc[i].x,y+r*arc[i].y,z);};
  for(int i=1;i<=n;i++)tri(m,p(x,y,z),at(i-1),at(i),t,ink);
 }
 // Stretch each band into the next. The recess narrows behind the jambs
 // so that even a return on a one-cell pier has solid corners.
 void transition(float l,float r,float y,float h,float from,float to,float t)const{
  quad(m,p(l,y,from),p(r,y,from),p(r,h,to),p(l,h,to),t,8);
 }
 void frame(float w,float y,float z,float t)const{
  rect(-w,w,y-.046f,y+.046f,z,t);
 }
};
enum class Motion {Fan,Scope,Clock,Window,Heat,Steam,Pier};
static FloorTheme district;
static unsigned processedBlows;
static bool loadScars;

struct Moving {
 Motion kind;
 vec3 center,axis;
 float size,phase;
 unsigned first=0;
 bool broken=false;
 float brokenAt=0;
 vec3 damageAxis{};
 float daylightReach=0;
};
static std::vector<Moving> mechanisms;
static void motion(const Bay& b,Motion kind,float x,float y,float z,float scale){
 mechanisms.push_back({kind,b.p(x,y,z),b.right,scale,hash(b.id)*2*Pi});
}

static bool industrial(FloorTheme t){
 return t==FloorTheme::Boilerworks||t==FloorTheme::Signals||t==FloorTheme::Barracks||t==FloorTheme::Calibration;
}

// The continuous plinth is also a solid writing surface for the Adventure Line.
static void plinth(const Bay& b,float top){
 float w=b.half;
 bool metal=industrial(b.theme);
 b.rect(-w-.004f,w+.004f,-.004f,top+.004f,0,metal?.42f:.68f);
 b.transition(-w,w,0,.12f,.09f,.09f,.16f);
 b.transition(-w,w,.12f,.18f,.09f,0,.85f);
 b.ledge(-w,w,top-.10f,.10f,0,.085f,metal?.26f:.35f);
 b.rect(-w,w,top-.16f,top-.135f,.008f,.13f);
 if(metal){
  for(float sign:{-1.f,1.f}){
   float x=sign*(w-.12f);
   b.rect(x-.08f,x+.08f,.18f,top-.10f,.009f,.22f);
   b.rect(x-.025f,x+.025f,.24f,.31f,.012f,.80f);
  }
 }else{
  int n=std::max(1,int(roundf(w*1.65f)));
  float width=2*w/n;
  for(int i=0;i<n;++i){
   float l=-w+i*width+.075f,r=l+width-.15f;
   b.rect(l,r,.235f,top-.205f,.004f,.32f);
   b.rect(l+.025f,r-.025f,.253f,top-.246f,.008f,.82f);
   b.rect(l+.025f,r-.025f,.253f,.284f,.011f,.97f);
  }
 }
}
static void capital(const Bay& b){
 const float w=b.half;
 b.rect(-w,w,3.546f,4.2f,0,.55f);
 b.ledge(-w,w,3.56f,.085f,0,.105f,.28f);
 b.ledge(-w,w,3.71f,.18f,0,.14f,.67f);
 b.rect(-w,w,3.94f,4.2f,.009f,.23f);
}

// Alternate full-height sections break up long banks of windows and gauges.
static void upright(const Bay& b,float x,float y,float end,float radius,float z,float tone){
 constexpr float shades[]={.27f,.59f,.93f,.68f,.42f,.21f};
 for(int j=0;j<6;++j){
  float a=Pi*j/6,f=Pi*(j+1)/6;
  float l=x-radius*cosf(a),u=x-radius*cosf(f),s=z+radius*sinf(a),e=z+radius*sinf(f);
  quad(b.m,b.p(l,y,s),b.p(u,y,e),b.p(u,end,e),b.p(l,end,s),shades[j]*tone,8);
 }
}
static void pipes(const Bay& b,float w,float back,bool organ){
 if(!organ)motion(b,Motion::Steam,0,1.34f,.09f,w);
 const int count=std::max(3,int(w*(organ?7:4))|1);
 float pitch=2*w/count,r=std::min(b.depth*.39f,pitch*.45f);
 for(int i=0;i<count;i++){
  float x=-w+(i+.5f)*pitch,z=back+r+.017f;
  float top=organ?3.29f-fabsf(x/w)*1.13f:3.47f;
  upright(b,x,1,top,r,z,organ?1.f:.74f);
  if(organ){
   b.rect(x-r*.67f,x+r*.67f,1.34f,1.44f,z+r+.007f,.12f);
   b.rect(x-r,x+r,top-.062f,top,z+r+.007f,.31f);
  }
 }
 for(float y:{1.16f,organ?1.66f:2.8f})b.ledge(-w,w,y,.093f,back,.008f,.42f);
}
static void effigy(const Bay& b,float w,float back){
 // Stone sentinels in the deep reveals of the gallery and crown room.
 bool rook=b.id%2;
 float size=std::min(.49f,w*.72f),z=back*.47f;
 auto section=[&](float h,float top,float r,float s,float tone,int ink=8){
  tube(b.m,b.p(0,h,z),b.p(0,top,z),size*r,size*s,10,tone,ink);
 };
 b.ledge(-w,w,1,.25f,back,.072f,.38f);
 section(1.25f,1.38f,1,1,.85f);
 section(1.38f,1.51f,.98f,.7f,.58f);
 section(1.51f,1.98f,.72f,.42f,.89f);
 section(1.98f,2.13f,.42f,.77f,.78f);
 section(2.13f,2.21f,.76f,.76f,1,6);
 if(rook){
  section(2.21f,2.58f,.67f,.83f,.95f);
  for(int j=0;j<6;++j){
   float a=Pi*j/3.f;
   box(b.m,b.p(cosf(a)*size*.62f,2.64f,z+sinf(a)*size*.62f),{size*.38f,.16f,size*.38f},.84f,8);
  }
 }else{
  section(2.21f,2.31f,.42f,.7f,.62f);
  section(2.31f,2.47f,.70f,.69f,.80f);
  section(2.47f,2.66f,.69f,.26f,.96f);
  section(2.66f,2.75f,.26f,0,.98f);
 }
}
static void switchboard(const Bay& b,float w,float back){
 int count=std::max(2,int(w*3));
 for(int i=0;i<count;i++){
  float step=2*w/count,x=-w+(i+.5f)*step,z=back*.45f;
  b.post(x,1,step*.87f,2.42f,back,z,.32f);
  for(int j=0;j<5;++j){
   float y=1.27f+.41f*j;
   b.rect(x-step*.36f,x+step*.36f,y,y+.26f,z+.015f,.16f);
   for(int k=0;k<3;++k){
    float l=x+step*(-.28f+.17f*k);
    b.rect(l,l+step*.09f,y+.078f,y+.168f,z+.027f,.83f,(b.id+i*5+j+k)%11?8:6);
   }
  }
 }
}
static void boiler(const Bay& b,float w,float back){
 // Flanged steam mains pass behind the open frame.
 int n=w>.83f?3:2;
 float step=2*w/n;
 for(int i=0;i<n;i++){
  float x=-w+(i+.5f)*step,r=std::min(step*.41f,b.depth*.40f);
  float z=back+r+.015f;
  upright(b,x,.99f,3.53f,r,z,.82f);
  for(float y:{1.23f,2.77f}){
   b.ledge(x-r-.02f,x+r+.02f,y,.13f,z,z+r+.02f,.21f);
   b.rect(x-r*.68f,x+r*.68f,y+.04f,y+.075f,z+r+.026f,.88f);
  }
 }
 const float r=std::min(.57f,w*.72f);
 b.circle(0,2.03f,r+.08f,.025f,.15f);
 b.circle(0,2.03f,r,.029f,.67f);
 b.circle(0,2.03f,r*.86f,.035f,.12f);
 motion(b,Motion::Fan,0,2.03f,.043f,r*.82f);
 if(foundryWorks()){
  b.rect(-w,w,1.015f,1.14f,.02f,1,6);
  motion(b,Motion::Heat,0,1.14f,.028f,w);
 }
}
static void shelving(const Bay& b,float w,float back,bool assay){
 // Shelf fronts sit farther forward than the files. A few gaps leave
 // dark pockets between the bindings and the back of the cases.
 int rows=assay?3:4;
 for(int row=0;row<rows;row++){
  float pitch=2.49f/rows,y=1.f+pitch*row;
  int n=std::max(2,int(2*w/(assay?.60f:.32f)));
  float width=2*w/n;
  for(int i=0;i<n;i++){
   int seed=b.id+row*71+i*137;
   if(hash(seed)<.12f)continue;
   float l=-w+i*width+.013f,r=l+width-.026f;
   float z=back*(.23f+hash(seed+9)*.39f);
   if(assay){
    for(int k=0;k<2+(seed%3);k++){
     float inset=.018f*k;
     float h=y+.088f+k*.126f;
     b.ledge(l+inset,r-inset,h,.105f,z-.035f,z,k==2&&i==0?1:.72f,k==2&&i==0?6:8);
    }
   }else{
    float top=y+.28f+hash(seed+4)*.31f;
    b.rect(l,r,y+.06f,top,z,.3f+hash(seed+7)*.54f);
    b.rect(l+.028f,r-.028f,top-.16f,top-.09f,z+.009f,.98f,seed%13?8:6);
    b.rect(l+.03f,l+.052f,y+.07f,top,z+.007f,.18f);
   }
  }
  b.ledge(-w,w,y,.069f,back,.016f,.48f);
 }
}
static void foliage(const Bay& b,float w,float back){
 // Folded blades in two planes in front of the greenhouse panes.
 for(int i=0;i<5;i++){
  float x=(i-2)*w*.36f,z=back*(i%2?.28f:.56f);
  float h=1.5f+hash(b.id+i)*1.14f;
  float lean=(hash(b.id+i+20)-.5f)*.38f*w;
  b.beam({x,1.f},{x+lean,h},.034f,z,.18f);
  for(int j=0;j<4;j++){
   float y=1.22f+(h-1.22f)*j/3;
   float a=x+lean*(y-1)/(h-1);
   float sign=(i+j)%2?1.f:-1.f;
   float l=std::min(.3f,w*.47f);
   float end=std::clamp(a+sign*l*1.42f,-w,w);
   vec3 stem=b.p(a,y,z+.008f),tip=b.p(end,y+l,z+.025f);
   vec3 ridge=b.p((a+end)*.5f,y+l*.46f,z+.087f);
   vec3 upper=b.p((a+end)*.5f,y+l*.95f,z+.026f),lower=b.p((a+end)*.5f,y,z+.026f);
   if(sign<0)std::swap(upper,lower);
   quad(b.m,stem,ridge,tip,upper,.48f,8);
   quad(b.m,stem,lower,tip,ridge,.16f,8);
  }
 }
 b.ledge(-w,w,1.f,.21f,back,.031f,.31f);
 b.ledge(-w,w,1.21f,.06f,back,.054f,.71f);
}
static void aperture(const Bay& b,float w,float back){
 using T=FloorTheme;
 const float z=back+.014f;
 bool slim=w<.54f;
 float choice=hash(b.id+117);
 if((b.theme==T::Gallery||b.theme==T::CrownVault)&&!slim&&choice<(b.theme==T::Gallery?.31f:.57f)){
  effigy(b,w,back);return;
 }
 if(b.theme==T::Chapel&&(slim||choice<.24f)){pipes(b,w,back,true);return;}
 if((b.theme==T::Boilerworks||b.theme==T::Calibration)&&(slim||choice<.38f)){
  pipes(b,w,back,false);return;
 }
 if(b.theme==T::Signals&&(slim||choice<.42f)){switchboard(b,w,back);return;}
 if(b.theme==T::Assay&&slim){pipes(b,w,back,false);return;}
 switch(b.theme){
 case T::Records:case T::Assay:
  shelving(b,w,back,b.theme==T::Assay);break;
 case T::Boilerworks:boiler(b,w,back);break;
 case T::Barracks:{
  // Armoured shutters with a narrow daylight slit and suspended pennant.
  for(int j=0;j<7;j++){
   float y=1.02f+.354f*j;
   b.transition(-w,w,y,y+.314f,back+.16f,back+.021f,j==3?.88f:.45f);
  }
  if(slim||choice<.34f)return;
  float a=std::min(.42f,w*.54f);
  b.rect(-a,a,1.77f,3.39f,z+.22f,1,6);
  tri(b.m,b.p(-a,1.77f,z+.22f),b.p(0,1.46f,z+.22f),b.p(a,1.77f,z+.22f),1,6);
  for(int i=0;i<2;++i)for(float s:{-1.f,1.f})
   b.beam({0,2.1f+i*.21f},{s*a*.72f,2.28f+i*.21f},.069f,z+.23f,.94f);
  break;
 }
 case T::Signals:{
  float r=std::min(w*.83f,.73f);
  b.rect(-w,w,1.3f,3.37f,z,.34f);
  b.circle(0,2.26f,r+.053f,z+.012f,.75f);
  b.circle(0,2.26f,r,z+.023f,.12f);
  b.circle(0,2.26f,r*.67f,z+.035f,.43f);
  b.circle(0,2.26f,r*.61f,z+.049f,.12f);
  b.frame(r,2.26f,z+.057f,.36f);
  b.rect(-.025f,.025f,2.26f-r,2.26f+r,z+.063f,.47f);
  motion(b,Motion::Scope,0,2.26f,z+.084f,r);
  for(int j=-2;j<=2;++j){
   float x=j*w*.33f;
   b.rect(x-.08f,x+.08f,1.11f,1.19f,z+.07f,.77f,j==1?6:8);
  }
  break;
 }
 case T::Calibration:{
  float r=std::min(.85f,w*.84f);
  b.circle(0,2.26f,r+.06f,z,.42f,8,24);
  b.circle(0,2.26f,r,z+.014f,.96f,8,24);
  for(int i=0;i<16;++i){
   const auto u=unitCircle(16)[i];vec2 axis(u.x,u.y),c(0,2.26f);
   b.beam(c+axis*(r*.94f),c+axis*(r*(i%4?.83f:.67f)),.04f,z+.02f,.14f);
  }
  motion(b,Motion::Clock,0,2.26f,z+.04f,r);
  break;
 }
 case T::Gallery:case T::Chapel:case T::Conservatory:case T::CrownVault:{
  bool chapel=b.theme==T::Chapel,crown=b.theme==T::CrownVault;
  if(!crown){
   // A local coordinate system per pane keeps the tracery centered even
   // where a door cuts the arcade short.
   motion(b,Motion::Window,0,1.0f,z,w);
   auto& pane=mechanisms.back();
   pane.first=unsigned(b.m.size());
   // End the pool of light at the first return wall, even in a short hall.
   const vec3 direction=b.normal+b.right*((.77f*b.right.x+.51f*b.right.z)/(chapel?4.7f:4.15f));
   const vec3 start=pane.center+b.normal*.54f;
   for(float d=chapel?4.7f:4.15f;d>=1.55f;d-=.45f){
    vec3 end=pane.center+direction*d;
    if(dungeon.clear(start.x,start.z,end.x,end.z,.052f)){pane.daylightReach=d;break;}
   }
   for(auto corner:{vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1)}){
    Vertex v(b.p((corner.x*2-1)*w,1.f+corner.y*2.51f,z),{w,64});
    v.setSpriteCorner(corner);
    b.m.push_back(v);
   }
  }
  if(crown){
   b.rect(-w,w,1,3.51f,z,.32f);
   b.rect(-w*.54f,w*.54f,1.f,3.51f,z+.01f,.14f);
   float a=std::min(w*.77f,.58f);
   for(int i=-1;i<=1;i++){
    float x=i*a*.63f;
    tri(b.m,b.p(x-.36f*a,1.9f,z+.04f),b.p(x+.36f*a,1.9f,z+.04f),b.p(x,2.52f+(i?0:.34f),z+.04f),1,6);
   }
   b.rect(-a,a,1.69f,1.84f,z+.04f,1,6);
   for(float s:{-1.f,1.f})b.post(s*w*.82f,1,.083f,2.49f,z,back*.45f,.79f);
  }else{
   const int count=w>.75f?3:2;
   for(int i=1;i<count;i++)b.post(-w+2*w*i/count,1.f,.055f,2.5f,z,back*.70f,.39f);
   b.ledge(-w,w,2.44f,.061f,z,back*.67f,.23f);
   if(chapel){
    for(int i=0;i<count;i++){
     float x=w*((2.f*i+1)/count-1),a=w*.91f/count;
     for(int j=0;j<3;j++){
      float y=1.31f+j*.52f;
      // Keep the central panes attached to their glass when it falls out.
      if(j==1&&fabsf(x)<.51f)continue;
      quad(b.m,b.p(x-a,y,z+.04f),b.p(x,y-.25f,z+.04f),b.p(x+a,y,z+.04f),b.p(x,y+.25f,z+.04f),
           .36f,(i+j)%3==1?6:8);
     }
    }
    b.circle(0,2.79f,.25f,back*.49f,.12f);
    b.circle(0,2.79f,.195f,back*.48f,1,6);
    b.circle(0,2.79f,.084f,back*.47f,.99f);
   }else if(b.theme==T::Conservatory&&choice<.82f)foliage(b,w,back);
   else{
    // A second arcade beyond the window, in hazy silhouette.
    for(int i=0;i<5;i++){
     float l=-w+.4f*w*i,h=1.28f+.47f*hash(b.id+i);
     b.rect(l,l+.4f*w,1,h,z+.02f,.72f);
     b.rect(l+.04f,l+.4f*w-.04f,h-.08f,h,z+.032f,.53f);
    }

   }
  }
  break;
 }
 }
}

// Build the lintel from a continuous profile. Each slice has a front arch
// stone, exposed soffit, and an outer spandrel up to the ceiling course.
static void arcade(const Bay& b){
 using T=FloorTheme;
 float w=b.half,back=-b.depth;
 const bool arch=b.theme==T::Gallery||b.theme==T::Chapel||b.theme==T::CrownVault;
 const bool pointed=b.theme==T::Chapel;
 float a=w-std::min(.225f,w*.26f);
 float spring=arch?2.36f:3.13f;
 float reveal=std::min(.115f,a*.22f);
 // At convex corners two bays can share a solid tile. Leave a mitred
 // web between them so a window never protrudes into the next corridor.
 float inner=std::min(a-reveal,w-b.depth-.016f);
 // Lap cut edges by a few millimetres. Independently triangulated
 // jambs and mouldings otherwise leave subpixel cracks at T junctions.
 constexpr float lap=.004f;
 b.rect(-inner-lap,inner+lap,1-lap,3.55f+lap,back,.15f);
 quad(b.m,b.p(-a,1,0),b.p(a,1,0),b.p(inner,1,back),b.p(-inner,1,back),.76f,8);
 for(float s:{-1.f,1.f}){
  float x=s*a,l=std::min(x,s*w),r=std::max(x,s*w);
  b.rect(l-lap,r+lap,1-lap,3.55f+lap,0,.54f);
  b.post((l+r)*.5f,1.f,(r-l)*.68f,2.55f,0,.084f,.74f);
  b.rect((l+r)*.5f-.018f,(l+r)*.5f+.018f,1.14f,3.41f,.092f,.25f);
  vec3 low=b.p(x,1,0),high=b.p(x,spring,0);
  vec3 rear=b.p(s*inner,1,back),top=b.p(s*inner,spring,back);
  if(s<0)quad(b.m,low,rear,top,high,.31f,8);
  else quad(b.m,rear,low,high,top,.64f,8);
  if(arch)b.ledge(l,r,spring-.12f,.12f,0,.126f,.27f);
 }
 int n=arch?10:3;
 auto profile=[&](int i){
  float t=float(i)/n;
  if(!arch)return vec2(i==0?-1.f:i==3?1.f:i==1?-.82f:.82f,i==0||i==3?0.f:.22f);
  if(pointed)return vec2(2*t-1,1.03f*sqrtf(1-std::abs(2*t-1)));
  return vec2(-cosf(Pi*t),.91f*sinf(Pi*t));
 };
 auto lip=[&](vec2 q){return b.p(a*q.x,spring+q.y,0);};
 auto rear=[&](vec2 q){return b.p(inner*q.x,spring+q.y,back);};
 auto trim=[&](vec2 q){return b.p(a*q.x,spring+q.y+.128f,0);};
 auto top=[&](vec2 q){return b.p(a*q.x,3.55f,0);};
 for(int i=0;i<n;++i){
  auto u=profile(i),v=profile(i+1);
  quad(b.m,lip(u),lip(v),trim(v),trim(u),arch&&i%2?.38f:.22f,8);
  quad(b.m,trim(u),trim(v),top(v),top(u),.71f,8);
  quad(b.m,lip(u),rear(u),rear(v),lip(v),.25f,8);
 }
 aperture(b,inner,back);
}
static void wallBay(vec2 center,vec2 inward,float width,int id,FloorTheme theme,bool fixture,bool door){
 vec3 n(inward.x,0,inward.y);
 Bay b{shell,{center.x,0,center.y},{n.z,0,-n.x},n,width*.5f,width<1.6f?.29f:.46f,id,theme};
 float w=b.half;
 capital(b);
 if(door){
  float a=doorHalfWidth;
  b.rect(-w,-a,0,doorHeight,0,.34f);
  b.rect(a,w,0,doorHeight,0,.34f);
  b.rect(-w,w,doorHeight,3.55f,0,.47f);
  b.ledge(-w,w,doorHeight,.16f,0,.14f,.22f);
  for(float sign:{-1.f,1.f})b.post(sign*(w+a)*.5f,0,.094f,doorHeight,0,.10f,.68f);
  for(int j=0;j<4;++j)b.ledge(-.49f,.49f,2.48f+j*.19f,.095f,0,.055f,.32f);
 }else{
  plinth(b,1.f);
  if(fixture){
   b.rect(-w,w,1.f,3.55f,0,.83f);
   for(float s:{-1.f,1.f})b.post(s*(w-.045f),1.f,.09f,2.55f,0,.065f,.39f);
   b.ledge(-w,w,3.23f,.094f,0,.097f,.28f);
  }else arcade(b);
 }
}
// An isolated tile is a load-bearing pier, with a square shoe and an
// octagonal shaft. Keep any face supporting a shutter or a breakable intact.
static void pier(vec2 at,FloorTheme theme){
 Mesh& m=shell;
 const bool metal=industrial(theme);
 auto band=[&](float bottom,float top,float r,float s,float tone,int ink=8){
  auto point=[&](int i,float radius,float y){
   auto v=unitCircle(8)[i];
   return vec3(at.x+v.x*radius,y,at.y+v.y*radius);
  };
  for(int j=0;j<8;++j){
   float t=tone*unitCircle(8)[j].shade;
   quad(m,point(j,r,bottom),point(j,s,top),point(j+1,s,top),point(j+1,r,bottom),t,ink);
  }
 };
 box(m,{at.x,.112f,at.y},{1.35f,.224f,1.35f},.39f,8);
 band(.224f,.39f,.66f,.55f,.81f);
 band(.39f,.51f,.57f,.57f,.23f);
 mechanisms.push_back({Motion::Pier,{at.x,0,at.y},{1,0,0},.54f,0,unsigned(m.size())});
 const float taper=metal?0.f:.10f;
 for(float y:{.51f,.79f,1.54f}){
  float top=y<.7f?.79f:y<1.f?1.54f:2.77f;
  band(y,top,.54f-taper*(y-.51f)/2.26f,.54f-taper*(top-.51f)/2.26f,metal?.5f:.85f);
 }
 band(2.77f,2.90f,.57f,.57f,.28f);
 band(2.90f,3.10f,.57f,.65f,.84f);
 band(3.10f,4.2f,.65f,.65f,.36f);
 band(1.05f,1.13f,.555f,.555f,1,6);
 if(metal)for(float h:{.68f,2.38f})band(h,h+.12f,.60f,.60f,.18f);
}
static void build(FloorTheme theme){
 district=theme;processedBlows=0;loadScars=true;
 mechanisms.clear();spans.clear();shell.clear();adjacent={};
 shell.reserve(vertexCount);
 constexpr int side=Dungeon::side;
 constexpr float tile=Dungeon::tile;
 // Index reserved wall faces by the *open* tile and its outward direction.
 // This keeps any two-wide fixture together when splitting long runs.
 std::array<std::array<int8_t,4>,Dungeon::area> face{};
 std::array<bool,Dungeon::area> support{};
 auto tag=[&](vec2 center,vec2 inward,int id){
  vec2 at=center+inward*(tile*.5f);
  auto c=Dungeon::cell(at.x,at.y);
  int direction=inward.y?int(inward.y<0):2+int(inward.x<0);
  face[Dungeon::index(c.x,c.z)][direction]=int8_t(id);
  support[Dungeon::index(c.x-int(inward.x),c.z-int(inward.y))]=true;
 };
 for(auto& d:enemyDoors)tag(d.wall,d.inward,-1);
 if(!inPractice()&&!debt.active){
  int id=0;
  for(auto& f:wallFixtures()){
   ++id;
   if(f.score==-1000)continue;
   vec2 offset=vec2(f.inward.y,-f.inward.x)*(f.widthScale==1.f?tile*.5f:0.f);
   tag(f.center-offset,f.inward,id);
   if(offset!=vec2(0))tag(f.center+offset,f.inward,id);
  }
 }
 pillars={};
 for(int z=1;z<side-1;z++)for(int x=1;x<side-1;x++){
  int i=Dungeon::index(x,z);
  if(!support[i]&&!dungeon.open(x,z)&&dungeon.open(x+1,z)&&dungeon.open(x-1,z)&&
     dungeon.open(x,z-1)&&dungeon.open(x,z+1)){
   size_t first=shell.size();
   pier({Dungeon::center(x),Dungeon::center(z)},theme);pillars[i]=true;
   unsigned id=finishSpan(first);
   adjacent[i+side][0]=adjacent[i-side][1]=adjacent[i+1][2]=adjacent[i-1][3]=id;
  }
 }
 for(int row=1;row<side-1;++row)for(int dir=0;dir<4;++dir){
  bool horizontal=dir<2;
  int step=dir%2?1:-1;
  vec2 inward=horizontal?vec2(0,-step):vec2(-step,0);
  auto type=[&](int a)->int{
   int x=horizontal?a:row,z=horizontal?row:a;
   if(!dungeon.open(x,z))return -2;
   int wall=Dungeon::index(x-int(inward.x),z-int(inward.y));
   if(dungeon.floor[wall]||pillars[wall])return -2;
   return face[Dungeon::index(x,z)][dir];
  };
  for(int a=1;a<side-1;){
   int kind=type(a);
   if(kind==-2){++a;continue;}
   int end=a+1;
   if(kind!=-1)while(end<side-1&&type(end)==kind)++end;
   while(a<end){
    int length=end-a;
    if(length>3)length=length==4?2:3;
    float along=Dungeon::center(a)+(length-1)*tile*.5f;
    float fixed=Dungeon::center(row)+step*tile*.5f;
    vec2 center=horizontal?vec2(along,fixed):vec2(fixed,along);
    size_t first=shell.size();
    if(kind==-1){
     int cell=horizontal?Dungeon::index(a,row):Dungeon::index(row,a);
     for(const auto& door:enemyDoors)if(door.cell==cell&&door.inward==inward)bakeEnemyDoorRecess(shell,door);
    }
    wallBay(center,inward,tile*length,dir*Dungeon::area+row*side+a,theme,kind>0,kind==-1);
    unsigned id=finishSpan(first);
    for(int k=a;k<a+length;k++)adjacent[horizontal?Dungeon::index(k,row):Dungeon::index(row,k)][dir]=id;
    a+=length;
   }
  }
 }
}
#include "scenery_fx.hpp"
#include "atmosphere.hpp"
static void animate(Mesh& m,const ViewVolume& view,vec3 eye){
 updateBreaks();
 drawScars(m,view);
 air(m,view,eye,g.clock);
 for(const auto& part:mechanisms){
  vec3 n(-part.axis.z,0,part.axis.x);
  vec3 delta=eye-part.center;
  if((part.kind!=Motion::Pier&&glm::dot(n,delta)<0)||glm::dot(delta,delta)>225.f||
     !view.containsSphere(part.center,part.size+3))continue;
  if(part.broken)wreckage(m,part,n);
  if(part.kind==Motion::Pier)continue;
  const float r=part.size,time=accessibilityMode?0.f:g.clock;
  Bay b{m,part.center,part.axis,n,r,0,0,FloorTheme::Gallery};
  switch(part.kind){
  case Motion::Fan:
   exhaust(b,part,time,eye);
   for(int j=0;j<(part.broken?3:5);++j){
    float angle=part.phase-(part.broken?part.brokenAt:time)*2.7f+j*2*Pi/5;
    vec2 axis(cosf(angle),sinf(angle)),cross(-axis.y,axis.x);
    auto point=[&](float x,float y){vec2 q=(axis*x+cross*y)*r;return b.p(q.x,q.y,0);};
    quad(m,point(.12f,-.09f),point(.91f,-.32f),point(.98f,.15f),point(.23f,.16f),.69f,8);
   }
   b.circle(0,0,.24f*r,.008f,1,6,8);break;
  case Motion::Scope:case Motion::Clock:{
   bool scope=part.kind==Motion::Scope;
   float tooth=floorf(time);
   float swing=smooth(0,.068f,time-tooth)+.15f*smooth(.042f,.077f,time-tooth)*(1-smooth(.077f,.15f,time-tooth));
   float angle=part.phase-(scope?time*1.6f:(tooth+swing)*Pi/8);
   vec2 axis(cosf(angle),sinf(angle));
   b.beam(-axis*.12f*r,axis*.92f*r,.045f,.004f,1,6);
   if(scope){
    // Phosphor drops away behind the scanning arm.
    vec3 prev=b.p(.91f*r*axis.x,.91f*r*axis.y,.001f);
    vec2 trail=axis;
    for(int i=1;i<=7;i++){
     trail=vec2(.98007f*trail.x-.19867f*trail.y,.19867f*trail.x+.98007f*trail.y);
     vec3 next=b.p(.91f*r*trail.x,.91f*r*trail.y,.001f);
     tri(m,b.p(0,0,.001f),prev,next,.48f-.061f*i,39);
     prev=next;
    }
    b.circle(-.42f*r,.31f*r,.081f*r,.008f,.95f,8,7);
   }
   else b.beam({0,0},{.4f*r,-.32f*r},.059f,.008f,.18f);
   b.circle(0,0,.094f*r,.011f,.62f,8,8);break;
  }
  case Motion::Heat:embers(b,part,time);break;
  case Motion::Window:daylight(b,part,time);break;
  case Motion::Steam:exhaust(b,part,time,eye);break;
  case Motion::Pier:break;
  }
 }
}
}
