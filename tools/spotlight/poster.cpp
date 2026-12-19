// Fixed-camera three-ink promotional prints. Run geometry first, then
// poster < figures.dat from an empty output folder. Units below are in
// 1920x1080 design coordinates. No game runtime dependencies.
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <png.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <string>
using namespace glm;
using std::vector;
using std::string;
constexpr float fullTurnHalf=3.14159265f;
using Color=vec3;
const Color ink(0),paper(255),red(188,53,69);
struct Face {vec3 p[3];};
struct Pixel {float depth=-1e6f,height=0;vec3 normal{};int id=-1;};
vector<Face> figures[5];
std::mt19937 engine(35);
float random(float a,float b){return a+(b-a)*float(engine()>>8)/16777216;}
float sq(float a){return a*a;}
float clamp1(float v){return std::clamp(v,0.f,1.f);}
float pulse(float d,float w){return clamp1(1-std::abs(d)/w);}
float grain(int x,int y){
 unsigned seed=(unsigned(x)*156921u)^(unsigned(y)*314673u);
 seed^=seed>>16;seed*=2246822519u;seed^=seed>>13;seed*=3266489917u;seed^=seed>>16;
 return (seed&65535u)/65535.f;
}
bool dots(float x,float y,float strength,float pitch=5.f){
 pitch*=1.24f;
 const float a=fract((x+y)*.7071f/pitch)-.5f,b=fract((x-y)*.7071f/pitch)-.5f;
 return a*a+b*b<strength*.32f;
}
struct Canvas{
 int w,h;float scale;
 vector<Color> rgb;
 vector<Pixel> buf;
 Canvas(int width,int height,int factor):w(width*factor),h(height*factor),scale(factor),rgb(w*h,ink),buf(w*h){}
 void save(const string& path,bool clear=false){
  vector<unsigned char> data(w*h*4);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   const int i=y*w+x;
   Color c=rgb[i];
   for(int k=0;k<3;k++)data[i*4+k]=c[k];
   data[i*4+3]=clear&&buf[i].id<0?0:255;
  }
  png_image out{};out.version=PNG_IMAGE_VERSION;out.width=w;out.height=h;out.format=PNG_FORMAT_RGBA;
  if(!png_image_write_to_file(&out,path.c_str(),0,data.data(),0,nullptr))std::abort();
 }
 template<typename Fn>void triangle(vec2 a,vec2 b,vec2 c,Fn pixel){
  a*=scale;b*=scale;c*=scale;
  auto det=[](vec2 u,vec2 v){return u.x*v.y-u.y*v.x;};
  float area=det(b-a,c-a);
  if(std::abs(area)<.00001f)return;
  ivec2 low=max(ivec2(0),ivec2(min(min(a,b),c)));
  ivec2 high=min(ivec2(w-1,h-1),ivec2(max(max(a,b),c)));
  for(int y=low.y;y<=high.y;y++)for(int x=low.x;x<=high.x;x++){
   vec2 v=vec2(x+.5f,y+.5f)-a;
   float t=det(v,c-a)/area,s=det(b-a,v)/area;
   if(t>=-.00001f&&s>=-.00001f&&t+s<=1.00001f)pixel(x+y*w,vec3(1-s-t,t,s));
  }
 }
 void tri(vec2 a,vec2 b,vec2 c,Color color){
  triangle(a,b,c,[&](int i,vec3){rgb[i]=color;});
 }
 void model(int type,float x,float y,float size,float lean,float pitch,float yaw,float depth,int id){
  mat4 rot=rotate(mat4(1),radians(-lean),vec3(0,0,1));
  rot=rotate(rot,radians(pitch),vec3(1,0,0));
  rot=rotate(rot,radians(yaw),vec3(0,1,0));
  for(auto& face:figures[type]){
   vec3 v[3],ys;
   for(int i=0;i<3;i++){
    ys[i]=face.p[i].y;
    v[i]=vec3(x,y,depth)+mat3(rot)*(face.p[i]-vec3(0,36,0))*vec3(size,-size,size);
   }
   vec3 normal=cross(v[1]-v[0],v[2]-v[0]);
   if(std::abs(normal.z)<1e-6f)continue;
   normal=normalize(normal);if(normal.z<0)normal=-normal;
   triangle(v[0],v[1],v[2],[&](int j,vec3 uv){
    const float z=dot(uv,vec3(v[0].z,v[1].z,v[2].z));
    if(z>buf[j].depth)buf[j]={z,dot(uv,ys),normal,id};
   });
  }
 }
 void shade(){
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int i=y*w+x;const Pixel& p=buf[i];if(p.id<0)continue;
   float u=x/scale,v=y/scale;
   bool enemy=p.id>0;
   vec3 n=p.normal;float Y=p.height;
   float spec=dot(n,normalize(vec3(-.57f,-.27f,.82f)));
   float front=dot(n,normalize(vec3(-.71f,-.64f,.4f)));
   float rim=dot(n,normalize(vec3(.94f,-.12f,.29f)));
   float bounce=dot(n,normalize(vec3(.3f,.7f,.5f)));
   bool edge=false,silver=false;
   for(int side:{-1,1}){
    int l=int(1.45f*scale)*side;
    if(x+l<0||x+l>=w||y+l<0||y+l>=h)continue;
    for(int j:{i+l,i+w*l})if(p.depth-buf[j].depth>10.f||buf[j].id!=p.id){
     edge=true;if(side<0)silver=true;
    }
   }
   const bool stripe=(Y>7.7f&&Y<11.2f)||(p.id==0&&Y>48.3f&&Y<53.1f);
   float light=clamp1((front-.39f)*1.6f);
   const bool top=n.y<-.65f,under=n.y>.38f;
   const float band=std::max(0.f,pulse(n.x+.65f,.20f))*(under?.16f:1.f);
   Color c=ink;
   if(enemy){
    float shade=clamp1(.62f+front*.70f-(under?.28f:0));
    c=(shade>.75f||dots(u,v,shade*.95f,4.2f))?paper:ink;
    if(rim>.90f)c=red;
    if(under&&bounce>.93f)c=ink;
    if(top)c=paper;
   }else{
    if(dots(u,v,.09f+light*.31f+band*.24f,5.6f))c=paper;
    if(rim>.46f&&dots(u,v,(rim-.46f)*1.25f,5.6f))c=red;
    if(rim>.955f&&!under)c=red;
    if(spec>.989f||(!under&&n.x<-.939f)||front>.982f)c=paper;
    if(n.x<-.82f&&n.x>-.94f&&dots(u,v,.42f,3.8f))c=paper;
    if(top)c=n.x<.18f?paper:red;
    if(under&&bounce>.92f)c=dots(u,v,.46f)?red:ink;
    if(Y<4.2f&&n.y<0)c=n.x<-.21f?paper:red;
    if(Y>54&&Y<55.8f)c=ink;
   }
   if(stripe)c=n.x<-.82f?paper:n.x>.52f&&dots(u,v,.53f,5.6f)?ink:red;
   if(edge)c=enemy?ink:silver?paper:red;
   rgb[i]=c;
  }
 }
 void backdrop(){
  const vec2 origin(1195,818);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   float u=x/scale,v=y/scale;vec2 p(u,v),d=p-origin;
   const float a=atan2f(d.y,d.x),radius=length(p-vec2(1438,379));
   float r=grain(int(170*a),29);
   Color c=paper;
   if(radius<488){
    c=red;
    if(dots(u,v,.06f+clamp1((v-130)/740)*.52f,5.6f))c=ink;
    if(r>.93f&&length(d)<r*690)c=ink;
   }else{
    if(dots(u,v,.51f*clamp1((990-radius)/445)*(r+.36f),6.2f))c=ink;
    // The dungeon's stepped roofline and dithered wall foot.
    int cell=int(u/90);
    float base=790-grain(cell,713)*102;
    if(v>base){
     float f=fract(u/90);
     float dy=v-base;
     bool cut=(f>.16f&&f<.37f)||(f>.63f&&f<.84f);
     if(!cut||dy>16.f)c=ink;
     if(dy>32.f&&dy<61.f&&f>.45f&&f<.55f)c=red;
    }
    if(v>600&&dots(u,v,.31f*clamp1((v-590)/200),5))c=ink;
    if(radius>499&&radius<501)c=red;
   }
   if(v>751+(u-1200)*-.048f){
    const float z=v-731+(u-1200)*.048f;
    const float col=(u-1270)/(z*2.35f),row=445.f/z;
    bool black=((int(floor(col))+int(floor(row)))&1);
    c=black?(dots(u,v,.24f,5.6f)?paper:ink):(dots(u,v,.09f,5.6f)?ink:paper);
    if(fract(row)<.044f||fract(col)<.014f)c=red;
    if(dots(u,v,.36f*clamp1((1120-u)/700.f),5.6f))c=ink;
   }
   if(u<820&&v>800&&dots(u,v,.28f*clamp1((900-u)/600.f),5.6f))c=paper;
   if((u<860&&v<370)&&dots(u,v,.47f*clamp1(1-u/860-v/370),5.7f))c=ink;
   rgb[y*w+x]=c;
  }
  for(int i=0;i<420;i++){
   float ang=random(-fullTurnHalf,fullTurnHalf);
   vec2 d(cosf(ang),sinf(ang)),s(-d.y,d.x);
   float len=random(120,870),width=random(.2f,14.f);
   if(d.x<-.6f&&d.y<-.20f)len*=.38f;
   if(d.y<-.55f)len*=.6f;
   vec2 c=origin+vec2(random(-82,82),random(-30,20));
   Color col=i%3==0?ink:i%3==1?red:paper;
   if(i<220)tri(c-s*width,c+s*width,c+d*len,col);
   else{
    vec2 b=c+d*len;
    tri(b,b+s*width,b+d*random(9,115),col);
   }
  }
  for(int k=0;k<145;k++){
   float a=random(-3.15f,-.01f);
   vec2 d(cosf(a),sinf(a)),s(-d.y,d.x);
   vec2 c=origin+d*random(180,884);
   if(c.x<848&&c.y<670)continue;
   float r=random(2,20);
   tri(c-d*r,c+s*r,c+d*r*1.6f,ink);
   tri(c-d*r,c-s*r,c+d*r*1.6f,k%3?paper:red);
   tri(c-d*r,c-s*r,c-s*r*.75f,red);
  }
 }
};
int main(){
 for(auto& item:figures){
  uint32_t n=0;if(!fread(&n,4,1,stdin)||n>100000)return 2;
  item.resize(n);if(fread(item.data(),sizeof(Face),n,stdin)!=n)return 3;
 }
 for(int id=0;id<5;id++){
  Canvas card(440,440,2);
  card.model(id,220,230,id==2?4.25f:4.6f,0,9,id==1?-56:26,0,0);
  card.shade();card.save("piece-"+std::to_string(id)+".png",true);
 }
 Canvas poster(1920,1080,2);
 poster.backdrop();
 poster.model(3,883,807,3.75f,-48,12,-23,-200,1);
 poster.model(3,1749,454,3.15f,53,-16,26,-100,2);
 poster.model(0,1325,466,10.25f,14,18,18,0,0);
 poster.model(1,1740,938,6.85f,21,10,-61,500,3);
 poster.model(3,807,1057,6.9f,-62,-6,32,500,4);
 poster.shade();poster.save("key-art.png");
}
