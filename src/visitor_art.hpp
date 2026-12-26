#pragma once

// The first 30 rows of 64px cells are the game's procedural actors. Reserve
// the last 128px in the same RG8 atlas for the two visitors. This keeps the
// existing sampler budget, even on WebGL 2 devices with 16 texture units.
static constexpr int variationAngles=8,variationTiers=3,variationColumns=32;
static constexpr int variationFramesPerActor=12;
static constexpr AtlasLayout variationCell{64,64,32,42,2,28.f,72.f,2.55f};
static constexpr int variationCells=variationAngles*variationTiers*(variationFramesPerActor*3+4);
static constexpr int variationRows=(variationCells+variationColumns-1)/variationColumns;
static constexpr float variationScale=.028f/.85f;
static GLuint variationTexture;
static std::array<SpriteBounds,variationCells> variationBounds;

namespace visitor {
constexpr int fish=8,mister=9,ink=79,side=128;
constexpr float pitch=.0245f;
constexpr int atlasExtent=variationCell.width*variationColumns;
constexpr int slots=atlasExtent/side;
static_assert(variationCell.height*variationRows+side==atlasExtent && slots==16);
struct Plate { int width,height,x,y; const char* runs; };
static constexpr Plate poses[]={
#include "crossing_frames.inc"
};
// Two full 16-view turntables, eight steps per actor and nine phases of
// the scoop. Every pose is rendered at 10, 30, 50, 74 and 86 degrees.
static_assert(std::size(poses)==(2*views+25*8)*(tiers+1));
static std::array<int,slots> loaded;
static std::array<uint64_t,slots> seen;
static uint64_t stamp=0;
}

static void ensureVariationTexture(){
 if(variationTexture)return;
 variationBounds={};
 visitor::loaded.fill(-1);visitor::seen.fill(0);visitor::stamp=0;
 glGenTextures(1,&variationTexture);
 glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,visitor::atlasExtent,visitor::atlasExtent,0,GL_RG,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0);
}

namespace visitor {
// Each off-line span packs ink, run length and both ends of a depth ramp.
// Decode only a visible pose. A pair of actors uses two slots per camera.
static int cache(int id){
 ensureVariationTexture();
 // A stationary visitor can still be queued for the same draw when a
 // moving companion requests a new frame. Never recycle that hot slot.
 int slot=0;
 for(int i=0;i<slots;i++){
  if(loaded[i]==id){seen[i]=++stamp;return i;}
  if(seen[i]<seen[slot])slot=i;
 }
 loaded[slot]=id;seen[slot]=++stamp;
 const auto& frame=poses[id];
 std::array<uint8_t,side*side*2> pixels{};
 auto digit=[](char c){return c-35-int(c>'?')-int(c>'\\');};
 int x=0,y=0;
 for(const char* span=frame.runs;*span;span+=4){
  const int paint=digit(span[0]),count=1+digit(span[1]);
  const int tail=digit(span[3]);
  const int z=digit(span[2])*4+(tail>>4),change=(tail&15)-8;
  if(paint)for(int j=0;j<count;++j){
   const int offset=2*(y*side+x+j);
   pixels[offset]=uint8_t(paint);
   pixels[offset+1]=uint8_t(z+(count>1?change*j/(count-1):0));
  }
  x+=count;
  if(x==frame.width){x=0;++y;}
 }
 glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
 glTexSubImage2D(GL_TEXTURE_2D,0,slot*side,atlasExtent-side,side,side,GL_RG,GL_UNSIGNED_BYTE,pixels.data());
 glActiveTexture(GL_TEXTURE0);
 return slot;
}
static int stride(float phase){
 return 1+(int(std::floor(phase*(4.f/Pi)))&7);
}
static int sheet(int actor,int direction,int tier,int pose){
 if(!pose)return ((actor-fish)*(tiers+1)+tier)*views+direction;
 const int frame=pose>8?pose+7:pose-1+(actor==mister?8:0);
 return 2*views*(tiers+1)+(frame*(tiers+1)+tier)*8+direction;
}
static void draw(Mesh& dst,vec3 p,vec3 right,vec3 up,int id,float scale,
                 PieceSize size,int state=14,int damage=0){
 const auto& panel=poses[id];
 const SpriteBounds bounds{0,0,uint8_t(panel.width),uint8_t(panel.height)};
 const AtlasLayout layout{side,side,panel.x,panel.y,2};
 const int flags=(state==21?16:0)+64*damage;
 drawAtlasCell(dst,p,right,up,scale,bounds,cache(id)+flags,ink,size,layout);
}
}
