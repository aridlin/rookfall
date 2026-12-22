#pragma once

// The light field follows the actual floor plan. One low-frequency bake for
// the whole level, one small repeating material for crisp close-up joinery.
// Neither is rebuilt by a blast, a change of palette, or camera movement.
namespace floorLight {
static GLuint field=0,material=0,arrival=0;
constexpr int density=16,extent=Dungeon::side*density,patternSize=256;
static void init(){
 glGenTextures(1,&field);glGenTextures(1,&material);glGenTextures(1,&arrival);
}
static void upload(int unit,GLuint texture,int side,const uint8_t* pixels,bool paving=false){
 glActiveTexture(GL_TEXTURE0+unit);
 glBindTexture(GL_TEXTURE_2D,texture);
 glTexImage2D(GL_TEXTURE_2D,0,paving?GL_RGBA8:GL_R8,side,side,0,paving?GL_RGBA:GL_RED,GL_UNSIGNED_BYTE,pixels);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,paving?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,paving?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,paving?GL_REPEAT:GL_CLAMP_TO_EDGE);
 if(paving)glGenerateMipmap(GL_TEXTURE_2D);
 glActiveTexture(GL_TEXTURE0);
}
static float seam(float x){return fabsf(x-roundf(x));}
static float paving(FloorTheme theme,float x,float z){
 // One repeat is two dungeon squares. Mortar sits below a thin lit bevel.
 const float a=seam(x),b=seam(z),edge=std::min(a,b);
 const float u=seam(x+z),v=seam(x-z),diagonal=std::min(u,v);
 const bool odd=(int(x)+int(z))%2;
 auto stone=[](float d,float value){
  return d<.007f?.52f:d<.016f?1.09f:value;
 };
 switch(theme){
 case FloorTheme::Gallery:
  if(u+v<.104f)return .44f;
  return stone(diagonal,(seam((x+z)*.5f)>.25f) != (seam((x-z)*.5f)>.25f)?.905f:1.04f);
 case FloorTheme::Records:{
  // Half-lapped parquet panels with the grain turned a quarter turn.
  float planks=seam((odd?x:z)*4);
  return stone(edge,planks<.02f?.72f:seam((odd?x:z)*2)>.25f?.96f:1.04f);
 }
 case FloorTheme::Boilerworks:
  if(fabsf(a-.068f)+fabsf(b-.068f)<.024f)return .33f;
  if(edge<.031f)return edge<.014f?.40f:.76f;
  return odd?.92f:1.f;
 case FloorTheme::Barracks:
  return stone(std::min(seam(x+.5f*int(2*z)),.5f*seam(z*2)),odd?.95f:1.f);
 case FloorTheme::Conservatory:
  if(a+b<.16f)return a+b<.133f?.76f:.53f;
  return stone(edge,diagonal<.008f?.85f:1.04f);
 case FloorTheme::Signals:
  if(a+b<.112f)return .47f;
  return stone(edge,(fabsf(edge-.06f)<.008f?.67f:.99f));
 case FloorTheme::Assay:
  if(a+b<.245f)return a+b<.20f?.75f:a+b<.218f?1.1f:.46f;
  return stone(edge,1.04f);
 case FloorTheme::Chapel:
  if(u+v<.19f)return .64f;
  return stone(diagonal,diagonal<.060f?.84f:1.06f);
 case FloorTheme::Calibration:
  if(edge<.006f)return .68f;
  return std::max(a,b)<.093f&&edge<.014f?.27f:1.f;
 case FloorTheme::CrownVault:
  if(a+b<.10f)return .37f;
  if(fabsf(edge-.055f)<.008f)return .62f;
  return stone(edge,odd?.88f:1.05f);
 }
 return 1.f;
}
// Arrival time of a single payout wave. Propagate through walkable space
// around the mint, never through an entire wall. This visual field has no
// connection to the pathfinder or simulation, and is baked once per floor.
constexpr int echoCells=11,echoSize=echoCells*density;
static std::vector<uint8_t> arrivalMap(){
 constexpr int n=echoSize;
 const auto center=Dungeon::cell(mintCenter.x,mintCenter.y);
 std::vector<float> d(n*n,1e3f);
 std::vector<uint8_t> pixels(n*n,255);
 for(int z=0;z<n;z++)for(int x=0;x<n;x++){
  if(!dungeon.open(center.x+x/density-echoCells/2,center.z+z/density-echoCells/2))
   d[z*n+x]=-1;
 }
 for(int z=n/2-1;z<=n/2;z++)for(int x=n/2-1;x<=n/2;x++)d[z*n+x]=.707f;
 // Sweep all four quadrants so the crest stays round in open space.
 // Revisit each quadrant to propagate around the far side of a pier.
 for(int pass=0;pass<8;pass++){
  int sx=(pass&1)?-1:1,sz=(pass&2)?-1:1;
  for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){
   int k=(sz>0?j:n-1-j)*n+(sx>0?i:n-1-i);
   if(d[k]<0)continue;
   float a=d[k-sx],b=d[k-sz*n];
   if(a<0&&b<0)continue;
   if(a<0||b<0)d[k]=std::min(d[k],std::max(a,b)+1.f);
   else{
    float diff=std::abs(a-b);
    float t=diff>=1?std::min(a,b)+1.f:(a+b+std::sqrt(2.f-diff*diff))*.5f;
    d[k]=std::min(d[k],t);
   }
  }
 }
 for(int i=1;i<n-1;i++)for(int j=1;j<n-1;j++){
  int k=i*n+j;
  float t=d[k];
  // Extend by one texel to put the same arrival time on a wall's face.
  if(t<0){
   t=1e3f;
   for(int a:{-n,n,-1,1})if(d[k+a]>=0)t=std::min(t,d[k+a]);
  }
  pixels[k]=uint8_t(std::min(255.f,t*Dungeon::tile/density*32.f));
 }
 return pixels;
}

static void bake(FloorTheme theme){
 upload(15,arrival,echoSize,arrivalMap().data(),false);
 // R keeps the original paving. GB encode the tangent slopes, A the finish.
 // Build from the same wrapping tile so every floor theme keeps its own joints.
 std::vector<uint8_t> tile(patternSize*patternSize*4);
 for(int z=0;z<patternSize;++z)for(int x=0;x<patternSize;++x){
  float t=paving(theme,(x+.5f)*2/patternSize,(z+.5f)*2/patternSize);
  tile[(z*patternSize+x)*4]=uint8_t(t*224.f);
 }
 auto height=[&](int x,int z){
  return int(tile[4*((z&(patternSize-1))*patternSize+(x&(patternSize-1)))]);
 };
 auto slope=[](int delta){return uint8_t(128+std::clamp(delta,-104,104));};
 for(int z=0;z<patternSize;++z)for(int x=0;x<patternSize;++x){
  auto* p=&tile[4*(z*patternSize+x)];
  p[1]=slope(height(x-2,z)-height(x+2,z));
  p[2]=slope(height(x,z-2)-height(x,z+2));
  p[3]=p[0]<180?234:((x^z)&(patternSize/2))?52:184;
 }
 upload(11,material,patternSize,tile.data(),true);
 std::vector<uint8_t> light(extent*extent,78);
 const bool factory=theme==FloorTheme::Boilerworks||theme==FloorTheme::Signals||theme==FloorTheme::Barracks;
 const bool glass=theme==FloorTheme::Conservatory||theme==FloorTheme::Chapel;
 for(int z=1;z<Dungeon::side-1;z++)for(int x=1;x<Dungeon::side-1;x++){
  if(!dungeon.open(x,z))continue;
  const int room=dungeon.roomAt[Dungeon::index(x,z)];
  const auto center=room<0?Dungeon::Cell{x,z}:dungeon.rooms[room].center;
  const bool west=!dungeon.open(x-1,z),east=!dungeon.open(x+1,z);
  const bool north=!dungeon.open(x,z-1),south=!dungeon.open(x,z+1);
  // Light comes from high on the left. Project the neighbouring masonry
  // onto the paving, including the two ends of each freestanding pier.
  const bool nw=!dungeon.open(x-1,z-1),ne=!dungeon.open(x+1,z-1);
  const bool sw=!dungeon.open(x-1,z+1),se=!dungeon.open(x+1,z+1);
  for(int j=0;j<density;j++)for(int i=0;i<density;i++){
   const float u=(i+.5f)/density,v=(j+.5f)/density;
   const float dx=x-center.x+u-.5f,dz=z-center.z+v-.5f;
   const float side=std::min(west?u:1,east?1-u:1);
   const float end=std::min(north?v:1,south?1-v:1);
   const float corner=std::min({nw?u+v:1,ne?1-u+v:1,sw?1+u-v:1,se?2-u-v:1});
   float d=std::min(side,std::min(end,corner*.77f));
   const float ao=.33f*(1.f-smooth(0,.41f,d))+.22f*(1.f-smooth(0,.09f,d));
   float shadow=0;
   if((west&&u<.83f&&v>u*.58f)||(north&&v<.48f&&u>v*1.72f)||(nw&&u<.83f&&v<.48f))
    shadow=.16f;
   float t=.93f;
   if(room<0&&dungeon.authored){
    // A brighter worn lane in the passage with a pair of recessed gutters.
    const bool across=west||east;
    float lane=across?side:end;
    t=.83f+.16f*smooth(.25f,.76f,lane);
    if(fabsf(lane-.28f)<.035f)t-=.22f;
   }else if(room>=0){
    // Roof lights are offset per chamber, so the shafts continue across
    // floor joints. Crossbars and mullions break up the patches of sun.
    const float rake=glass?.56f:.38f;
    float q=dx-dz*rake+((room%3)-1)*.52f;
    const float radial=dx*dx+dz*dz;
    const float fade=smooth(3,27,radial);
    t=.974f-.14f*fade;
    if(factory){
     const float band=seam((dx+.16f*dz)/3.f);
     t-=.122f*smooth(.21f,.31f,band);
     if(band<.13f)t+=.084f;
    }else{
     float arch=seam((q+.28f)/3.52f)*3.52f;
     bool lit=arch<1.17f&&arch>.064f&&fabsf(dz+.6f)<3.15f-.46f*arch*arch&&seam((dz+.66f)/2.37f)>.035f;
     t+=lit?.136f:glass?-.135f:-.067f;
    }
    if(dungeon.rooms[room].role==Dungeon::Role::Arena)
     t+=.08f*(1-smooth(3,12,radial));
   }
   light[(z*density+j)*extent+x*density+i]=uint8_t(226.f*std::clamp(t-ao-shadow,.23f,1.12f));
  }
 }
 upload(10,field,extent,light.data(),false);
}
}
