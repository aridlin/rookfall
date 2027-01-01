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
#include <cstdint>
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
static constexpr int tileSize=112,views=16,tiers=4,atlasActors=8,atlasColumns=18,atlasRows=34;
static constexpr int rookAtlasActor=2,sentryAtlasActor=6,chessSpriteStride=1024;
static int enemyAtlasActor(int kind){return kind==2?sentryAtlasActor:kind;}
// Logical cells 512..639 still refer to the overhead texture. The six playable
// meshes use the next IDs, packed directly after cell 511 in the main texture.
static constexpr int overheadBase=atlasActors*tiers*views,coverBase=overheadBase+atlasActors*views;
static constexpr int coverSlot[atlasActors]={0,1,2,3,-1,4,-1,5};
static constexpr int coverActors=6,coverAnchor=96,spriteTiles=coverBase+coverActors*views;
static_assert(atlasColumns*atlasRows>=overheadBase+coverActors*views&&spriteTiles<chessSpriteStride);
static constexpr float overheadElevation=86.f;
struct SpriteBounds { unsigned char left=tileSize-1,top=tileSize-1,right=0,bottom=0; };
struct AtlasLayout {
 int width=tileSize,height=tileSize,anchorX=56,anchorY=83,channels=3;
 float depthOffset=32.f,depthSpan=128.f,edgeDepth=4.f;
};
static constexpr AtlasLayout whiteLayout{80,248,40,220,2,16.f,240.f,8.f};
static std::array<SpriteBounds,spriteTiles> spriteBounds{};
// Chess pieces only use three scales. Store the scale selector next to the
// atlas coordinates so regular vertices don't carry another float.
enum class PieceSize:unsigned char { Flat, Pawn, Opponent, Rook };
static constexpr float pieceScales[]={0,.0165f,.019f,.0205f};
struct Vertex {
 vec3 p;
 float tone=0;
 unsigned char kind=0,u=0,v=0;
 unsigned char variant=0;
 Vertex(vec3 point,vec2 ink):p(point),tone(ink.x),kind(static_cast<unsigned char>(ink.y)){}
 void setSpriteCorner(vec2 uv){u=static_cast<unsigned char>(uv.x*tileSize+.5f);v=static_cast<unsigned char>(uv.y*tileSize+.5f);}
};
static_assert(sizeof(Vertex)==20,"Vertex uploads should remain packed");
using Mesh=std::vector<Vertex>;

// A conservative view test saves CPU assembly for distant effects and pieces.
struct ViewVolume {
 std::array<glm::vec4,6> planes;
 explicit ViewVolume(const mat4& projection){
  mat4 rows=glm::transpose(projection);
  for(int axis=0;axis<3;axis++)for(int side=0;side<2;side++){
   glm::vec4 plane=rows[3]+(side?rows[axis]:-rows[axis]);
   planes[axis*2+side]=plane/glm::length(vec3(plane));
  }
 }
 bool containsSphere(vec3 center,float radius)const{
  for(const auto& plane:planes)
   if(glm::dot(vec3(plane),center)+plane.w < -radius)return false;
  return true;
 }
};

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
struct CirclePoint {float x,y,shade;};
static const std::array<CirclePoint,49>& unitCircle(int segments){
 // Meshes use at most 48 sides. Each sector is shared by the caps, wall and shading.
 static const auto circles=[]{
  std::vector<std::array<CirclePoint,49>> data(49);
  for(int sides=3;sides<=48;sides++)for(int i=0;i<=sides;i++){
   float angle=i*2*Pi/sides;
   data[sides][i]={cosf(angle),sinf(angle),.68f+.32f*(.5f+.5f*cosf(angle+.7f))};
  }
  return data;
 }();
 return circles[segments];
}
void tube(Mesh&m,vec3 a,vec3 b,float ra,float rb,int n,float t,float k=0){
  if(glm::length(b-a)<.0001f)return;
  vec3 axis=glm::normalize(b-a),u=glm::normalize(glm::cross(axis,std::abs(axis.y)>.9f?vec3(1,0,0):vec3(0,1,0))),v=glm::cross(axis,u);
  const auto& circle=unitCircle(n);
  vec3 e=u*circle[0].x+v*circle[0].y;
  for(int i=0;i<n;i++){
    auto next=circle[i+1];vec3 f=u*next.x+v*next.y;
    quad(m,a+ra*e,a+ra*f,b+rb*f,b+rb*e,t*circle[i].shade,k);
    tri(m,a,a+ra*f,a+ra*e,t*.62f,k);tri(m,b,b+rb*e,b+rb*f,t,k);
    e=f;
  }
}
void ring(Mesh&m,vec3 p,float rad,float width,float start,float span,float t,float k){
  const auto& circle=unitCircle(38);
  const bool full=start==0&&span==2*Pi;
  auto point=[&](int i){
   if(full)return vec3(circle[i].x,0,circle[i].y);
   float angle=start+span*i/38;
   return vec3(cosf(angle),0,sinf(angle));
  };
  vec3 a=point(0);
  for(int i=1;i<=38;i++){
    vec3 b=point(i);
    quad(m,p+a*rad,p+b*rad,p+b*(rad+width),p+a*(rad+width),t,k);
    a=b;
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
static constexpr int weaponStyleCount=8;
static void appendPosedWeapon(Mesh& mesh,const Mesh& model,const mat4& pose){
 for(auto vertex:model){
  vertex.p=worldAt(pose,vertex.p);mesh.push_back(vertex);
 }
}

#include "weapon_finishes.hpp"
static Mesh makeHammerTool(int style){
    Mesh model;
    const mat4 tool(1);
    auto axial=[&](float x,float a,float b,float ra,float rb,float tone,float ink,int sides=14){
      limb(model,tool,{x,0,a},{x,0,b},ra,rb,tone,ink,sides);
    };
    limb(model,tool,{-.19f,0,0},{1.37f,0,0},.065f,.085f,.06f,8,10);
    for(int j=0;j<6;j++){
      float x=-.16f+.065f*j;
      limb(model,tool,{x,0,0},{x+.045f,0,0},.084f,.084f,.42f,8,10);
    }
    if(style>=5)finishes::hammerHead(model,style);
    else if(style==1){
      // A twin-post press drives a wide, stepped steel shoe.
      box(model,{1.27f,0,.24f},{.58f,.39f,.20f},.80f,8);
      for(float offset:{-.20f,.20f}){
       axial(1.27f+offset,-.39f,.29f,.081f,.081f,.56f,8,8);
       axial(1.27f+offset,-.41f,-.21f,.112f,.112f,.77f,8,8);
      }
      box(model,{1.38f,0,-.44f},{.54f,.43f,.15f},.28f,8);
      box(model,{1.38f,0,-.535f},{.64f,.50f,.075f},.88f,8);
      box(model,{1.38f,0,-.578f},{.48f,.33f,.018f},1,6);
      box(model,{1.23f,0,.38f},{.35f,.31f,.13f},.35f,8);
    }else if(style==4){
      // A twin-pivot yoke suspends an octagonal striking drum.
      axial(1.40f,-.58f,-.40f,.25f,.31f,1,6,8);
      axial(1.40f,-.40f,-.11f,.31f,.29f,.42f,8,8);
      axial(1.40f,-.11f,.09f,.29f,.14f,.72f,8,8);
      for(float y:{-.30f,.30f}){
       limb(model,tool,{1.0f,0,.02f},{1.25f,y,.27f},.069f,.064f,.58f,8,6);
       limb(model,tool,{1.25f,y,.27f},{1.53f,y,.13f},.064f,.061f,.75f,8,6);
       limb(model,tool,{1.53f,y,.13f},{1.50f,y,-.32f},.061f,.055f,.65f,8,6);
       tube(model,{1.50f,y*.89f,-.32f},{1.50f,y*1.14f,-.32f},.091f,.091f,8,1,7);
      }
      box(model,{1.41f,0,.285f},{.43f,.55f,.097f},.79f,8);
    }else if(style==3){
      // A low, rectangular rail weight hangs from a double-yoke handle.
      box(model,{1.27f,0,-.09f},{.48f,.44f,.56f},.33f,8);
      box(model,{1.42f,0,-.43f},{.63f,.50f,.14f},.85f,8);
      box(model,{1.42f,0,-.514f},{.48f,.39f,.026f},1,6);
      for(float y:{-.23f,.23f})box(model,{1.12f,y,.03f},{.63f,.079f,.36f},.62f,8);
    }else if(style==2){
      // The flared bell and its exposed ribs make the striking end readable at a glance.
      axial(1.38f,-.51f,-.19f,.32f,.14f,.72f,8,12);
      axial(1.38f,-.575f,-.51f,.31f,.32f,1,6,12);
      axial(1.38f,-.19f,.31f,.14f,.19f,.40f,8,10);
      axial(1.38f,.31f,.47f,.19f,.13f,.64f,8,8);
      axial(1.38f,.47f,.54f,.13f,.07f,.27f,8,8);
      for(int rib=0;rib<6;++rib){
       float angle=rib*2*Pi/6;
       vec3 radial(cosf(angle),sinf(angle),0);
       tube(model,vec3(1.38f,0,-.21f)+radial*.14f,vec3(1.38f,0,-.52f)+radial*.324f,.022f,.023f,5,1,7);
      }
    }else{
      axial(1.38f,-.42f,.34f,.20f,.22f,.34f,8);
      axial(1.38f,-.52f,-.42f,.28f,.22f,.29f,0);
      axial(1.38f,-.57f,-.52f,.28f,.28f,.83f,1);
      axial(1.38f,.34f,.49f,.12f,.10f,.27f,0);
      axial(1.38f,.49f,.56f,.17f,.17f,.8f,2);
      for(float z:{-.29f,-.18f,.18f})axial(1.38f,z,z+.034f,.215f,.215f,.2f,0);
    }
    for(int j=0;j<12;j++){
      auto hose=[](float u){return vec3(.24f+u*.92f,-.04f-.23f*sinf(Pi*u),.025f);};
      limb(model,tool,hose(j/12.f),hose((j+1)/12.f),.027f,.027f,.2f,0,5);
    }
    return model;
}
static void hammerTool(Mesh& mesh,const mat4& pose,int style){
 static const auto models=[]{
  std::array<Mesh,weaponStyleCount> all;
  for(int style=0;style<weaponStyleCount;++style)all[style]=makeHammerTool(style);
  return all;
 }();
 appendPosedWeapon(mesh,models[style],pose);
}
void drawHammer(Mesh&m,vec3 p,float t,int finish=0,bool trails=true){
    if(t<4.34f || t>=6.17f)return;
    const mat4 tool=hammerPose(p,t);
    if(trails&&t>=5.10f && t<5.279f){
      // Three tapering strokes follow actual recent positions of the striking face.
      std::array<mat4,8> smearPoses;
      for(int section=0;section<=7;section++){
        float fraction=section/7.f;
        smearPoses[section]=hammerPose(p,t-(1-fraction)*.107f);
      }
      for(int stroke=0;stroke<3;stroke++){
        float z=-.49f+.24f*stroke;
        auto ribbon=[&](int section,float side){
          float fraction=section/7.f;
          return worldAt(smearPoses[section],{1.38f+side*(.014f+.055f*fraction),.10f,z});
        };
        vec3 left=ribbon(0,-1),right=ribbon(0,1);
        for(int j=1;j<=7;j++){
          vec3 nextLeft=ribbon(j,-1),nextRight=ribbon(j,1);
          quad(m,left,nextLeft,nextRight,right,.05f,stroke==0?1:8);
          left=nextLeft;right=nextRight;
        }
      }
    }
    hammerTool(m,tool,finish);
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
layout(location=1) in float value;layout(location=2) in vec4 spriteInfo;flat out float unit;
#ifdef CARD_INSTANCES
layout(location=4) in vec4 cardPlacement;
uniform bool instancedCards;
#endif
uniform mat4 vp;
out vec2 uv;out vec3 pos;flat out int kind;flat out float cellId;flat out float level;flat out int surfaceCrack;
void main(){
  vec3 world=p;
#ifdef CARD_INSTANCES
  if(instancedCards){
    float c=cardPlacement.z,s=cardPlacement.w;
    world=vec3(c*p.x+s*p.z+cardPlacement.x,p.y+.69,c*p.z-s*p.x+cardPlacement.y);
  }
#endif
  gl_Position=vp*vec4(world,1.);
  int ink=int(spriteInfo.x);
  const vec4 scales=vec4(0.,.0165,.019,.0205);
  unit=scales[int(spriteInfo.w)];kind=ink;cellId=value;pos=world;
  const vec2 corners[6]=vec2[](vec2(0,1),vec2(1,1),vec2(1,0),vec2(0,1),vec2(1,0),vec2(0,0));
  surfaceCrack=ink<14?int(spriteInfo.w):0;
  uv=ink==79?spriteInfo.yz/128.:(ink&127)==63?spriteInfo.yz/64.:ink==62?spriteInfo.yz/vec2(112.,128.):ink==58?spriteInfo.yz/vec2(80.,248.):
      (ink==14||(ink>=16&&ink!=38)||surfaceCrack>0)?spriteInfo.yz/112.:corners[gl_VertexID%6];
  float tone;
  if (ink==8) tone=value;
  else if (ink==9) tone=value>.67?.5:0.;
  else if (ink==5 || ink==6 || ink==3 || ink==4) tone=1.;
  else if (ink==7 || ink==1) tone=0.;
  else if (ink==2) tone=value>.41?1.:.5;
  else tone=value<.34?0.:value<.54?.5:.95;
  level=2.*tone;
}
)";
enum Theme {ClassicTheme,Theme2011,StainedGlassTheme,FeltTheme,ThemeCount};
static int selectedTheme=ClassicTheme;
static void loadTheme(int theme){
 selectedTheme=theme>=0&&theme<ThemeCount?theme:ClassicTheme;
}
static constexpr char orderedInkShader[]=R"(float orderedThreshold(ivec2 cell){
  cell&=3;
  int both=cell.x^cell.y;
  int rank=((both&1)<<3)+((cell.y&1)<<2)+(both&2)+(cell.y>>1);
  return (float(rank)+.5)/16.;
}
)";
static const std::string frag=std::string(R"(#version 300 es
precision highp float;precision highp int;
uniform float inverseDitherCell;uniform sampler2D sprites;uniform sampler2D spritesOverhead;uniform sampler2D kwietekAtlas;uniform sampler2D whiteAtlas;uniform sampler2D danceAtlas;uniform sampler2D variationAtlas;uniform sampler2D fractureMask;in vec2 uv;in vec3 pos;flat in float cellId;flat in int kind;flat in float level;
out vec4 outColor;
uniform bool darkPalette;uniform vec3 themeEye;uniform vec3 accent;uniform vec3 eye;uniform mat4 vp;flat in float unit;flat in int surfaceCrack;
#ifdef DUNGEON_ONLY
uniform bool accessibleDungeon;
uniform highp sampler2D lightField;
uniform highp sampler2D paving;
uniform float invWorldSpan;
#endif
#define theme2011 (MATERIAL_THEME==1)
#define stained (MATERIAL_THEME==2)
#define craft (MATERIAL_THEME==3)
)")+orderedInkShader+R"(
float ditherThreshold(){
  // Pixel centers are half-integers. A reciprocal preserves cell boundaries.
  return orderedThreshold(ivec2(gl_FragCoord.xy*inverseDitherCell));
}
#ifndef OPAQUE_MAP
uniform highp sampler2D selfieSubjectDepth;
uniform int selfieDepthMode;
float subjectDepthAt(ivec2 pixel){
  ivec2 last=textureSize(selfieSubjectDepth,0)-1;
  return texelFetch(selfieSubjectDepth,clamp(pixel,ivec2(0),last),0).r;
}
void applySelfieDepth(float depth){
  if(selfieDepthMode==0)return;
  ivec2 pixel=ivec2(gl_FragCoord.xy);
  if(selfieDepthMode<0){
    // Composite only the nearest surfaces of the posed subjects over the dungeon.
    if(depth>subjectDepthAt(pixel)+.000001)discard;
    return;
  }
  float overlap=0.;
  // A weighted, screen-space neighborhood feathers the true subject silhouette.
  for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
    float behind=subjectDepthAt(pixel+ivec2(x,y)*selfieDepthMode);
    float weight=float((2-abs(x))*(2-abs(y)))/16.;
    if(behind<1.&&depth<behind-.00001)overlap+=weight;
  }
  float nearLens=smoothstep(.22,1.05,1./gl_FragCoord.w);
  float opacity=min(mix(1.,.25,overlap),mix(.0625,1.,nearLens));
  // Offset the opacity pattern so it does not punch out just one color of ink.
  if(orderedThreshold(pixel+ivec2(1,2))>opacity)discard;
}
#endif
vec3 paletteTone(float tone){
  return vec3(darkPalette?mix(.90,.075,tone):tone);
}
float inkBit(float shade){
  if(shade<.5/16.)return 0.;
  if(shade>=15.5/16.)return 1.;
  return step(ditherThreshold(),shade);
}
vec3 grayInk(float shade){return paletteTone(inkBit(shade));}
float fractured(float base,float mask,int damage){
  int mark=int(mask*255.+.5);
  if(mark==0||damage==0)return base;
  int level=mark>3?mark-3:mark;
  if(damage<level)return base;
  return mark>3?254./255.:1./255.;
}
#ifndef OPAQUE_MAP
// Undo the elevation used by generateChessAtlas. The small animated chessmen
// use the same camera angles, but their models are baked at a different scale.
vec3 chessRelief(vec2 xy,float depth,int tier){
 const float angles[6]=float[6](10.,30.,50.,74.,86.,5.);
 float a=radians(angles[tier]);
 return vec3(xy.x,cos(a)*xy.y+sin(a)*depth,cos(a)*depth-sin(a)*xy.y);
}
// Resolve the skin before theme-specific shading so every theme sees its pattern.
void rookFinish(int finish,vec3 local,inout float paint,inout bool dyed){
 float lateral=local.x,h=local.y,front=local.z;
 if(finish==31){
   paint=h>52.?.16:(h>17.?.86:.22);
   if(h>4.&&h<11.)dyed=fract((lateral+front*.64+h*.78)/8.)<.56;
 }else if(finish==32){
   paint=h>53.?.93:.14;
   if(h>22.&&h<39.){
     float stripe=abs(fract(h*.32)-.5);
     paint=stripe>.31?.91:.23;
     dyed=abs(lateral)<2.6&&stripe>.28;
   }
 }else if(finish==40){
   paint=h>57.?.12:h<15.?.20:.08;
   bool banner=abs(lateral)<17.&&h>15.&&h<56.-abs(lateral)*.32;
   if(banner){paint=.87;dyed=abs(lateral)<4.||abs(h-39.)<3.;}
   if(h>62.&&abs(fract(front/13.)-.5)<.10)dyed=true;
 }else if(finish==41){
   float shield=abs(lateral)+max(0.,35.-h)*.55;
   paint=h>60.?.95:h<14.?.67:shield<19.?.95:.33;
   if(h>24.&&h<58.&&abs(shield-19.)<2.)dyed=true;
   if(abs(lateral)<3.&&abs(h-46.)<12.)paint=.14;
 }else if(finish==42){
   float angleBand=fract((h+lateral*.55)/13.);
   paint=angleBand>.36?.94:.14;
   if(abs(lateral)<11.&&h>27.&&h<53.){paint=.10;dyed=abs(lateral)<4.||abs(h-40.)<3.;}
 }else if(finish==43){
   paint=h>60.?.28:h<18.?.88:.11;
   if(h>30.&&h<57.){
     float eyeR=length(vec2(lateral,(h-43.)*.86));
     paint=eyeR<12.?.94:.15;
     dyed=eyeR>5.&&eyeR<9.;
   }
   if(h>12.&&h<16.)dyed=true;
 }else{
   paint=h>59.?.90:(h<13.?.035:.32);
   if(h>66.||abs(h-10.)<1.8)dyed=true;
   if(h>20.&&h<49.&&abs(lateral)<1.9)paint=.96;
 }
}
vec3 letteringInk(int ink);
vec4 briefs(vec3 p){
 float x=abs(p.x),h=p.y;
 if(h<1.||h>21.)return vec4(0.);
 // Cut the leg openings into the flared foot. Keep the centre motif facing
 // the lens so it stays legible when the player turns or the camera switches.
 float hem=min(h-1.,length(vec2(min(x-19.,0.),h*.96))-14.);
 float edge=min(hem,21.-h);
 if(edge<0.)return vec4(0.);
 vec3 seam=letteringInk(7),trim=letteringInk(5);
 if(edge<1.2)return vec4(seam,1.);
 if(hem<2.8||h>17.4)return vec4(trim,1.);
 if(h>16.2)return vec4(seam,1.);
 // A small heart stitched into the front panel.
 vec2 q=vec2(x,(h-10.5+.24*(20.-p.z))*1.28);
 if(length(q-vec2(2.25,1.3))<2.45||(q.y<=1.3&&q.y>x*1.14-4.45))return vec4(trim,1.);
 vec3 cloth=stained?vec3(.69,.13,.20):letteringInk(6);
 float shadow=smoothstep(7.,18.,x)*.44;
 return vec4(ditherThreshold()<shadow?seam:cloth,1.);
}
#endif
bool eraHud(){return vp[2].w==0.&&vp[1].w==0.&&vp[3].w==1.;}
// The same light drives the room, furniture and the relief in every atlas.
// It follows the camera rig, so moving through a room moves the reflection.
uniform int materialFlags;
bool hasLight(int flag){return (materialFlags&flag)!=0;}
float material(float base,vec3 p,vec3 n,float grain,float gloss,bool piece){
 vec3 camera=piece?eye:themeEye;
 vec3 v=normalize(camera-p);
 vec3 l=normalize(camera+vec3(-2.8,.38,-4.9)-p);
 float b=base;
 if(hasLight(2)){
  float diffuse=max(0.,dot(n,l));
  b*=piece?.74+.38*diffuse:.88+.175*diffuse;
  if(piece)b+=.135*diffuse*(1.-base);
 }
 float rough=hasLight(4)?grain:.28;
 float alignment=max(dot(n,normalize(l+v)),0.);
 if(hasLight(4)){
  // Broad brushed reflection, still visible with direct highlights off.
  float sheen=max(0.,1.-(1.-alignment)*3.6);
  b+=gloss*(1.-rough)*(.19*sheen*sheen-.133*base);
 }
 if(hasLight(8)){
  float width=.009+.092*rough*rough;
  float spot=max(0.,1.-(1.-alignment)/width);
  b+=gloss*(.74*spot*spot/(1.+rough*2.)-.048*b);
 }
 return clamp(b,0.,1.);
}

#ifdef DUNGEON_ONLY
// Rare recessed stone inlays. Only the bottom of the recess moves relative
// to the rim. The opening clips it even at grazing camera angles.
float stoneInlay(vec2 grid,vec3 toEye){
 vec2 cell=floor(grid);
 if(mod(cell.x+3.*cell.y,13.)!=7.)return 0.;
 vec2 q=fract(grid)-.5;
 float rim=abs(q.x)+abs(q.y);
 if(rim>.255)return 0.;
 if(rim>.22)return .25;
 vec2 offset=toEye.xz/max(toEye.y,1.)*.066;
 vec2 inner=abs(q-clamp(offset,vec2(-.12),vec2(.12)));
 float d=inner.x+inner.y;
 if(d>.22)return .59;
 return d<.049?.43:d>.128&&d<.155?.36:.105;
}
float pavingTone(float b,vec2 grid,vec4 stone,bool shop){
 if(!hasLight(30))return b;
 if(hasLight(14)){
  vec2 slope=stone.gb*2.-1.;
  float wear=stone.a;
  if(shop){
   vec2 local=fract(grid)-.5;
   slope=sign(local)*smoothstep(vec2(.46),vec2(.50),abs(local))*.64;
   wear=mix(.22,.74,mod(floor(grid.x)+floor(grid.y),2.));
  }
  vec3 n=hasLight(2)?normalize(vec3(slope.x,1.,slope.y)):vec3(0.,1.,0.);
  b=material(min(b,1.),pos,n,wear,.68,false);
 }
 if(hasLight(16))b-=stoneInlay(grid,themeEye-pos);
 return b;
}
#endif

#ifndef OPAQUE_MAP
// Green stores depth in atlas pixels. Difference within one animation cell,
// ignoring empty texels and steep discontinuities along the silhouette.
float sampleDepth(sampler2D atlas,ivec2 pixel,float center,float range){
 vec2 data=texelFetch(atlas,pixel,0).rg;
 float delta=(data.g-center)*range;
 return data.r<.5/255.||abs(delta)>6.?0.:delta;
}
float pieceTone(float b,vec3 surface,sampler2D atlas,vec2 cell,ivec2 extent,float depth,float range){
 if(!hasLight(14)||b<=.012||eraHud())return b;
 vec3 v=normalize(eye-surface);
 vec3 right=vec3(vp[0].x,vp[1].x,vp[2].x);
 vec3 up=normalize(cross(v,right));
 right=cross(up,v);
 ivec2 origin=ivec2(cell)*extent;
 ivec2 local=clamp(ivec2(uv*vec2(extent)),ivec2(0),extent-1);
 ivec2 a=origin+max(local-2,ivec2(0)),c=origin+min(local+2,extent-1),p=origin+local;
 vec2 slope=vec2(
  sampleDepth(atlas,ivec2(a.x,p.y),depth,range)-sampleDepth(atlas,ivec2(c.x,p.y),depth,range),
  sampleDepth(atlas,ivec2(p.x,c.y),depth,range)-sampleDepth(atlas,ivec2(p.x,a.y),depth,range));
 vec3 n=normalize(v+.25*(right*slope.x+up*slope.y));
 bool polished=surface.y<.32||surface.y>1.02;
 return material(b,surface,n,polished?.19:.45,polished?1.:.63,true);
}
#endif

vec3 eraFog(vec3 color,vec3 p){
 float range=length(p-themeEye);
 return mix(color,vec3(.11,.16,.28),smoothstep(8.,22.,range)*.76);
}
vec3 eraWallRamp(float t){
 vec3 shadow=vec3(.10,.12,.25),mid=vec3(.26,.39,.61),light=vec3(.67,.84,.96);
 return t<.58?mix(shadow,mid,t/.58):mix(mid,light,(t-.58)/.42);
}
vec3 eraGlass(float y,int kind){
 vec3 top=kind==46?vec3(.97,1.,1.):kind==47?vec3(.40,.70,.94):vec3(.53,.95,1.);
 vec3 band=kind==46?vec3(.71,.86,.96):kind==47?vec3(.16,.36,.61):vec3(.15,.64,.84);
 vec3 shadow=kind==46?vec3(.47,.67,.85):kind==47?vec3(.038,.085,.20):vec3(.037,.24,.46);
 vec3 bottom=kind==46?vec3(.68,.85,.96):kind==47?vec3(.09,.24,.43):vec3(.09,.49,.70);
 if(y<.45)return mix(top,band,y/.45);
 float t=(y-.45)/.55;
 return t<.68?mix(shadow,band,t*.46):mix(mix(shadow,band,.313),bottom,(t-.68)/.32);
}
vec3 eraHall(vec3 p){
 if(kind==12){
  vec2 tile=p.xz*.78;
  vec2 center=abs(fract(tile)-.5);
  float edge=.5-max(center.x,center.y);
  float seam=1.-smoothstep(.007,.009+min(.045,max(fwidth(tile.x),fwidth(tile.y))*.75),edge);
  float range=length(p.xz-themeEye.xz*.33);
  float glow=1.-smoothstep(.5,11.,range);
  vec3 floor=mix(vec3(.12,.17,.31),vec3(.37,.57,.72),glow);
  float row=fract(tile.y);
  floor+=mix(vec3(-.028,-.033,-.055),vec3(.057,.086,.093),row);
  return eraFog(mix(floor,floor*.62,seam*.68),p);
 }
 bool alongX=mod(cellId,2.)>.5;
 float x=alongX?p.x:p.z,y=p.y;
 float panel=abs(fract(x*.25+.5)-.5);
 float glow=1.-smoothstep(.07,.55,panel);
 float height=clamp(y/3.65,0.,1.);
 vec3 wall=eraWallRamp(clamp(.12+.72*height+.14*glow,0.,1.));
 if(y<1.17){
  wall=mix(vec3(.065,.092,.22),vec3(.24,.62,.75),smoothstep(.06,1.17,y));
  wall*=.87+.13*glow;
 }
 if(abs(y-1.17)<.045)wall=mix(vec3(.16,.47,.68),vec3(.76,.97,1.),glow);
 if(y>3.32)wall=mix(wall,vec3(.12,.17,.29),smoothstep(3.32,3.55,y));
 if(abs(y-2.54)<.052&&panel<.061)wall=vec3(1.,.75,.39);
 return eraFog(wall,p);
}
vec3 eraTool(vec3 p){
 vec3 n=normalize(cross(dFdx(p),dFdy(p)));
 float sun=abs(dot(n,normalize(vec3(-.55,.91,.38))));
 if(kind==1||kind==4||kind==6)return vec3(.34,.80,1.)*(.72+.28*sun);
 if(kind==15||kind==7)return vec3(.08,.11,.21);
 float band=smoothstep(.15,1.5,p.y);
 float coat=clamp(.19*cellId+.45*sun+.34*band,0.,1.);
 vec3 steel=mix(vec3(.095,.12,.25),vec3(.67,.88,1.),coat);
 if(kind==2||kind==3)steel=mix(steel,mix(vec3(.27,.12,.074),vec3(.93,.68,.39),coat),.70);
 if(kind==5)steel=mix(steel,vec3(.84,.95,1.),.45);
 return eraFog(steel,p);
}
const vec3 leadInk=vec3(.025,.027,.059);
const vec3 jewel[5]=vec3[5](
 vec3(.91,.18,.37),vec3(.99,.53,.15),vec3(.31,.22,.79),
 vec3(.06,.68,.76),vec3(.23,.87,.61));
float facetEdge(float x){return abs(fract(x+.5)-.5);}
vec3 glassFacet(vec2 p,float offset){
 vec2 a=vec2(p.x+p.y,p.x-p.y)*1.62;
 vec2 id=floor(a+.5);
 int color=int(mod(id.x+2.*id.y+offset,5.));
 float seam=min(facetEdge(a.x),facetEdge(a.y));
 float streak=1.-smoothstep(.0,.125,abs(fract(a.x+.5)-.29));
 return mix(leadInk,jewel[color]*(.74+.26*fract(a.y+.5))+streak*.18,
            smoothstep(.032,.068,seam));
}
float windowShape(vec2 p){
 // Straight jambs, a semicircular head, and a flat sill.
 return min(p.y,min(1.-abs(p.x),1.-length(vec2(p.x,max(p.y-1.42,0.)))));
}
vec3 glassWindow(vec2 p,float offset){
 vec2 petal=p-vec2(0,1.58);
 float radius=length(petal);
 if(radius<.51){
  float sector=(atan(petal.y,petal.x)+3.141593)*.95493;
  float spoke=facetEdge(sector+.5)*radius;
  float line=min(min(abs(radius-.463),abs(radius-.137)),spoke);
  vec3 petals=jewel[int(mod(floor(sector),5.))];
  if(radius<.115)petals=vec3(1.,.84,.46);
  return mix(leadInk,petals*1.25,smoothstep(.023,.038,line));
 }
 vec3 glass=glassFacet(p,offset);
 return mix(leadInk,glass,smoothstep(.032,.061,abs(p.x)));
}
vec3 stainedHall(vec3 p){
 if(kind==12){
  vec2 tile=p.xz*.78;
  float seam=min(facetEdge(tile.x),facetEdge(tile.y));
  float radius=length(p.xz-themeEye.xz*.32);
  vec3 stone=mix(vec3(.047,.054,.106),vec3(.20,.20,.33),1.-smoothstep(1.,11.,radius));
  stone*=mix(.67,1.,smoothstep(.014,.042,seam));
  vec2 projected=vec2(fract((p.x+.48*p.z)/4.+.5)-.5,fract((p.z+.64)/8.));
  vec2 q=vec2(projected.x*5.45,projected.y*5.80);
  float mask=windowShape(q);
  if(mask>0.){
   vec3 tint=glassWindow(q,1.);
   stone+=tint*(.62-.09*q.y)*smoothstep(0.,.09,mask);
  }
  return mix(stone,vec3(.057,.053,.11),smoothstep(8.,23.,radius)*.63);
 }
 float x=mod(cellId,2.)>.5?p.x:p.z,y=p.y;
 float arch=fract(x*.25+.5)-.5;
 vec2 q=vec2(arch*5.2,(y-.50)*.9);
 float aperture=windowShape(q);
 float buttress=1.-smoothstep(.007,.048,.5-abs(arch));
 float mortar=1.-smoothstep(.018,.037,facetEdge(y*1.65));
 vec3 stone=mix(vec3(.115,.111,.228),vec3(.27,.25,.40),smoothstep(.2,2.4,y));
 stone*=1.-buttress*.38-mortar*.13;
 stone+=vec3(.21,.12,.17)*(1.-smoothstep(0.,.43,abs(aperture)));
 if(aperture>0.){
  float trim=1.-smoothstep(.049,.091,abs(aperture-.062));
  vec3 glass=glassWindow(q,mod(floor(x*.25+.5),5.))*1.13;
  return mix(glass,vec3(.72,.58,.40),trim);
 }
 if(abs(y-.42)<.033||abs(y-3.35)<.033)stone+=vec3(.13,.092,.10);
 return stone;
}
vec3 stainedTool(vec3 p){
 vec3 n=normalize(cross(dFdx(p),dFdy(p)));
 float sun=.30+.70*abs(dot(n,normalize(vec3(-.6,.9,.42))));
 if(kind==1||kind==4||kind==6)return vec3(1.,.68,.22)*sun;
 if(kind==7||kind==15)return leadInk;
 if(kind==2||kind==3||kind==5){
  vec2 q=vec2(p.x+p.z,p.y)*2.1;
  return mix(vec3(.12,.07,.07),glassFacet(q,kind==3?1.:3.)*1.28,sun);
 }
 return mix(vec3(.085,.075,.14),vec3(.44,.45,.57),sun*(.24+.52*cellId));
}
vec3 stainedPiece(vec2 uv,bool cracked,float tone,bool dyed,bool player,int actor){
 if(cracked)return dyed?vec3(1.,.87,.59):leadInk;
 if(tone<.021)return leadInk;
 if(dyed)return player?vec3(1.,.82,.33):vec3(.98,.48,.54);
 vec2 p=uv*vec2(3.55,4.85)+vec2(.16,.10);
 vec2 a=vec2(p.x+p.y,p.x-p.y);
 float seam=min(facetEdge(a.x),facetEdge(a.y));
 float pane=mod(floor(a.x+.5)+floor(a.y+.5)*2.,3.);
 int slot=player?1:actor==0?3:actor==1?0:actor==2?2:4;
 vec3 tint=jewel[slot];
 vec3 glint=player?vec3(1.,.82,.28):jewel[(slot+1)%5];
 vec3 glass=mix(tint,glint,pane*.29)*(.50+.49*tone);
 glass+=vec3(.19,.16,.12)*(1.-smoothstep(.07,.28,abs(uv.x-.34)))*(.4+.6*tone);
 return mix(leadInk,glass,smoothstep(.026,.068,seam));
}
const vec3 threadInk=vec3(.20,.15,.13);
const vec3 cream=vec3(.98,.89,.73);
float paperHash(vec2 p){
 vec3 v=fract(vec3(p.xyx)*.1031);
 v+=dot(v,v.yzx+33.33);
 return fract((v.x+v.y)*v.z);
}
float fabricGrain(vec2 p){
 vec2 cell=p*32.;
 float grain=(paperHash(floor(cell))-.5)*.084;
 vec2 fiber=vec2(p.x*3.+p.y*24.,p.y*2.+p.x*72.);
 float fleck=step(.78,paperHash(floor(fiber)))*(1.-smoothstep(.16,.42,abs(fract(fiber.y)-.5)));
 return grain+fleck*.10;
}
float runningStitch(float distance,float along){
 float dash=1.-smoothstep(.28,.39,abs(fract(along*8.)-.5));
 return dash*(1.-smoothstep(.012,.024,abs(distance)));
}
float kraftGrain(vec2 p){
 float fleck=paperHash(floor(p*46.))-.5;
 float pulp=paperHash(floor(p*vec2(12.,35.)))-.5;
 return fleck*.061+pulp*.033;
}
float cardboardFlute(float along){
 return smoothstep(.16,.88,.5+.5*cos(along*59.));
}
float packingTape(vec2 p,vec2 size){
 vec2 edge=abs(p)-size;
 return 1.-smoothstep(-.008,.012,max(edge.x,edge.y));
}
vec3 cartonEdge(vec3 board,float flute){
 return mix(board*.43,board*1.12,flute);
}
float upArrows(vec2 pos){
 vec2 p=vec2(abs(pos.x)-.20,pos.y);
 float stem=max(abs(p.x)-.045,max(p.y-.21,-p.y-.14));
 // The triangular heads point towards the top edge of the board.
 float head=max(abs(p.x)*1.13+p.y*.85-.0,max(p.y+.06,-p.y-.30));
 float frame=abs(max(abs(pos.x)-.54,abs(pos.y)-.49));
 return max(1.-smoothstep(.006,.021,min(stem,head)),1.-smoothstep(.014,.028,frame))*
        (1.-smoothstep(.014,.06,max(abs(pos.x)-.54,abs(pos.y)-.49)));
}
vec3 craftFloor(vec3 p){
 vec2 tile=p.xz*vec2(.45,.60);
 vec2 id=floor(tile);
 vec2 u=fract(tile)-.5;
 vec2 edge=.5-abs(u);
 float cut=min(edge.x,edge.y);
 float side=edge.x<edge.y?tile.y:tile.x;
 float facing=mod(id.x+id.y,2.);
 float grain=kraftGrain(p.xz);
 float warmth=.06*paperHash(id);
 float light=1.-smoothstep(1.,11.,length(p.xz-themeEye.xz*.4));
 vec3 board=mix(vec3(.63,.424,.255),vec3(.785,.594,.385),light)+warmth+grain;
 board+=facing*vec3(.042,.023,.009);
 float folded=.5-u.x;
 float flap=1.-smoothstep(.005,.017,abs(u.y*.89+.03*u.x));
 board=mix(board,board*.79,flap*folded*.57);
 vec3 cutEdge=cartonEdge(board,cardboardFlute(side*1.66));
 board=mix(cutEdge,board,smoothstep(.017,.041,cut));
 board=mix(board,vec3(.255,.127,.066),1.-smoothstep(.003,.012,cut));
 // The tape bridges the central fold and wraps over the short edges.
 vec2 tape=vec2(u.x-.12*(1.-2.*facing),u.y+.10*u.x);
 float taped=max(packingTape(tape,vec2(.083,.32)),packingTape(vec2(u.x,u.y+.47),vec2(.19,.035)));
 vec3 adhesive=mix(board*.95,vec3(.93,.73,.405),.54+.19*smoothstep(-.081,.081,tape.x));
 board=mix(board,adhesive,taped*.88);
 float stamp=upArrows((u-vec2(-.268,.13))*vec2(4.5,4.0));
 return mix(board,vec3(.38,.245,.144),.73*stamp*facing);
}
vec3 craftWall(vec3 p){
 float x=mod(cellId,2.)>.5?p.x:p.z,y=p.y;
 float u=fract(x*.25+.5)-.5;
 float panel=abs(u),grain=kraftGrain(vec2(x,y));
 bool banner=mod(floor(x*.25+.5),2.)<.5;
 vec3 board=mix(vec3(.55,.35,.19),vec3(.82,.61,.364),smoothstep(.17,2.52,y));
 board+=grain+.043*paperHash(vec2(floor(x*.25+.5),0.));
 // Dark scores and compressed edges mark where the carton was folded.
 float fold=min(abs(y-1.11),abs(y-2.86));
 board*=mix(.76,1.,smoothstep(.010,.060,fold));
 float lip=min(min(abs(y-.27),abs(y-3.24)),(.5-panel)*3.2);
 if(lip<.074||y<.255||y>3.32){
  float axis=(.5-panel)*3.2<lip+.0002?y:x;
  board=cartonEdge(board,cardboardFlute(axis));
 }
 if(abs(y-.31)<.023||abs(y-3.25)<.024)board=vec3(.83,.63,.36)+grain;
 // Short pieces of semi-transparent packing tape join the vertical panels.
 vec2 tape=vec2((panel-.48)*4.,y-1.63);
 tape.y+=tape.x*.62;
 float wrapped=packingTape(tape,vec2(.108,.29));
 board=mix(board,mix(board,vec3(.96,.75,.43),.57),wrapped);
 float labelArea=packingTape(vec2((u+.22)*4.,y-.78),vec2(.31,.24));
 float mark=upArrows(vec2((u+.22)*7.4,(.78-y)*2.34));
 vec3 label=mix(vec3(.83,.69,.45),vec3(.385,.22,.12),mark*.88)+grain*.7;
 board=mix(board,label,labelArea*.78);
 // A sparse felt emblem survives among the paper labels.
 float v=2.88-y;
 float wing=.18-abs(u-.10),hem=.93-v-abs(u-.10)*1.9;
 if(banner&&v>0.&&wing>0.&&hem>0.){
  float edge=min(min(v,wing),hem);
  float stitch=runningStitch(edge-.019,wing<hem?v:u*4.);
  vec3 cloth=vec3(.46,.29,.34)+fabricGrain(vec2(x,y))*.79;
  vec2 emblem=vec2((u-.10)*4.,v-.35);
  float diamond=abs(emblem.x)+abs(emblem.y);
  float border=1.-smoothstep(.012,.024,abs(diamond-.19));
  cloth=mix(cloth,cream,max(stitch*.8,border*.79));
  return mix(cloth,threadInk,(1.-smoothstep(.001,.012,edge))*.49);
 }
 return board;
}
vec3 craftWeapon(vec3 p){
 vec3 n=normalize(cross(dFdx(p),dFdy(p)));
 float sun=abs(dot(n,normalize(vec3(-.72,.88,.38))));
 if(kind==1||kind==4||kind==6)return vec3(.73,.28,.16)*(.77+.23*sun);
 if(kind==7||kind==15)return vec3(.34,.20,.11);
 if(kind==10)return vec3(.87,.64,.40);
 float light=.18+.49*sun+.21*cellId;
 vec3 board=mix(vec3(.52,.315,.162),vec3(.96,.74,.43),light);
 float strip=p.x+p.z*.61+p.y*.23;
 if(kind==2||kind==3||kind==5||abs(n.y)<.38)board=cartonEdge(board,cardboardFlute(strip));
 else if(fract(strip*1.94)<.21)board=mix(board,vec3(.92,.72,.44),.47);
 return board+kraftGrain(vec2(p.x+p.z,p.y));
}
vec3 craftPiece(vec2 p,bool cracked,float tone,bool dyed,bool player,int actor){
 vec3 paint=player?vec3(.88,.365,.202):actor==0?vec3(.22,.49,.56):
  actor==1?vec3(.51,.32,.47):actor==2?vec3(.79,.70,.46):vec3(.60,.33,.31);
 if(cracked)return dyed?vec3(.99,.78,.45):threadInk;
 vec3 board=vec3(.815,.563,.309);
 vec3 color=mix(threadInk,paint,.48+.47*tone);
 // Rolled strips of layered card show through the paint at the base and collar.
 float base=1.-smoothstep(.029,.044,abs(p.y-.82));
 float shoulder=1.-smoothstep(.015,.024,abs(p.y-.608));
 float exposed=max(base,shoulder*.81);
 float ridges=cardboardFlute(p.x*3.1+.05*sin(p.y*11.));
 color=mix(color,cartonEdge(board,ridges),exposed);
 if(dyed)color=board*.98;
 if(tone<.024)color=mix(threadInk,board,.29);
 float seam=1.-smoothstep(.006,.016,abs(p.x-.54+.034*sin(p.y*7.)));
 color=mix(color,color*.69,seam*.39);
 if(player){
  float tape=packingTape(vec2(p.x-.48,p.y-.69+(p.x-.48)*.35),vec2(.159,.033));
  color=mix(color,vec3(.93,.72,.435),tape*.71);
 }
 return color+kraftGrain(p*3.4);
}
vec3 letteringInk(int ink){
  if(craft)return ink==5?vec3(.98,.89,.73):ink==7?vec3(.20,.15,.13):vec3(.77,.32,.23);
  if(stained)return ink==5?vec3(.99,.94,.80):ink==7?vec3(.075,.052,.11):vec3(1.,.66,.25);
  if(theme2011)return ink==5?vec3(.91,.96,1.):ink==7?vec3(.064,.102,.164):vec3(.26,.69,.94);
  return ink==6?accent:paletteTone(ink==5?1.:0.);
}
void paintScene(){
#ifndef OPAQUE_MAP
  gl_FragDepth=gl_FragCoord.z;
#endif
  if(kind>=101&&kind<=104){
   outColor=vec4(kind==101?vec3(1.):kind==102?vec3(.02,.18,.55):kind==103?vec3(.83,.04,.16):vec3(1.,.81,.06),1.);return;
  }
#ifdef DUNGEON_ONLY
  if(kind==12){
    // The counter can load directly from a save without a dungeon light bake.
    // Its floor has a fixed pair of pendant lamps and a smaller tile grid.
    bool shop=cellId<0.;
    float light=shop?.82:texture(lightField,pos.xz*invWorldSpan+.5).r;
    vec2 grid=shop?pos.xz*.78+vec2(.5,.32):pos.xz/1.35+.5;
    vec4 stone=shop?vec4(1.):texture(paving,grid*.5);
    if(craft||stained||theme2011){
      vec3 finish=craft?craftFloor(pos):stained?stainedHall(pos):eraHall(pos);
      float factor=pavingTone(.84,grid,stone,shop);
      outColor=vec4(finish*(.48+.65*light)*(factor/.84),1.);return;
    }
    float value;
    if(shop){
      vec2 uv=grid;
      vec2 tile=abs(fract(uv)-.5);
      float inset=.5-max(tile.x,tile.y);
      float lamp=length(vec2(abs(pos.x+.665)-1.735,pos.z+1.14));
      float checker=mod(floor(uv.x)+floor(uv.y),2.);
      value=.96-.08*checker-.19*smoothstep(.5,4.6,lamp);
      if(inset<.007)value=.44;
      else if(inset<.027)value-=.14;
    }else value=light*stone.r*1.285;
    value=pavingTone(value,grid,stone,shop);
    if(accessibleDungeon){
      float bit=inkBit(value*.62);
      outColor=vec4(vec3(darkPalette?mix(.30,.18,bit):mix(.47,.68,bit)),1.);return;
    }
    outColor=vec4(grayInk(value),1.);return;
  }
  if(kind==65){
    vec2 grid=abs(fract(pos.xz/2.70+.25)-.5);
    float edge=max(grid.x,grid.y);
    float tone=edge>.47?.18:edge>.42?.64:edge>.39?.29:.40;
    vec3 ceiling=grayInk(tone);
    if(theme2011)ceiling=eraWallRamp(tone*.84);
    if(craft)ceiling=mix(vec3(.25,.14,.08),vec3(.90,.73,.47),tone)+kraftGrain(pos.xz);
    if(stained)ceiling=mix(leadInk,vec3(.21,.24,.41),tone);
    outColor=vec4(ceiling,1.);return;
  }
  if(kind==64||kind==66){
    if(kind==66){
      // Match the dark backing without a discard in the opaque dungeon pass. Keep
      // the mullions and tracery, which are separate solids in front.
      vec2 q=(uv-vec2(.45,.44))*vec2(2.*cellId,2.51);
      vec2 wedge=vec2(dot(q,vec2(.68,-.73)),dot(q,vec2(.73,.68)));
      float l=max(abs(q.x),abs(q.y)*.86);
      float r=max(abs(wedge.x),abs(wedge.y));
      float tooth=abs(fract((q.x+.7*q.y)*4.)-.5);
      float edge=min(l,r*1.12)+.28*tooth+.096*sin(q.y*13.);
      float cleft=min(min(abs(q.x),abs(q.y)),min(abs(wedge.x),abs(wedge.y)));
      if(edge<.61||(cleft<.012&&l<.98)){
        outColor=vec4((craft||stained||theme2011)?letteringInk(7):grayInk(.15),1.);return;
      }
      if(edge<.66||cleft<.03&&l<.92){
        outColor=vec4(grayInk(edge<.625?.05:.58),1.);return;
      }
    }
    vec3 pane=paletteTone(1.);
    if(stained)pane=glassWindow(vec2((uv.x*2.-1.)*cellId,uv.y*2.51),2.);
    if(theme2011)pane=mix(vec3(.92,.99,1.),vec3(.23,.66,.97),uv.y);
    if(craft)pane=vec3(1.,.92,.76)+kraftGrain(uv*2.);
    outColor=vec4(pane,1.);return;
  }
  if(kind!=11&&(craft||stained||theme2011)){
    float tone=level*.5;
    float height=smoothstep(.04,3.65,pos.y);
    vec3 finish;
    if(stained){
      finish=mix(leadInk,vec3(.41,.44,.67),tone*tone)*(.68+.5*height);
      if(kind==6)finish=vec3(1.,.65,.21);
    }else if(craft){
      vec2 paper=vec2(pos.x+pos.z,pos.y+.13*pos.z);
      finish=mix(vec3(.20,.117,.086),vec3(.97,.79,.53),tone);
      if(kind==6)finish=vec3(.8,.26,.16);
      finish+=kraftGrain(paper)+.036*cardboardFlute(paper.x);
    }else{
      float rim=1.-smoothstep(.0,.06,abs(pos.y-.98));
      finish=eraWallRamp(clamp(.75*tone+.21*height+.22*rim,0.,1.));
      if(kind==6)finish=vec3(.27,.85,1.);
      finish=eraFog(finish,pos);
    }
    outColor=vec4(finish,1.);return;
  }
#endif
  if(craft&&(kind==11||kind==12)){outColor=vec4(kind==12?craftFloor(pos):craftWall(pos),1.);return;}
  if(stained&&(kind==11||kind==12)){outColor=vec4(stainedHall(pos),1.);return;}
  if(theme2011&&(kind==11||kind==12)){outColor=vec4(eraHall(pos),1.);return;}
  if(kind==57&&eraHud()){
   vec2 p=uv*vec2(3.2,1.8);
   float trim=abs(uv.y-.60);
   float stamp=upArrows(vec2((uv.x-.29)*4.0,(uv.y-.31)*3.6));
   float tape=packingTape(vec2((uv.x-.67)*2.,uv.y-.42+(uv.x-.67)*.31),vec2(.15,.43));
   vec3 tint=uv.y<.60?vec3(.83,.61,.34):vec3(.64,.42,.23);
   tint=mix(tint,vec3(.47,.28,.14),stamp*.83);
   tint=mix(tint,cartonEdge(tint,cardboardFlute(p.x)),1.-smoothstep(.027,.043,trim));
   tint=mix(tint,vec3(.94,.75,.44),tape*.65);
   outColor=vec4(tint+kraftGrain(p),1.);return;
  }
  if(kind>=46&&kind<=51&&eraHud()){
   if(kind==51){
    vec2 p=vec2((uv.x-.5)*7.5,(1.-uv.y)*2.65-.12);
    float edge=windowShape(p);
    vec3 pane=edge>0.?glassWindow(p,2.):vec3(.12,.11,.24);
    outColor=vec4(pane,1.);return;
   }
   if(kind==49){
    float paper=step(.24,uv.y);
    float dots=step(ditherThreshold(),smoothstep(.68,1.,uv.y)*.45);
    outColor=vec4(vec3(paper*(1.-dots)),1.);return;
   }
   if(kind==50){
    vec3 wall=eraWallRamp(clamp(1.05-uv.y+.1*(1.-abs(uv.x*2.-1.)),0.,1.));
    vec3 floor=mix(vec3(.50,.75,.86),vec3(.13,.21,.38),smoothstep(.61,1.,uv.y));
    outColor=vec4(uv.y<.59?wall:uv.y<.62?vec3(.54,.91,.99):floor,1.);return;
   }
   float rim=(uv.y<.055||uv.x<.012||uv.x>.988)?.10:uv.y>.93?-.055:0.;
   vec3 panel=eraGlass(uv.y,kind);
   if(craft){
    panel=kind==46?cream:kind==47?vec3(.24,.175,.157):vec3(.75,.31,.225);
    panel+=kraftGrain(uv*1.6)*.52;
   }
   if(stained){
    panel=kind==46?mix(vec3(1.,.96,.81),vec3(.77,.65,.49),uv.y):
          kind==47?mix(vec3(.20,.16,.31),vec3(.059,.047,.108),uv.y):
                   mix(vec3(1.,.70,.31),vec3(.66,.34,.11),uv.y);
   }
   outColor=vec4(max(vec3(.02),panel+rim),1.);
   return;
  }
#ifndef DUNGEON_ONLY
  if(kind==71){
    // Leave most pixels clear so checks, drops and blast paint show through.
    float crest=sin(pos.x*4.+pos.z*1.6+cellId);
    float chop=sin(pos.x*8.-pos.z*4.-cellId*.69);
    float band=fract(pos.z*3.2+crest*.17+chop*.064+cellId*.075);
    float density=.18+.06*chop+pos.y*.62;
    if(band<.14&&chop>-.38)density=.79;
    else if(band<.25&&chop>-.48){outColor=vec4(letteringInk(5),1.);return;}
    if(ditherThreshold()>density)discard;
    outColor=vec4(letteringInk(7),1.);return;
  }
  if(kind==70){
    float shade=smoothstep(.22,.91,length(uv*2.-1.))*cellId;
    if(ditherThreshold()>shade)discard;
    outColor=vec4(vec3(.015),1.);return;
  }
  if(kind==69){
    if(ditherThreshold()>cellId)discard;
    outColor=vec4(letteringInk(7),1.);return;
  }
  if(kind==67||kind==68){
    vec2 p=uv*2.-1.;
    float density=kind==67?cellId*(1.-smoothstep(.59,1.,abs(p.x)))*(1.-.6*uv.y)
                          :cellId*(1.-smoothstep(.23,1.,dot(p,p)));
    if(ditherThreshold()>density)discard;
    outColor=vec4(letteringInk(kind==68&&p.y<-.42?7:5),1.);return;
  }
  if(kind>=59&&kind<=61){
    if(kind==59&&ditherThreshold()>cellId)discard;
    vec3 iceInk=kind==60?vec3(.11,.20,.27):kind==61?vec3(.64,.89,.95):vec3(.44,.67,.76);
    outColor=vec4(iceInk,1.);return;
  }
  if(stained&&kind>=52&&kind<=56){outColor=vec4(jewel[kind-52]*(.77+.23*cellId),1.);return;}
  if(kind==34){outColor=vec4(0.,0.,0.,1.);return;}
  if(kind==38){
    vec2 p=uv*2.-1.;
    float edge=min(length(p*vec2(1.,1.15)),length((p-vec2(.36,-.21))*1.56));
    float opacity=cellId*(1.-smoothstep(.48,.97,edge));
    if(opacity<.012)discard;
    float smoke=mix(darkPalette?.28:.30,darkPalette?.60:.68,uv.y);
    outColor=vec4(vec3(smoke),opacity);return;
  }
  if(kind==39){
    if(ditherThreshold()>cellId)discard;
    outColor=vec4(accent,1.);return;
  }
  if(kind>=24&&kind<30){
    const vec3 lights[6]=vec3[6](vec3(.95,.19,.34),vec3(1.,.51,.22),vec3(1.,.84,.30),
      vec3(.33,.86,.54),vec3(.28,.65,.95),vec3(.74,.37,.93));
    if(cellId<ditherThreshold())discard;
    outColor=vec4(lights[kind-24],1.);return;
  }
#ifndef OPAQUE_MAP
  if(kind>=64&&kind<=66){
    outColor=vec4(letteringInk(kind-59),1.);return;
  }
  // Bit 7 is the opt-in briefs overlay on chess atlases.
  int finish=kind&127;
  bool dressed=(kind&128)!=0;
  if(kind==79){
    int flags=int(cellId);
    vec2 cell=vec2(flags&15,15);
    vec2 texel=texture(variationAtlas,(cell+clamp(uv,.001,.999))/16.).rg;
    int ink=int(texel.r*255.+.5);
    if(ink==0)discard;
    vec3 surface=pos;
    if(unit>0.)surface+=normalize(eye-pos)*((texel.g*255.-116.)/48.);
    vec4 projected=vp*vec4(surface,1.);
    gl_FragDepth=.5+.5*projected.z/projected.w-.00006;
    applySelfieDepth(gl_FragDepth);
    // Aurelia's flat sprite stores RGB555 in the visitor slot. The high
    // bit is reserved for authored colour. Other visitors use indices 1-31.
    if(ink>=128){
      int rgb=((ink-128)<<8)|int(texel.g*255.+.5);
      outColor=vec4(vec3((rgb>>10)&31,(rgb>>5)&31,rgb&31)/31.,1.);
      return;
    }
    if((flags&32)!=0){
      if(ink>1&&ditherThreshold()>.14)discard;
      outColor=vec4(accent,1);return;
    }
    if((flags&16)!=0){outColor=vec4(ink==1?paletteTone(0.):accent,1);return;}
    // One ink for seams, one for speculars, one for the user's accent.
    // Remaining groups are the films' skin, denim, cap, terry, pearl,
    // polished steel and sardine back. Keep those values in classic mode.
    const vec4 ramps[8]=vec4[8](
      vec4(0.,0.,1.,1.),vec4(.27,.58,.84,.99),vec4(.04,.18,.36,.53),
      vec4(.01,.055,.14,.26),vec4(.31,.60,.83,.99),vec4(.51,.76,.93,1.),
      vec4(.10,.43,.81,.99),vec4(.03,.13,.27,.39));
    if((flags>>6)>0&&ink>3){
      float crack=fractured(.5,texture(fractureMask,uv*1.35).r,flags>>6);
      if(crack!=.5){outColor=vec4(crack>.5?accent:paletteTone(0.),1);return;}
    }
    int group=ink/4;
    float tone=ramps[group][ink&3];
    if(unit>0.&&ink>3)tone=pieceTone(tone,surface,variationAtlas,cell,ivec2(128),texel.g,217.);
    if(theme2011||stained||craft){
      const vec3 dye[8]=vec3[8](
       vec3(1.),vec3(1.,.58,.29),vec3(.31,.56,.82),vec3(.35,.34,.41),
       vec3(.81,.97,.18),vec3(.85,.90,1.),vec3(.76,.87,.96),vec3(.14,.37,.60));
      vec3 paint=mix(vec3(.061,.039,.096),dye[group],clamp(tone*1.1+.08,0.,1.));
      if(ink==1)paint=vec3(.043,.029,.054);
      if(ink==3)paint=vec3(1.,.57,.14);
      if(stained&&ink>3)paint*=.84+.16*inkBit(tone);
      if(craft&&ink>3)paint*=.90+.10*inkBit(.5);
      outColor=vec4(theme2011&&unit>0.?eraFog(paint,surface):paint,1.);
    }else outColor=vec4(ink==3?accent:grayInk(tone),1.);
    return;
  }
  if(finish==63){
    float index=mod(cellId,1024.);
    vec2 cell=vec2(mod(index,32.),floor(index/32.));
    vec3 texel=texture(variationAtlas,(cell+clamp(uv,.001,.999))/vec2(32.,32.)).rgb;
    if(texel.r<.5/255.)discard;
    float depth=unit>0.?(texel.g*72.-28.)*(.028/.85):0.;
    vec3 surface=pos+normalize(eye-pos)*depth;
    vec4 projected=vp*vec4(surface,1.);
    gl_FragDepth=.5+.5*projected.z/projected.w-.00006;
    applySelfieDepth(gl_FragDepth);
    int actor=int(index)/288,damage=int(cellId)>>10;
    float tone=texel.r;
    bool dyed=tone>253.5/255.&&tone<254.5/255.;
    if(actor<3){
      // Use the chess-piece fissure mask across the shorter animated bodies.
      if(damage>0){
        vec2 seam=vec2(.5+(uv.x-.5)*.57,(uv.y-.18)*1.51);
        float mark=texture(fractureMask,seam).r;
        int stage=int(mark*255.+.5);
        if(stage>0&&damage>=(stage>3?stage-3:stage)){
          outColor=vec4(stage>3?accent:paletteTone(0.),1.);return;
        }
      }
      if(!dyed&&tone>.03&&tone<.97){
        float highlight=1.-smoothstep(.20,.65,uv.y);
        tone=clamp(.05+.92*tone+.10*highlight,0.,.95);
      }
    }
    if(unit>0.&&!dyed)tone=pieceTone(tone,surface,variationAtlas,cell,ivec2(64),texel.g,72.);
    if(dressed&&texel.r>.012){
      int row=(int(index)/8)%3;
      vec2 xy=vec2(uv.x*64.-32.,42.-uv.y*64.);
      vec4 cloth=briefs(chessRelief(xy,texel.g*72.-28.,row==0?0:row+1)/.425);
      if(cloth.a>0.){outColor=cloth;return;}
    }
    int style=actor==0?3:actor==1?2:actor==2?1:0;
    if(stained){outColor=vec4(stainedPiece(uv,false,tone,dyed,false,style),1.);return;}
    if(craft){outColor=vec4(craftPiece(uv,false,tone,dyed,false,style),1.);return;}
    if(theme2011){
      vec3 shadow=vec3(.11,.055,.09);
      vec3 body=actor==0?vec3(.68,.27,.39):actor==1?vec3(.37,.40,.65):
                actor==2?vec3(.67,.37,.15):vec3(.52,.61,.67);
      float highlight=1.-smoothstep(.10,.52,abs(uv.x-.44));
      vec3 enamel=mix(shadow,body,clamp(.05+.60*tone+.21*highlight,0.,1.));
      if(dyed)enamel=vec3(.89,.43,.23);
      outColor=vec4(eraFog(enamel,surface),1.);return;
    }
    outColor=vec4(dyed?accent:grayInk(tone),1.);
    return;
  }
  if(kind==45||kind==58||kind==62){
    float index=mod(cellId,512.);
    vec2 tile=vec2(mod(index,16.),floor(index/16.))+clamp(uv,.001,.999);
    bool white=kind==58;
    vec3 texel=kind==62?texture(danceAtlas,(vec2(mod(index,8.),floor(index/8.))+clamp(uv,.001,.999))/vec2(8,12)).rgb:
      white?texture(whiteAtlas,tile/vec2(16,5)).rgb:texture(kwietekAtlas,tile/vec2(16,20)).rgb;
    if(texel.r<.5/255.)discard;
    float tone=kind!=45?texel.r:fractured(texel.r,texel.b,int(cellId)>>9);
    float depth=kind==62?(texel.g*128.-32.)*.019:
      white?(texel.g*240.-16.)*.0082:(texel.g*128.-32.)*.034;
    vec3 surface=pos+normalize(eye-pos)*depth;
    vec4 projected=vp*vec4(surface,1.);
    gl_FragDepth=.5+.5*projected.z/projected.w-.00006;
    applySelfieDepth(gl_FragDepth);
    bool dyed=tone>253.5/255.&&tone<254.5/255.;
    if(!dyed){
     if(kind==62)tone=pieceTone(tone,surface,danceAtlas,vec2(mod(index,8.),floor(index/8.)),ivec2(112,128),texel.g,128.);
     else if(white)tone=pieceTone(tone,surface,whiteAtlas,floor(tile),ivec2(80,248),texel.g,240.);
     else tone=pieceTone(tone,surface,kwietekAtlas,floor(tile),ivec2(112),texel.g,128.);
    }
    // Keep Black's suit dark on inverted paper. The one-pixel silhouette
    // remains light there so the coat separates from unlit walls.
    if(white&&darkPalette&&!dyed&&texel.r>1.5/255.&&texel.r<253.5/255.)tone=1.-tone;
    outColor=vec4(dyed?accent:grayInk(tone),1);
    return;
  }
  if(kind==14||kind>=16){
    float sprite=mod(cellId,1024.);
    bool cover=sprite>=640.;
    bool overhead=sprite>=512.&&!cover;
    float index=overhead?sprite-512.:cover?sprite-128.:sprite;
    float columns=overhead?16.:18.;
    vec2 tile=vec2(mod(index,columns),floor(index/columns));
    vec2 pixel=tile+clamp(uv,.001,.999);
    vec4 texel=overhead?texture(spritesOverhead,pixel/vec2(16,8)):texture(sprites,pixel/vec2(18,34));
    if(texel.r<.5/255.)discard;
    float tone=fractured(texel.r,texel.b,int(cellId)>>10);
    bool dyed=tone>253.5/255.&&tone<254.5/255.;
    vec3 surface=pos+normalize(eye-pos)*(texel.g*128.-32.)*unit;
    vec4 projected=vp*vec4(surface,1.);
    gl_FragDepth=.5+.5*projected.z/projected.w-.00006;
    applySelfieDepth(gl_FragDepth);
    // Paint the fabric only on intact surfaces. Keep silhouettes, edges
    // and cracks visible, and share the skin's local coordinates.
    bool patterned=(finish>=31&&finish<=33)||(finish>=40&&finish<=43);
    bool cracked=abs(tone-texel.r)>.01;
    bool intact=abs(tone-texel.r)<.002&&tone>.011;
    if((dressed||patterned)&&intact){
      vec2 xy=vec2(uv.x*112.-56.,(cover?96.:83.)-uv.y*112.);
      vec3 local=chessRelief(xy,texel.g*128.-32.,cover?5:overhead?4:(int(sprite)/16)&3);
      if(dressed){
       vec4 cloth=briefs(local);
       if(cloth.a>0.){outColor=cloth;return;}
      }
      if(patterned)rookFinish(finish,local,tone,dyed);
    }
    if((theme2011||stained||craft)&&finish!=20&&finish!=21){
     if(unit>0.&&!dyed&&!cracked){
      tone=overhead?pieceTone(tone,surface,spritesOverhead,tile,ivec2(112),texel.g,128.):
                    pieceTone(tone,surface,sprites,tile,ivec2(112),texel.g,128.);
     }
     int actor=int(index)/(overhead?16:64);
     if(cover){
      actor=int(sprite-640.)/16;
      actor=actor==4?5:actor==5?7:actor;
     }
     if(actor==6)actor=2;
     bool player=finish==22||patterned;
     if(stained){outColor=vec4(stainedPiece(uv,cracked,tone,dyed,player,actor),1.);return;}
     if(craft){outColor=vec4(craftPiece(uv,cracked,tone,dyed,player,actor),1.);return;}
     vec3 shadow=player?vec3(.11,.063,.029):vec3(.115,.043,.073);
     vec3 body=player?vec3(.84,.59,.20):actor==1?vec3(.48,.27,.39):actor==2?vec3(.53,.19,.29):vec3(.63,.24,.20);
     if(finish>=35&&finish<=37){shadow=vec3(.21,.11,.08);body=vec3(.82,.66,.48);}
     float stripe=abs(uv.x-.36);
     float lobe=1.-smoothstep(.04,.44,stripe);
     float height=1.-smoothstep(.17,.95,uv.y);
     float coat=clamp(.08+.27*tone+.39*lobe+.23*height,0.,1.);
     vec3 enamel=mix(shadow,body,coat);
     enamel+=lobe*lobe*height*(player?vec3(.63,.48,.23):vec3(.47,.34,.43));
     if(tone<.018)enamel=mix(enamel,shadow,.65);
     if(dyed)enamel=player?vec3(.30,.75,.91):vec3(.91,.40,.27);
     // Menu coordinates are in screen units, not dungeon distances.
     outColor=vec4(eraHud()?enamel:eraFog(enamel,surface),1.);return;
    }
    if(finish==21){outColor=vec4(tone<.14?paletteTone(0.):accent,1);return;}
    if(finish==20){
      if(tone>.12&&!dyed&&ditherThreshold()>.14)discard;
      outColor=vec4(accent,1);return;
    }
    float rookInk=tone<.02?.78:tone<.36?.32:tone<.88?.19:.035;
    float paint=finish==22?rookInk:tone;
    if(finish>=35&&finish<=37&&tone>.03){
      float pigment=floor(tone*255.+.5);
      bool rump=pigment==124.,ruff=pigment==247.,fur=pigment==255.||pigment==178.;
      if(finish==35){if(rump){dyed=true;paint=.99;}else if(fur)paint=pigment==255.?.99:.86;}
      if(finish==36){if(fur)paint=pigment==255.?.28:.12;else if(rump)paint=.66;else if(ruff)paint=.93;}
      if(finish==37){
        if(rump||ruff){dyed=true;paint=.98;}
        else if(fur)paint=pigment==255.?.86:.64;
        else if(pigment==165.)paint=.21;
      }
    }
    // Resolve skin masks from the original palette indices, then relight.
    if(unit>0.&&!dyed){
     paint=overhead?pieceTone(paint,surface,spritesOverhead,tile,ivec2(112),texel.g,128.):
                  pieceTone(paint,surface,sprites,tile,ivec2(112),texel.g,128.);
    }
    outColor=vec4(dyed?accent:grayInk(paint),1);return;
  }
  applySelfieDepth(gl_FragCoord.z);
#endif
  if(craft&&!eraHud()&&(kind<9||kind==10||kind==15)){
   outColor=vec4(craftWeapon(pos),1.);return;
  }
  if((theme2011||stained)&&!eraHud()&&(kind<9||kind==10||kind==15)){
   outColor=vec4(stained?stainedTool(pos):eraTool(pos),1.);return;
  }
  if((craft||stained||theme2011)&&eraHud()&&kind==15){
   outColor=vec4(mix(letteringInk(7),letteringInk(5),inkBit(cellId*.5)),1.);return;
  }
  if((craft||stained||theme2011)&&eraHud()&&(kind==5||kind==7||kind==6||kind==1||kind==4)){
   outColor=vec4(letteringInk(kind==5||kind==7?kind:6),1.);return;
  }
  if(surfaceCrack>0){
    float tone=fractured(0.,texture(fractureMask,uv).r,surfaceCrack);
    if(tone>0.){outColor=vec4(tone>.5?accent:paletteTone(0.),1.);return;}
  }
  if(kind==1||kind==4||kind==6){outColor=vec4(accent,1);return;}
  if(kind==5){outColor=vec4(paletteTone(1.),1.);return;}
  if(kind==7){outColor=vec4(paletteTone(0.),1.);return;}
#else
  if(kind==6){outColor=vec4(accent,1);return;}
#endif
  float shade=level;
  if(kind==11){
    bool horizontal=mod(cellId,2.)>.5;
    float along=horizontal?pos.x:pos.z;
    float plane=horizontal?pos.z:pos.x;
    float segment=floor(along*.25+.5);
    float local=(fract(along*.25+.5)-.5)*4.;
    float seam=abs(local),y=pos.y;
    float edge=min(y,4.2-y);
    shade=edge<.029 || seam>1.972 ? 0.:mix(1.30,2.,smoothstep(.0,.54,edge));
    if(cellId>=2.){
      // Sill height, base tone, rail width, and repeating vertical battens.
      const vec4 trim[10]=vec4[10](
        vec4(1.16,1.72,.040,1.),vec4(.77,1.83,.031,3.),
        vec4(.63,1.33,.115,0.),vec4(.56,1.58,.075,2.),
        vec4(.94,1.82,.044,4.),vec4(.48,1.69,.060,0.),
        vec4(.88,1.74,.026,2.),vec4(1.39,1.49,.033,2.),
        vec4(.70,1.79,.026,4.),vec4(1.06,1.38,.080,1.));
      vec4 wall=trim[int(cellId)/2-1];
      if(y<wall.x)shade=min(shade,wall.y);
      if(abs(y-wall.x)<wall.z)shade=min(shade,.61);
      if(y>wall.x+.115&&y<wall.x+.138)shade=min(shade,1.16);
      if(y<wall.x-.06&&y>.20&&wall.w>0.&&abs(fract(along*.25*wall.w+.5)-.5)<.013)
        shade=min(shade,1.26);
    }else{
    if(y>.16&&y<.245)shade=min(shade,1.34);
    if(y>3.64&&y<3.86)shade=min(shade,1.58);
    if(y>3.65&&y<3.85&&abs(abs(local)-1.77)<.041)shade=.60;
    // Rotate service details by segment and wall plane without storing trim meshes.
    float fitting=mod(segment+floor(plane*.74+.5)*3.,8.);
    if(fitting<1.){
      vec2 hatch=abs(vec2(local,y-1.10))-vec2(.52,1.06);
      float outline=max(hatch.x,hatch.y);
      if(abs(outline)<.026)shade=.36;
      if(outline<0. && hatch.x>-.078)shade=1.48;
      if(abs(local-.29)<.057&&abs(y-1.12)<.126)shade=.42;
    }else if(fitting<2.){
      vec2 vent=abs(vec2(local,y-2.95))-vec2(.68,.30);
      if(abs(max(vent.x,vent.y))<.035)shade=.50;
      if(vent.x<-.09&&vent.y<-.045&&abs(fract(y*16.)-.5)<.22)shade=.67;
    }else if(fitting<3.){
      float track=abs(abs(local)-.42);
      if(y>.3&&y<3.42&&track<.048)shade=min(shade,1.24);
      if(abs(y-1.25)<.065&&abs(local)<.58)shade=.68;
      if(abs(y-2.97)<.065&&abs(local)<.58)shade=.68;
    }
    }
  }
  if(kind==12){
    vec2 tile=abs(fract(pos.xz*.5+.5)-.5);
    shade=min(tile.x,tile.y)<.0035 ? 1.48 : 2.;
  }
#ifndef DUNGEON_ONLY
  if(kind==13)shade=1.94;
  if(kind==15)shade=cellId;
  if(kind==10){if(ditherThreshold()>cellId)discard;shade=0.;}
#endif
#ifdef DUNGEON_ONLY
  if(accessibleDungeon){
    if(kind==11||kind==8){
      float bit=inkBit(shade*.5);
      float wall=shade<=0.?(darkPalette?.90:0.):darkPalette?mix(.28,.11,bit):mix(.68,.91,bit);
      outColor=vec4(vec3(wall),1.);return;
    }
  }
#endif
  if((kind==8||kind==11)&&hasLight(14)&&!eraHud()){
    vec3 n=normalize(cross(dFdx(pos),dFdy(pos)));
    if(shade>.035)shade=2.*material(shade*.5,pos,n,kind==11?.81:.39,kind==11?.23:.58,false);
  }
  outColor=vec4(grayInk(shade*.5),1.);
}

#ifdef OPAQUE_MAP
uniform highp sampler2D mintArrival;
uniform vec3 mintWave; // uv origin in world units and current travel in metres
uniform float inverseMintSpan;
void applyMintEcho(){
 if(mintWave.z<=0.||eraHud())return;
 vec2 delta=pos.xz-mintWave.xy;
#ifndef DUNGEON_ONLY
 // Only the two die beds and press in the moving geometry pass.
 if(max(abs(delta.x),abs(delta.y))>1.45||pos.y>1.04)return;
#endif
 float arrival=textureLod(mintArrival,delta*inverseMintSpan+.5,0.).r*(255./32.);
 float age=mintWave.z-arrival-max(pos.y,0.)*.96;
 if(age<0.||age>1.48)return;
 float fade=1.-smoothstep(4.3,7.18,mintWave.z);
 float band=1.-smoothstep(.06,.77,age);
 float wake=1.-smoothstep(.02,.15,abs(age-1.10));
 float opacity=(band*.89+wake*.36)*fade;
 if(ditherThreshold()<opacity)
  outColor.rgb=age<.073?paletteTone(0.):accent;
}
#endif
void main(){
 paintScene();
#ifdef OPAQUE_MAP
 applyMintEcho();
#endif
}
)";
static vec3 spriteRight(1,0,0);
static int pieceElevation(float degrees){
 return degrees>=80.f?tiers:std::clamp(int(std::round((degrees-10)/20)),0,tiers-1);
}
struct PieceView {vec3 right,up;float azimuth;int tier;};
static PieceView pieceView(vec3 focus,vec3 eye){
 const vec3 ray=glm::normalize(eye-focus);
 const vec3 right=glm::normalize(spriteRight-ray*glm::dot(ray,spriteRight));
 const vec3 up=glm::normalize(glm::cross(ray,right));
 const float elevation=glm::degrees(asinf(std::clamp(ray.y,-1.f,1.f)));
 const int tier=pieceElevation(elevation);
 return {right,up,tier==tiers?atan2f(-right.z,right.x):atan2f(ray.x,ray.z),tier};
}
static int atlasAngle(float azimuth,float heading){
 return (int(std::round((azimuth-heading)*views/(2*Pi)))+4*views)%views;
}
static void drawAtlasCell(Mesh& mesh,vec3 p,vec3 right,vec3 up,float scale,SpriteBounds bounds,
                          int tile,int ink,PieceSize size=PieceSize::Flat,const AtlasLayout& layout={}){
 const vec3 anchor=p+right*(float(bounds.left)-layout.anchorX)*scale+
                    up*(layout.anchorY-float(bounds.bottom))*scale;
 const vec3 across=right*(float(bounds.right)-bounds.left)*scale;
 const vec3 upExtent=up*(float(bounds.bottom)-bounds.top)*scale;
 quad(mesh,anchor,anchor+across,anchor+across+upExtent,anchor+upExtent,tile,ink);
 const std::pair<uint8_t,uint8_t> corners[]={{bounds.left,bounds.bottom},{bounds.right,bounds.bottom},
  {bounds.right,bounds.top},{bounds.left,bounds.bottom},{bounds.right,bounds.top},{bounds.left,bounds.top}};
 for(int j=0;j<6;++j){
  auto& v=mesh[mesh.size()-6+j];
  v.u=corners[j].first;v.v=corners[j].second;
  v.variant=static_cast<unsigned char>(size);
 }
}
#include "visitor_art.hpp"
void piece(Mesh&m,vec3 p,vec3 eye,float heading,int type,PieceSize size,float tilt,int state=14,int fracture=0,float squash=0,float scale=1,int pose=0){
 const auto facing=pieceView(p+vec3(0,.8f,0),eye);
 const int view=atlasAngle(facing.azimuth,heading),tier=facing.tier;
 const int tile=tier==tiers?overheadBase+type*views+view:(type*tiers+tier)*views+view;
 const vec3 right=(facing.right*cosf(tilt)-facing.up*sinf(tilt))*(1.f+squash);
 const vec3 up=(facing.up*cosf(tilt)+facing.right*sinf(tilt))*(1.f-squash);
 if(type==visitor::fish||type==visitor::mister){
  const int angle=pose?(int(std::round((facing.azimuth-heading)*4.f/Pi))+32)%8:view;
  const int id=visitor::sheet(type,angle,tier,pose);
  visitor::draw(m,p,right,up,id,scale*visitor::pitch,size,state,fracture);
  return;
 }
 drawAtlasCell(m,p,right,up,scale*pieceScales[int(size)],spriteBounds[tile],tile+chessSpriteStride*fracture,state,size);
}
void contact(Mesh&m,vec3 p,float radius){
 const auto& circle=unitCircle(20);
 auto point=[&](int i){return p+vec3(circle[i].x*radius,0,circle[i].y*radius*.76f);};
 vec3 a=point(0);
 for(int i=1;i<=20;i++){
  vec3 b=point(i);tri(m,p,a,b,1.18,15);a=b;
 }
}
#include "angles.hpp"
