#pragma once
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif !defined(__ANDROID__)
#include <SDL2/SDL.h>
#endif
namespace blackSun {
// Each cell is an authored pose. The source cutouts share their exact
// registration. The feet stay planted even on the two questioning tilts.
#include "relia_frames.hpp"
enum Pose {
 ChinRight, Listen, Say, ChinLeft, ChinAside, Aside, Flat, Wry, Smile,
 Order, SayAside, Look, Tilt, DoubleTake
};
static_assert(std::size(reliaFrames)==DoubleTake+1);
static Pose expression(){
 const auto text=words();
 const auto n=shown(text);
 const bool done=filled||storyLaunch||n==text.size();
 // Hold phrases, not vowels. Leave the mouth at rest through ellipses
 // and stay on the listener's drawing when the other speaker has the floor.
 const bool quiet=accessibilityMode||done;
 switch(page){
  case 0:return quiet?Smile:age<.14f?Look:Say;
  case 1:return quiet?Smile:n<16?Say:n<20?Smile:n<36?Say:Smile;
  case 2:return accessibilityMode?ChinLeft:age<.32f?Smile:age<1.6f?ChinLeft:age<2.1f?ChinRight:ChinLeft;
  case 3:return quiet||n>=9?Tilt:Say;
  case 4:return quiet?ChinLeft:n<13?Say:n<18?Smile:n<40?SayAside:n<46?Aside:n<78?Say:Smile;
  case 5:return quiet?Listen:n<3?Say:n<7?Look:n<20?Say:n<27?Listen:Say;
  case 6:return accessibilityMode?Tilt:age<.23f?Look:age<.48f?Tilt:age<2.4f?DoubleTake:Tilt;
  case 7:return quiet?Listen:n<7?ChinAside:n<20?SayAside:n<23?Aside:Say;
  case 8:return quiet?Look:n<13?Say:n<17?Listen:Say;
  case 9:return quiet?Smile:n<18?Say:n<22?Smile:n<41?Say:Smile;
  case 10:return accessibilityMode?ChinLeft:age<.48f?Smile:age<1.64f?ChinLeft:ChinRight;
  case 11:return quiet||n>65?Wry:n<19?Say:n<23?Smile:n<49?Say:n<54?Listen:Order;
  default:return quiet?Flat:n<12?Order:n<15?Flat:Order;
 }
}
static void actor(const CounterRoomCamera& camera,vec3 foot){
 constexpr AtlasLayout layout{128,128,64,121,2};
 ensureVariationTexture();
 const int pose=expression(),key=-2-pose;
 int slot=0;
 for(int i=0;i<visitor::slots;i++){
  if(visitor::loaded[i]==key){slot=i;break;}
  if(visitor::seen[i]<visitor::seen[slot])slot=i;
 }
 if(visitor::loaded[slot]!=key){
  std::array<uint8_t,128*128*2> texels{};
  // A pair stores a run length and an index into this character's colours.
  auto digit=[](char c){return c>='a'?c-'a'+36:c>='A'?c-'A'+10:c=='/'?63:c=='+'?62:c-'0';};
  size_t offset=0;
  for(const char* span=reliaFrames[pose];*span;span+=2){
   const int count=1+digit(span[0]);
   const auto color=reliaPalette[digit(span[1])];
   for(int j=0;j<count;j++){
    texels[offset++]=uint8_t(color>>8);
    texels[offset++]=uint8_t(color);
   }
  }
  glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
  glTexSubImage2D(GL_TEXTURE_2D,0,slot*128,visitor::atlasExtent-128,128,128,GL_RG,GL_UNSIGNED_BYTE,texels.data());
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
