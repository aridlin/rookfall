#pragma once

// A roller-width band in room coordinates. Use solid pigment inside, with
// deterministic dry edges and a few thin streaks parallel to the brush.
static constexpr float guideHalfWidth=.118f,guideLift=.018f;
static vec3 guideFloor(vec2 p){return {p.x,guideLift,p.y};}
static void paintStroke(Mesh& mesh,vec3 a,vec3 b,vec3 normal,bool arrow=false){
 const float length=glm::length(b-a);
 if(length<.025f)return;
 const vec3 along=(b-a)/length,side=glm::cross(along,normal);
 auto point=[&](float x,float y){return a+along*x+side*y;};
 const int spans=std::max(1,int(length/.29f));
 vec3 l=point(0,-guideHalfWidth),r=point(0,guideHalfWidth);
 for(int i=1;i<=spans;i++){
  const float d=length*i/spans;
  const float left=guideHalfWidth+.009f*sinf(i*13.7f);
  const float right=guideHalfWidth+.007f*cosf(i*5.2f);
  const auto nl=point(d,-left),nr=point(d,right);
  quad(mesh,l,r,nr,nl,1,6);
  if(i%4==2)tri(mesh,point(d-.19f,right+.016f),point(d,right+.021f),point(d,right+.007f),1,6);
  if(i%5==3)tri(mesh,point(d-.23f,-left-.011f),point(d,-left-.026f),point(d,-left-.012f),1,6);
  l=nl;r=nr;
 }
 if(!arrow||length<1.17f)return;
 const int count=1+int(length/4.5f);
 for(int i=0;i<count;i++){
  const float c=length*(i+.54f)/count;
  for(float sign:{-1.f,1.f}){
   const vec3 tip=point(c+.31f,0),wing=point(c-.15f,.355f*sign);
   quad(mesh,tip,wing,wing-along*.21f,tip-along*.21f,1,6);
  }
 }
}

// The type is part of the floor, so it has the same perspective and occlusion
// as its stripe. Use the same outlines as the menu and HUD.
static void paintLegend(Mesh& mesh,vec2 a,vec2 b){
 const float length=glm::length(b-a);
 if(length<3.6f)return;
 const vec2 axis=(b-a)/length;
 const vec2 right=axis.x<-.5f||axis.y>.5f?-axis:axis,up(right.y,-right.x);
 const char text[]="ROOKFALL ADVENTURE LINE";
 float units=0;
 for(unsigned char c:text)if(c)units+=glyphs[c-32].advance+.04f*capUnits;
 const float scale=std::min(.246f/capUnits,(length-.84f)/units);
 vec2 start=(a+b)*.5f-right*(units*scale*.5f)+up*.41f;
 if(!dungeon.clear(start.x,start.y,start.x+right.x*units*scale,start.y+right.y*units*scale,.26f))return;
 for(unsigned char c:text){
  if(!c)break;
  const auto& glyph=glyphs[c-32];
  auto point=[&](int i){
   const auto& v=glyphPoints[glyphIndex[glyph.first+i]];
   return guideFloor(start+(right*float(v[0])+up*float(v[1]))*scale);
  };
  for(int i=0;i<glyph.count;i+=3)tri(mesh,point(i),point(i+1),point(i+2),1,6);
  start+=right*((glyph.advance+.04f*capUnits)*scale);
 }
}
struct GuideWall {vec2 entry,exit,outward;};
static bool guideWall(vec2 from,vec2 to,GuideWall& wall){
 const float length=glm::length(to-from);
 if(length<2*Dungeon::tile-.01f)return false;
 const vec2 dir=(to-from)/length;
 if(std::abs(dir.x)>.01f&&std::abs(dir.y)>.01f)return false;
 // Find a continuous exposed face, excluding opening and recessed doors.
 float best=0;
 for(float sign:{1.f,-1.f}){
  const vec2 side=vec2(dir.y,-dir.x)*sign;
  if(side.y>.5f)continue; // South faces are hidden by the fixed camera.
  float begin=-1;
  for(int i=0;i<=int(std::round(length/Dungeon::tile));i++){
   const float d=i*Dungeon::tile;
   const vec2 p=from+dir*d;
   const auto c=Dungeon::cell(p.x,p.y);
   bool solid=!dungeon.open(c.x+int(std::round(side.x)),c.z+int(std::round(side.y)));
   if(solid&&enemyDoorGeneration==dungeon.generation){
    const int cell=Dungeon::index(c.x,c.z);
    for(const auto& door:enemyDoors)if(door.cell==cell&&glm::dot(door.inward,side)<-.9f){solid=false;break;}
   }
   if(!solid){begin=-1;continue;}
   if(begin<0)begin=std::max(.52f,d-Dungeon::tile*.5f+.24f);
   const float end=std::min(length-.52f,d+Dungeon::tile*.5f-.24f);
   if(end-begin>best&&end-begin>=1.45f){
    best=end-begin;
    wall={from+begin*dir,from+end*dir,side};
   }
  }
 }
 // Keep both transitions within a camera span, even on a long wall.
 if(best>2.65f){
  const vec2 middle=(wall.entry+wall.exit)*.5f;
  wall.entry=middle-dir*1.325f;
  wall.exit=middle+dir*1.325f;
 }
 return best>0;
}
static void bakeGuidePaint(){
 auto& guide=lootGuide;
 constexpr vec3 up(0,1,0);
 bool printed=false;
 float sinceWall=12;
 for(size_t i=1;i<guide.turns.size();++i){
  const vec2 a=guide.turns[i-1],b=guide.turns[i];
  const float length=glm::length(b-a);
  if(length<.025f)continue;
  const vec2 along=(b-a)/length;
  const vec2 start=a-along*(i>1?guideHalfWidth:0.f);
  const vec2 end=b+along*(i+1<guide.turns.size()?guideHalfWidth:0.f);
  guide.paint.push_back({guideFloor((a+b)*.5f),length*.5f+1.9f,{}});
  Mesh& mesh=guide.paint.back().mesh;
  GuideWall wall;
  if(sinceWall>=7&&guideWall(a,b,wall)){
   const vec3 normal(-wall.outward.x,0,-wall.outward.y);
   const vec3 rise=-normal*(Dungeon::tile*.5f-guideLift);
   const vec3 footA=guideFloor(wall.entry),footB=guideFloor(wall.exit);
   const vec3 wallA=footA+rise,wallB=footB+rise;
   const vec3 topA=wallA+up*.82f,topB=wallB+up*.82f;
   const vec3 path(along.x,0,along.y);
   paintStroke(mesh,guideFloor(start),footA+path*guideHalfWidth,up,true);
   paintStroke(mesh,footA+normal*guideHalfWidth,wallA,up);
   paintStroke(mesh,wallA,topA+up*guideHalfWidth,normal);
   paintStroke(mesh,topA-path*guideHalfWidth,topB+path*guideHalfWidth,normal,true);
   paintStroke(mesh,topB+up*guideHalfWidth,wallB,normal);
   paintStroke(mesh,wallB,footB+normal*guideHalfWidth,up);
   paintStroke(mesh,footB-path*guideHalfWidth,guideFloor(end),up,true);
   if(!printed&&glm::distance(a,wall.entry)>4.f){
    paintLegend(mesh,a,wall.entry-along*.4f);printed=true;
   }
   sinceWall=glm::length(b-wall.exit);
  }else{
   paintStroke(mesh,guideFloor(start),guideFloor(end),up,true);
   if(!printed&&length>=3.6f){paintLegend(mesh,a,b);printed=true;}
   sinceWall+=length;
  }
 }
}
static void drawLootGuide(Mesh& mesh,const ViewVolume& view){
 if(lootGuide.age<guideLineDelay)return;
 if(lootGuide.paint.empty())bakeGuidePaint();
 for(const auto& batch:lootGuide.paint)if(view.containsSphere(batch.center,batch.radius))
  mesh.insert(mesh.end(),batch.mesh.begin(),batch.mesh.end());
 if(view.containsSphere(guideFloor(lootGuide.target),.56f))
  ring(mesh,guideFloor(lootGuide.target),.34f,.064f,0,2*Pi,1,6);
}
