#pragma once
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif !defined(__ANDROID__)
#include <SDL2/SDL.h>
#endif
namespace blackSun {
// Aurelia is a directional visitor, drawn through the game's own depth,
// outline and halftone pass. Units are the native atlas pixels of her pose.
static AtlasMesh reliaPose(int expression){
 VariationModel v;
 constexpr int jet=1,ivory=2,dye=3,silk=13,glaze=22;
 const bool hush=expression>=6;
 expression%=6;
 const bool blink=expression==5;
 const float nod=expression==2?-.7f:0;
 auto ball=[&](vec3 p,vec3 r,int c){v.form(p,r,c);};
 auto taper=[&](vec3 p,vec3 q,float a,float b,int c){v.shell(p,q,a,b,c);};
 auto curl=[&](vec3 a,vec3 b,vec3 c,vec3 d,float r0,float r1,int ink){
  vec3 past=a;float radius=r0;
  for(int i=1;i<=9;++i){
   const float t=i/9.f,s=1-t;
   vec3 p=a*s*s*s+b*3.f*s*s*t+c*3.f*s*t*t+d*t*t*t;
   const float next=r0*s+r1*t;
   taper(past,p,radius,next,ink);
   if(i<9)ball(p,vec3(next),ink);
   past=p;radius=next;
  }
 };
 // A planted heel and a turned-out toe. The weight falls on the near leg.
 for(float side:{-1.f,1.f}){
  vec3 hip(side*4,42,0),knee(side*4-1,24,1),ankle(side*5-2,6,side*2);
  taper(hip,knee,4.2f,2.4f,jet);
  taper(knee,ankle,2.6f,1.9f,jet);
  ball(knee,vec3(2.6f),jet);
  ball(ankle+vec3(side,.5f,1),{3,2,4},ivory);
  ball(ankle+vec3(side*1.6f,-2.9f,2.8f),{4,2.8f,6},dye);
  taper(ankle+vec3(0,-2,-1),ankle+vec3(0,-5,-1),2,1.45f,jet);
  taper(ankle,ankle+vec3(0,2,0),2.6f,2.3f,dye);
  ball(ankle+vec3(side*2,-2.2f,7),{1.8f,.9f,1},ivory);
 }
 ball({0,43,0},{9,7,5.9f},dye);
 taper({0,41,0},{-.7f,53,0},8,5.8f,dye);
 taper({-.7f,52,0},{0,66,0},6,9,jet);
 ball({0,65,0},{10,5,7},jet);
 taper({0,51,0},{0,54,0},6.6f,6.4f,silk);
 taper({0,66,0},{0,77,0},4.3f,3.8f,jet);
 ball({0,64,6.9f},{2.1f,2.1f,.8f},ivory);
 ball({0,64,7.7f},{1.4f,1.4f,.55f},dye);
 for(float s:{-1.f,1.f}){
  vec3 shoulder(s*8,65,0),elbow(s*11,53,-1.7f),wrist(s*13,40,4+s);
  if(s<0){
   elbow={-12,54,10};
   wrist=hush?vec3(-7,71,20):vec3(-4,51,9);
  }else{
   elbow={14,54,-3};
   wrist={8,49,-6};
  }
  ball(shoulder,{3.6f,4.1f,4},jet);
  taper(shoulder,elbow,3.4f,2.3f,jet);
  taper(elbow,wrist,2.35f,4.5f,jet);
  ball(wrist,vec3(4.4f),silk);
  if(hush&&s<0){
   // Folded fingers and a visible thumb at her lower lip.
   ball(wrist+vec3(1,3,1),{3.9f,3.8f,3.7f},dye);
   for(int f=0;f<3;++f){
    vec3 knuckle=wrist+vec3(f*2.35f-1,5.7f-.37f*f,3.4f);
    taper(knuckle,knuckle-vec3(.35f,3,0),1.1f,1.f,dye);
    ball(knuckle,vec3(1.05f),dye);
   }
   ball(wrist+vec3(4,3,2),{1.6f,2,1.6f},dye);
   continue;
  }
  vec3 hand=wrist+vec3(s<0?3.f:0,s<0?0.f:-3.f,2);
  ball(hand,{2.9f,3.2f,2.3f},dye);
  ball(hand+vec3(-s*2,1,1),{1.45f,1.9f,1.4f},dye);
 }
 const auto headStart=v.mesh.points.size();
 // Swept forelock, two corkscrews and a pearl face.
 ball({0,89,-3},{21.6f,22.9f,19.5f},dye);
 ball({0,87,1.6f},{18,17.4f,17.8f},ivory);
 for(float s:{-1.f,1.f}){
  // Swept ivory points with the same split planes as Bunt Black's horns.
  vec3 root(s*15,98,-2),tip(s*20,115,-4);
  for(int j=0;j<7;++j){
   auto point=[&](float t,int i){
    auto q=unitCircle(12)[i];
    return glm::mix(root,tip,t)+vec3(s*2.8f*sinf(t*Pi),0,0)+
      vec3(q.x,0,q.y)*(5.6f*powf(1-t,.69f)+.03f);
   };
   for(int i=0;i<12;++i){
    const auto a=uint16_t(v.mesh.points.size());
    const float t=j/7.f,u=(j+1)/7.f;
    v.mesh.points.insert(v.mesh.points.end(),{point(t,i),point(t,i+1),point(u,i+1),point(u,i)});
    int pigment=i<2||i>8?jet:ivory;
    v.face(a,a+1,a+2,pigment);v.face(a+2,a+3,a,pigment);
   }
  }
  ball({s*15.8f,83,-4},{7,15,12},dye);
  curl({s*16,94,5},{s*27,81,4},{s*10,66,8},{s*20,65,10},4.8f,3.2f,dye);
  curl({s*20,65,10},{s*27,64,10},{s*25,74,7},{s*21,70,7},3.3f,1.2f,dye);
  curl({s*17,91,9},{s*16,80,11},{s*11,77,14},{s*15,80,14},2.9f,.62f,dye);
  const float eye=s*7.7f;
  if(!blink){
   ball({eye,86,16.3f},{5.45f,5.75f,3.9f},jet);
   ball({eye-1.45f,86.1f,20.18f},{.88f,1.05f,.91f},ivory);
   taper({eye+s*3,87,18},{eye+s*6.7f,89,16},1.45f,.37f,jet);
   taper({eye+s*3.4f,85,18},{eye+s*6.1f,85,16},.96f,.32f,jet);
  }else curl({eye-4,86,17},{eye-2,84,20},{eye+3,84,19},{eye+5,87,16},.97f,.95f,jet);
  curl({eye-4,95,16},{eye-1,97,16},{eye+1,97,16},{eye+4,95,15},.65f,.91f,jet);
  ball({s*11,80,13.3f},{2.5f,1.2f,1.2f},glaze);
 }
 // Build the fringe as one scalloped shell. Its asymmetric lower edge
 // cuts precisely across both eyes. The dark edge is a continuous return.
 auto fringe=[](float angle,float v){
  const float x=sinf(angle),z=cosf(angle);
  const float bottom=87.5f+2.55f*x+3.1f*x*x;
  const float a=acosf((bottom-91.f)/21.f)*v;
  return vec3(21.3f*x*sinf(a),91.f+21.f*cosf(a),22.5f*z*sinf(a)+1.4f);
 };
 for(int i=0;i<44;++i){
  const float a=(i-22)*.067f,b=a+.067f;
  for(int k=0;k<13;++k){
   float t=k/13.f,u=(k+1)/13.f;
   auto first=uint16_t(v.mesh.points.size());
   v.mesh.points.insert(v.mesh.points.end(),{fringe(a,t),fringe(b,t),fringe(b,u),fringe(a,u)});
   const int tone=(k==6&&i>16&&i<21)||(k==7&&i>19&&i<24)?ivory:dye;
   v.face(first,first+1,first+2,tone);v.face(first,first+2,first+3,tone);
  }
  taper(fringe(a,1),fringe(b,1),.43f,.43f,jet);
 }
 curl({-13,102,18},{-19,104,14},{-21,92,8},{-22,82,6},4,2,dye);
 curl({-13,102,18},{-5,106,23},{-2,96,26},{-10,95,24},3.8f,2.1f,dye);
 curl({-10,95,24},{-15,95,25},{-11,102,24},{-8,99,23},2.1f,.75f,dye);
 taper({-11,94,25},{-7,95,26},.7f,.75f,ivory);
 // Discrete ink shapes survive at native dungeon resolution. No cycling
 // when the rook speaks or during punctuation.
 const float width=expression==3?1.95f:expression==1?3.9f:3.1f;
 const float drop=expression==2?2.45f:expression==3?1.95f:expression==1?1.15f:.62f;
 ball({0,77.9f,16.74f},{width,drop,1.04f},jet);
 if(expression==2)ball({0,76.8f,17.39f},{1.7f,.7f,.58f},dye);
 if(expression!=3&&expression!=4)taper({-width+1,78,17},{-width-.6f,79,16},.88f,.5f,jet);
 for(size_t i=headStart;i<v.mesh.points.size();++i){
  auto& p=v.mesh.points[i];
  p.y+=nod-.09f*p.x-(hush?1.f:0.f);
  p=vec3(.978f*p.x-.21f*p.z,p.y,.21f*p.x+.978f*p.z);
 }
 return std::move(v.mesh);
}
static int mouthFrame(){
 const float local=std::fmod(age+page*1.71f,3.94f);
 if(!accessibilityMode&&local>1.41f&&local<1.53f)return 5;
 if(reply()||filled||storyLaunch||accessibilityMode)return 0;
 auto line=words();
 if(age>speakFor(line))return 0;
 if(page==0)return age<.19f?1:age<.34f?2:age<.5f?4:3;
 // Sample a syllable ahead of the visible vowel, holding through consonants.
 const auto end=shown(line);
 for(size_t i=end;i>0&&i+3>=end;--i){
  switch(line[i-1]){
   case 'O':case 'U':return 3;
   case 'A':return 2;
   case 'E':case 'I':case 'Y':return 1;
   case 'B':case 'M':case 'P':case 'F':case 'V':return 4;
   case '.':case '?':case ',':case ' ':return 0;
  }
 }
 return 0;
}
static void actor(const CounterRoomCamera& camera,vec3 foot){
 // Reuse a cold slot in the ordinary visitor sheet. Negative keys cannot
 // collide with the film actors or the empty sentinel (-1).
 constexpr AtlasLayout layout{128,128,64,117,2,58,127.5f,4.3f};
 ensureVariationTexture();
 const bool hush=reply()||((page==3||page==7||page==12)&&age>speakFor(words())+.04f);
 const int pose=mouthFrame()+(hush?6:0),key=-2-pose;
 int slot=0;
 for(int i=0;i<visitor::slots;++i){
  if(visitor::loaded[i]==key){slot=i;break;}
  if(visitor::seen[i]<visitor::seen[slot])slot=i;
 }
 if(visitor::loaded[slot]!=key){
  const auto model=reliaPose(pose);
  constexpr std::array<unsigned char,tileSize*tileSize> intact{};
  SpriteBounds bounds{};
  const auto pixels=generateChessAtlas(intact,false,&model,&bounds,layout,0);
  glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
  glTexSubImage2D(GL_TEXTURE_2D,0,slot*128,visitor::atlasExtent-128,128,128,GL_RG,GL_UNSIGNED_BYTE,pixels.data());
  glActiveTexture(GL_TEXTURE0);visitor::loaded[slot]=key;
 }
 visitor::seen[slot]=++visitor::stamp;
 Mesh model;
 drawAtlasCell(model,foot,camera.right,camera.up,.0185f,{0,0,128,128},slot,visitor::ink,PieceSize::Flat,layout);
 glUseProgram(prog);
 glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(camera.vp));
 glUniform3fv(uEye,1,glm::value_ptr(camera.eye));
 drawMesh(4,model);
}
static void encounter(const CounterRoomCamera& camera,vec3 rookFoot,vec3 aureliaFoot,float){
 actor(camera,aureliaFoot);
 const bool rook=reply();
 const auto text=words();
 const size_t typed=shown(text);
 std::vector<std::string> rows;
 float measure=0;
 // Wrap the complete phrase first to keep its sign and line breaks still.
 for(size_t pos=0;pos<text.size();){
  size_t end=text.size();
  while(labelWidth(text.substr(pos,end-pos).c_str(),counterQuoteScale)>counterQuoteLineWidth){
   const auto split=text.rfind(' ',end-1);
   if(split==std::string::npos||split<=pos)break;
   end=split;
  }
  measure=std::max(measure,labelWidth(text.substr(pos,end-pos).c_str(),counterQuoteScale));
  rows.push_back(text.substr(pos,typed>pos?std::min(end,typed)-pos:0));
  pos=end+1;
 }
 const float w=18+measure,h=8.f+9.f*rows.size();
 const vec3 anchor=(rook?rookFoot:aureliaFoot)+vec3(0,rook?1.77f:2.38f,0);
 const auto clip=camera.vp*glm::vec4(anchor,1);
 const float unit=2*clip.w/(uh*glm::length(vec3(camera.vp[0][1],camera.vp[1][1],camera.vp[2][1])));
 const float scale=std::min(.0205f,unit*(uw-16)/w);
 const float x=uw*(.5f+.5f*clip.x/clip.w);
 const float y=uh*(.5f-.5f*clip.y/clip.w);
 const float left=std::clamp(x-.5f*w*scale/unit,7.f,uw-7.f-w*scale/unit);
 const float rise=std::min(h*scale,(y-6.f)*unit);
 const CounterBillboard sign{camera,anchor+camera.up*rise+camera.right*((left-x)*unit),scale};
 worldQuote(camera,sign,anchor,w,h,rows);
 useFlatInk(glm::ortho(0.f,uw,uh,0.f));
}
#include "black_sun_hall.hpp"
static void paint(){passagePaint();}
} // namespace blackSun
