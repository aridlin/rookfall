#pragma once
#ifdef _WIN32
#include "win_gl.hpp"
#else
#include <GLES3/gl3.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <array>
#include <chrono>
#include <algorithm>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
using glm::vec2;
using glm::vec3;
using glm::mat4;
struct Vertex { vec3 p; vec2 ink; vec2 spriteUV{}; float spriteScale{}; };
using Mesh=std::vector<Vertex>;

constexpr float Pi=3.14159265f;
float clamp(float x){return glm::clamp(x,0.f,1.f);}
float smooth(float a,float b,float t){float u=clamp((t-a)/(b-a));return u*u*(3-2*u);}
float hash(int i){unsigned x=unsigned(i)*747796405u+2891336453u;x=((x>>((x>>28u)+4u))^x)*277803737u;return float((x^(x>>22u))&65535u)/65535.f;}
void tri(Mesh&m,vec3 a,vec3 b,vec3 c,float tone,float ink=0){for(auto p:{a,b,c})m.push_back({p,{tone,ink}});}
void quad(Mesh&m,vec3 a,vec3 b,vec3 c,vec3 d,float t,float ink=0){tri(m,a,b,c,t,ink);tri(m,a,c,d,t,ink);}
void box(Mesh&m,vec3 p,vec3 s,float t,float k=0,mat4 transform=mat4(1)){
  vec3 v[8];for(int i=0;i<8;i++){vec3 a=p+s*vec3(i&1?.5f:-.5f,i&2?.5f:-.5f,i&4?.5f:-.5f);v[i]=vec3(transform*glm::vec4(a,1));}
  quad(m,v[0],v[2],v[3],v[1],t*.72f,k);quad(m,v[4],v[5],v[7],v[6],t*.92f,k);
  quad(m,v[0],v[4],v[6],v[2],t*.59f,k);quad(m,v[1],v[3],v[7],v[5],t*.80f,k);
  quad(m,v[2],v[6],v[7],v[3],t,k);quad(m,v[0],v[1],v[5],v[4],t*.47f,k);
}
void tube(Mesh&m,vec3 a,vec3 b,float ra,float rb,int n,float t,float k=0){
  if(glm::length(b-a)<.0001f)return;
  vec3 axis=glm::normalize(b-a),u=glm::normalize(glm::cross(axis,std::abs(axis.y)>.9f?vec3(1,0,0):vec3(0,1,0))),v=glm::cross(axis,u);
  for(int i=0;i<n;i++){float q=2*Pi*i/n,r=2*Pi*(i+1)/n;vec3 e=u*cosf(q)+v*sinf(q),f=u*cosf(r)+v*sinf(r);
    float shade=.68f+.32f*(.5f+.5f*cosf(q+.7f));quad(m,a+ra*e,a+ra*f,b+rb*f,b+rb*e,t*shade,k);
    tri(m,a,a+ra*f,a+ra*e,t*.62f,k);tri(m,b,b+rb*e,b+rb*f,t,k);
  }
}
void ring(Mesh&m,vec3 p,float rad,float width,float start,float span,float t,float k){
  for(int i=0;i<38;i++){float a=start+span*i/38,b=start+span*(i+1)/38;
    vec3 u(cosf(a),0,sinf(a)),v(cosf(b),0,sinf(b));
    quad(m,p+u*rad,p+v*rad,p+v*(rad+width),p+u*(rad+width),t,k);
  }
}
vec3 worldAt(mat4 t,vec3 p){return vec3(t*glm::vec4(p,1));}
void b(Mesh&m,mat4 t,vec3 p,vec3 s,float tone,float k=0){box(m,p,s,tone,k,t);}
void limb(Mesh&m,mat4 t,vec3 a,vec3 f,float r,float q,float tone,float k=0,int n=5){tube(m,worldAt(t,a),worldAt(t,f),r,q,n,tone,k);}
mat4 hammerPose(vec3 p,float t){
    float appear=smooth(4.34f,4.52f,t)*(1-smooth(5.96f,6.17f,t));

    // Swing about a grip; the head travels the full radius of the haft.
    float wind=smooth(4.38f,4.99f,t),drop=smooth(5.015f,5.28f,t);
    float follow=smooth(5.35f,5.53f,t),recover=smooth(5.54f,5.96f,t);
    float yaw=.12f+.63f*wind-1.96f*drop-.32f*follow+.52f*recover+.11f*expf(-6.f*std::max(0.f,t-5.56f))*sinf(20.f*std::max(0.f,t-5.56f));
    float pitch=.10f+.86f*wind-1.27f*drop-.14f*follow+.46f*recover;
    mat4 tool=glm::translate(mat4(1),p+vec3(.31f,.96f,-.04f));
    tool=glm::rotate(tool,-yaw,{0,1,0});tool=glm::rotate(tool,pitch,{0,0,1});
    tool=glm::scale(tool,vec3(appear));
    return tool;
}
void drawHammer(Mesh&m,vec3 p,float t){
    if(t<4.34f || t>=6.17f)return;
    const mat4 tool=hammerPose(p,t);
    if(t>=5.10f && t<5.279f){
      // Three tapering strokes follow actual recent positions of the striking face.
      for(int stroke=0;stroke<3;stroke++){
        float z=-.49f+.24f*stroke;
        auto ribbon=[&](int section,float side){
          float u=section/7.f;
          auto pose=hammerPose(p,t-(1-u)*.107f);
          return worldAt(pose,{1.38f+side*(.014f+.055f*u),.10f,z});
        };
        for(int j=0;j<7;j++)quad(m,ribbon(j,-1),ribbon(j+1,-1),ribbon(j+1,1),ribbon(j,1),.05f,stroke==0?1:8);
      }
    }
    auto axial=[&](float x,float a,float b,float ra,float rb,float tone,int ink){
      limb(m,tool,{x,0,a},{x,0,b},ra,rb,tone,ink,14);
    };
    limb(m,tool,{-.19f,0,0},{1.37f,0,0},.065f,.085f,.06f,8,10);
    for(int j=0;j<6;j++){float x=-.16f+.065f*j;
      limb(m,tool,{x,0,0},{x+.045f,0,0},.084f,.084f,.42f,8,10);}
    axial(1.38f,-.42f,.34f,.20f,.22f,.34f,8);
    axial(1.38f,-.52f,-.42f,.28f,.22f,.29f,0);
    axial(1.38f,-.57f,-.52f,.28f,.28f,.83f,1);
    axial(1.38f,.34f,.49f,.12f,.10f,.27f,0);
    axial(1.38f,.49f,.56f,.17f,.17f,.8f,2);
    for(float z:{-.29f,-.18f,.18f})axial(1.38f,z,z+.034f,.215f,.215f,.2f,0);
    for(int j=0;j<12;j++){auto hose=[](float u){return vec3(.24f+u*.92f,-.04f-.23f*sinf(Pi*u),.025f);};
      limb(m,tool,hose(j/12.f),hose((j+1)/12.f),.027f,.027f,.2f,0,5);}

}
GLuint compile(GLenum type,const char* src){
#ifdef _WIN32
 std::string desktop=std::string("#version 330 core")+std::strchr(src,'\n');src=desktop.c_str();
#endif
 GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
  GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char e[2000];glGetShaderInfoLog(s,sizeof(e),nullptr,e);fprintf(stderr,"%s\n",e);exit(1);}return s;}
const char* vert=R"(#version 300 es
precision highp float;precision highp int;
layout(location=0) in vec3 p;
layout(location=1) in vec2 data;layout(location=2) in vec2 spriteUV;layout(location=3) in float spriteScale;flat out float unit;
uniform mat4 vp;
uniform int impactFrame;
out vec2 uv;out vec3 pos;flat out int kind;flat out float cellId;flat out float level;
void main(){
  gl_Position=vp*vec4(p,1.);
  int ink=int(data.y+.5);
  unit=spriteScale;kind=ink;cellId=data.x;pos=p;
  const vec2 corners[6]=vec2[](vec2(0,1),vec2(1,1),vec2(1,0),vec2(0,1),vec2(1,0),vec2(0,0));
  uv=(ink==14||ink>=16)?spriteUV:corners[gl_VertexID%6];
  float tone;
  if (ink==8) tone=data.x;
  else if (ink==9) tone=data.x>.67?.5:0.;
  else if (ink==5 || ink==6 || ink==3 || ink==4) tone=1.;
  else if (ink==7 || ink==1) tone=0.;
  else if (ink==2) tone=data.x>.41?1.:.5;
  else tone=data.x<.34?0.:data.x<.54?.5:.95;
  if(impactFrame==1 && ink<3) tone=floor(tone*4.)*.25;
  level=2.*tone;
}
)";
const char* frag=R"(#version 300 es
precision highp float;precision highp int;
uniform int ditherCell;uniform sampler2D sprites;in vec2 uv;in vec3 pos;flat in float cellId;flat in int kind;flat in float level;
out vec4 outColor;
uniform vec3 accent;uniform vec3 eye;uniform mat4 vp;uniform int impactFrame;flat in float unit;
const int grid[16]=int[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
void main(){
  ivec2 cell=(ivec2(gl_FragCoord.xy)/max(1,ditherCell))&3;
  float threshold=(float(grid[cell.y*4+cell.x])+.5)/16.;
  gl_FragDepth=gl_FragCoord.z;
  if(kind==19){
    float route=1.5+3.4*sin(uv.y*.19)+1.8*sin(uv.y*.46);
    float d=abs(uv.x-route);
    bool branch=uv.y>30. && uv.y<48. && abs(uv.x-route-(48.-uv.y)*.55)<1.9;
    outColor=vec4((d<2.1||branch)?accent:vec3(step(threshold,cellId)),1);return;
  }
  if(kind==14||kind>=16){
    vec2 tile=vec2(mod(cellId,16.),floor(cellId/16.));
    vec4 texel=texture(sprites,(tile+clamp(uv,.001,.999))/vec2(16,16));
    if(texel.a<.5)discard;
    vec3 surface=pos+normalize(eye-pos)*(texel.b*128.-32.)*unit;
    vec4 projected=vp*vec4(surface,1.);
    gl_FragDepth=.5+.5*projected.z/projected.w-.00006;
    if(kind==21){outColor=vec4(texel.r<.14?vec3(0):accent,1);return;}
    if(kind==20){
      if(texel.r>.12&&texel.g<.5&&threshold>.14)discard;
      outColor=vec4(accent,1);return;
    }
    float zig=.46+.034*sin(uv.y*34.)+.023*sin(uv.y*73.);
    if((kind==17 && uv.x>zig)||(kind==18 && uv.x<=zig))discard;
    bool fracture=kind>=16 && (abs(uv.x-zig)<.019 ||
        (uv.y>.41 && uv.y<.59 && abs(uv.x-zig-(.59-uv.y)*.76)<.015));
    vec3 pigment=texel.g>.5?accent:vec3(step(threshold,texel.r));
    if(fracture)pigment=abs(uv.x-zig)<.009?vec3(0):accent;
    if(impactFrame==1)pigment=kind>=16?accent:vec3(1);
    outColor=vec4(pigment,1);return;
  }
  if(impactFrame==1){outColor=vec4(kind==1||kind==4?accent:kind>=11?vec3(0):vec3(1),1);return;}
  float shade=level;
  if(kind==11){
    float u=uv.x*length(vec2(dFdx(pos.x)+dFdy(pos.x),dFdx(pos.z)+dFdy(pos.z)));
    float along=abs(dFdx(pos.x))+abs(dFdy(pos.x))>abs(dFdx(pos.z))+abs(dFdy(pos.z))?pos.x:pos.z;
    float seam=abs(fract(along*.25+.5)-.5)*4.;
    float edge=min(pos.y,4.2-pos.y);
    shade=edge<.029 || seam<.013 ? 0.:mix(1.30,2.,smoothstep(.0,.54,edge));
    // A single outlined service hatch gives each fourth wall panel a landmark.
    vec2 hatch=abs(vec2(mod(along+8.,12.)-6.,pos.y-1.10))-vec2(.52,1.10);
    float outline=max(hatch.x,hatch.y);
    if(abs(outline)<.022)shade=0.;
    if(outline<0. && hatch.x>-.065)shade=1.55;
  }
  if(kind==12){
    vec2 tile=abs(fract(pos.xz*.5+.5)-.5);
    shade=min(tile.x,tile.y)<.0035 ? 1.48 : 2.;
  }
  if(kind==13)shade=1.94;
  if(kind==15)shade=cellId;
  if(kind==10){if(threshold>cellId)discard;shade=0.;}
  if(kind==4)shade=0.;
  outColor=vec4((kind==4||kind==6||kind==1)?accent:vec3(step(threshold,shade*.5)),1.);
}
)";
static vec3 spriteRight(1,0,0);
void piece(Mesh&m,vec3 p,vec3 eye,float heading,int type,float scale,float tilt,int state=14){
  vec3 ray=glm::normalize(eye-(p+vec3(0,.8f,0)));
  vec3 right=glm::normalize(spriteRight-ray*glm::dot(ray,spriteRight));
  vec3 up=glm::normalize(glm::cross(ray,right));
  float azimuth=ray.z*ray.z+ray.x*ray.x<.025f?0.f:atan2f(ray.x,ray.z);
  int view=(int(std::round((azimuth-heading)*16/(2*Pi)))+32)%16;
  int tier=std::clamp(int(std::round((glm::degrees(asinf(ray.y))-10)/20)),0,3);
  vec3 oldRight=right;right=right*cosf(tilt)-up*sinf(tilt);up=up*cosf(tilt)+oldRight*sinf(tilt);
  vec3 left=p-right*56.f*scale-up*29.f*scale;
  vec3 across=112.f*scale*right,rise=112.f*scale*up;
  quad(m,left,left+across,left+across+rise,left+rise,(type*4+tier)*16+view,state);
  const vec2 uv[6]={{0,1},{1,1},{1,0},{0,1},{1,0},{0,0}};
  for(int j=0;j<6;j++){m[m.size()-6+j].spriteUV=uv[j];m[m.size()-6+j].spriteScale=scale;}
}
void contact(Mesh&m,vec3 p,float radius){
  for(int i=0;i<20;i++){float a=i*Pi/10,b=(i+1)*Pi/10;
    tri(m,p,p+vec3(cosf(a)*radius,0,sinf(a)*radius*.76f),p+vec3(cosf(b)*radius,0,sinf(b)*radius*.76f),1.18,15);}
}
#include "angles.hpp"
