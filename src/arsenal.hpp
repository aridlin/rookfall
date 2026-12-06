#pragma once
static constexpr float spoolLaunch=.065f,spoolTurn=.33f,spoolReturn=.39f,spoolCatch=.65f;
static int weaponRank(int slot){return rankOf(weaponUpgradeIds[slot]);}
static float spoolReach(){return 4.1f+.85f*ranks[LongString]-1.15f*ranks[ShortReel];}

static void castSpool(){
 spool={g.x,g.z,g.x,g.z,0,0};
 // Clip the whole outbound path before the throw starts.
 float lo=0,hi=spoolReach();
 for(int i=0;i<7;i++){
  float t=i==0?hi:(lo+hi)*.5f;
  if(dungeon.clear(g.x,g.z,g.x+g.dirX*t,g.z+g.dirZ*t,.13f)){lo=t;if(i==0)break;}
  else hi=t;
 }
 spool.endX+=lo*g.dirX;spool.endZ+=lo*g.dirZ;
}

static float spoolEase(float phase,float start,float end){
 float t=clamp((phase-start)/(end-start),0,1);
 return t*(2-t);
}

static void stepSpool(float previous,float phase){
 if(phase<=spoolLaunch||(previous>=spoolTurn&&phase<=spoolReturn))return;
 bool back=phase>spoolReturn;
 float start=back?spoolReturn:spoolLaunch,end=back?spoolCatch:spoolTurn;
 float a=spoolEase(previous,start,end),b=spoolEase(phase,start,end);
 if(b<=a)return;
 vec2 old(spool.x,spool.z),target=back?vec2(g.x,g.z):vec2(spool.endX,spool.endZ);
 vec2 next=glm::mix(old,target,clamp((b-a)/(1-a),0,1));
 // The tether snaps home if the player cuts a corner and breaks line of sight.
 if(!dungeon.clear(g.x,g.z,next.x,next.y,.06f)){g.phase=spoolCatch;return;}
 spool.x=next.x;spool.z=next.y;
 vec2 travel=next-old;
 float len2=glm::dot(travel,travel);
 if(len2<.000001f)return;
 vec2 direction=travel/sqrtf_(len2);
 auto &touched=back?spool.returning:spool.outbound;
 for(int i=0;i<N;i++){
  auto& u=units[i];
  unsigned long long bit=1ull<<i;
  if(u.hp<=0||(touched&bit))continue;
  vec2 enemy(u.x,u.z);
  float t=clamp(glm::dot(enemy-old,travel)/len2,0,1);
  vec2 contact=old+t*travel,offset=enemy-contact;
  if(glm::dot(offset,offset)>.27f||!dungeon.clear(contact.x,contact.y,u.x,u.z,.025f))continue;
  if(!touched)++spoolStrikes;
  touched|=bit;
  int amount=1+(ranks[SteelSpool]+1)/3+(back?ranks[RatchetReturn]+2*ranks[ShortReel]:0);
  damage(u,amount,direction.x,direction.y,back?2.4f:1.55f,0);
 }
}
