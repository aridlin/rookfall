#pragma once
#include "kwietek_mesh.hpp"

static GLuint kwietekTexture;
static constexpr int kwietekAtlasRows=20;

static void loadKwietekAtlas(){
 if(kwietekTexture)return;
 glGenTextures(1,&kwietekTexture);
 glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,kwietekTexture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,tileSize*views,tileSize*kwietekAtlasRows,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
 const auto fracture=makeFractureMask();
 for(int pose=0;pose<4;++pose){
  const auto model=kwietekMesh(KwietekPose(pose));
  const auto viewsheet=generateChessAtlas(fracture,false,&model);
  const auto overhead=generateChessAtlas(fracture,true,&model);
  glTexSubImage2D(GL_TEXTURE_2D,0,0,tileSize*pose*5,tileSize*views,tileSize*tiers,GL_RGB,GL_UNSIGNED_BYTE,viewsheet.data());
  glTexSubImage2D(GL_TEXTURE_2D,0,0,tileSize*(pose*5+tiers),tileSize*views,tileSize,GL_RGB,GL_UNSIGNED_BYTE,overhead.data());
 }
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0);
}

static void kwietekActor(Mesh& sprites,vec3 eye){
 const auto& boss=units[kingSlot];
 const bool defeated=boss.hp<=0;
 const float fall=defeated?smooth(.09f,.47f,kwietekWinTime-boss.dead):0;
 const float elapsed=kwietekIntroTime-boss.wait;
 const bool reloading=boss.burst==0&&boss.phase==0&&boss.wind>kwietekTell;
 const int pose=defeated?3:boss.wait>0?(elapsed>4.18f?1:0):boss.vy>0?2:reloading?3:1;
 constexpr float scale=.034f;
 const vec3 p(boss.x,0,boss.z);
 const vec3 ray=glm::normalize(eye-(p+vec3(0,.84f,0)));
 const vec3 right=glm::normalize(spriteRight-ray*glm::dot(ray,spriteRight)),up=glm::cross(ray,right);
 const int tier=pieceElevation(glm::degrees(asinf(std::clamp(ray.y,-1.f,1.f))));
 const float azimuth=tier==tiers?atan2f(-right.z,right.x):atan2f(ray.x,ray.z);
 const int facing=(int(std::round((azimuth-boss.heading)*views/(2*Pi)))+4*views)%views;
 const int tile=(pose*5+tier)*views+facing;
 const float height=tileSize*scale;
 const vec3 across=right*height,rise=(up*(1.f-.79f*fall)+right*(.38f*fall))*height;
 const vec3 bottom=p-across*.5f-rise*(29.f/tileSize);
 quad(sprites,bottom,bottom+across,bottom+across+rise,bottom+rise,
      tile+512*fractureStage(boss.hp,boss.maxHp),45);
 const vec2 uv[]={{0,1},{1,1},{1,0},{0,1},{1,0},{0,0}};
 for(int i=0;i<6;++i)sprites[sprites.size()-6+i].setSpriteCorner(uv[i]);
}

static void collectionTelegraph(Mesh& mesh){
 const auto& boss=units[kingSlot];
 if(boss.wait>0||boss.hp<=0||(boss.burst<=0&&boss.wind>kwietekTell))return;
 const vec2 muzzle(boss.x,boss.z),direction(boss.ax,boss.az);
 const vec3 side(direction.y,0,-direction.x);
 for(float distance=.37f;distance<13.f;distance+=.27f){
  const vec2 at=muzzle+direction*distance;
  if(!dungeon.clear(muzzle.x,muzzle.y,at.x,at.y,.02f))break;
  const vec3 end(at.x,.04f,at.y),forward(direction.x,0,direction.y);
  const float width=boss.vy>0?.11f:.038f;
  const vec3 tail=end-forward*(boss.vy>0?.27f:.15f);
  quad(mesh,tail-side*width,tail+side*width,end+side*width,end-side*width,1,6);
 }
}
