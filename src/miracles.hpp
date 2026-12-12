#pragma once
// Each seat owns one queen and one pending drop. Neither can roll another drop.
static void captureMiracle(const Unit& u,bool direct){
 auto& m=miracles;
 if(ranks[PromotionFraud]&&u.kind==0&&++m.pawns==20){
  m.pawns=0;m.queen={u.x,u.z};m.life=14;m.wait=.32f;
  emitBurst(BurstKind::Royal,u.x,.45f,u.z);
 }
 if(!direct||!ranks[DivineIntervention]||m.fall>0||m.landed>0||random01()>=.04f)return;
 float best=36;
 for(auto& target:units){
  if(target.hp<=0||(target.kind==4&&target.wait>0))continue;
  vec2 d(target.x-u.x,target.z-u.z);
  float dist=glm::dot(d,d);
  if(dist<best&&dungeon.clear(u.x,u.z,target.x,target.z,.04f)){
   best=dist;m.drop={target.x,target.z};m.fall=.72f;
  }
 }
}
static void stepMiracles(float dt){
 auto& m=miracles;
 if(m.life>0){
  m.life=std::max(0.f,m.life-dt);
  vec2 offset=vec2(g.x,g.z)-m.queen;
  float distance=glm::length(offset);
  if(distance>5||!dungeon.clear(g.x,g.z,m.queen.x,m.queen.y,.04f))m.queen={g.x,g.z};
  else if(distance>1.12f)m.queen+=offset*(std::min(5.f*dt,distance-1.12f)/distance);
  if((m.wait-=dt)<=0){
   m.wait=.15f;
   Unit* victim=nullptr;float closest=16;
   for(auto& u:units){
    if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
    vec2 d=vec2(u.x,u.z)-m.queen;
    float dist=glm::dot(d,d);
    if(dist<closest&&dungeon.clear(m.queen.x,m.queen.y,u.x,u.z,.04f)){closest=dist;victim=&u;}
   }
   if(victim){
    m.wait=.85f;m.beam={victim->x,victim->z};
    emitBurst(BurstKind::PassSlash,victim->x,.55f,victim->z,{1,0});
    damage(*victim,2,0,0,0,0,false,true,7,false);
   }
  }
 }
 m.landed=std::max(0.f,m.landed-dt);
 if(m.fall<=0)return;
 m.fall=std::max(0.f,m.fall-dt);
 if(m.fall>0)return;
 m.landed=.11f;
 emitBurst(BurstKind::CrownBreak,m.drop.x,.24f,m.drop.y);
 emitBurst(BurstKind::Dust,m.drop.x,.08f,m.drop.y);
 for(auto& u:units){
  if(u.hp<=0||(u.kind==4&&u.wait>0))continue;
  vec2 d=vec2(u.x,u.z)-m.drop;
  if(glm::dot(d,d)>2.25f*2.25f||!dungeon.clear(m.drop.x,m.drop.y,u.x,u.z,.04f))continue;
  damage(u,12,0,0,0,0,true,false,7,false);
 }
}
