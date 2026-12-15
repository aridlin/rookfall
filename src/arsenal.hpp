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
 if(ranks[ShortReel]&&previous<spoolTurn&&phase>=spoolTurn){
  emitBurst(BurstKind::Snare,spool.x,.48f,spool.z);
  for(auto& unit:units){
   if(unit.hp<=0||unit.kind==4)continue;
   const vec2 gap=next-vec2(unit.x,unit.z);
   if(glm::dot(gap,gap)>1.30f||!dungeon.clear(next.x,next.y,unit.x,unit.z,.06f))continue;
   unit.wind=unit.burst=0;unit.vx=gap.x*5;unit.vz=gap.y*5;unit.stun=.62f;
  }
 }
 vec2 travel=next-old;
 float len2=glm::dot(travel,travel);
 if(len2<.000001f)return;
 vec2 direction=travel/sqrtf_(len2);
 auto &touched=back?spool.returning:spool.outbound;
 for(int i=0;i<N;i++){
  auto& u=units[i];
  unsigned long long bit=1ull<<i;
  if(u.hp<=0||(touched&bit))continue;
  if(u.kind==4&&(u.wait>0||(!debt.active&&court.hollowKnight()&&u.y>.45f)))continue;
  vec2 enemy(u.x,u.z);
  float t=clamp(glm::dot(enemy-old,travel)/len2,0,1);
  vec2 contact=old+t*travel,offset=enemy-contact;
  const float radius=back&&ranks[LongString]?.75f+.14f*ranks[LongString]:.52f;
  if(glm::dot(offset,offset)>radius*radius||!dungeon.clear(contact.x,contact.y,u.x,u.z,.025f))continue;
  const bool firstContact=touched==0;
  if(firstContact){
   ++spoolStrikes;
   if(back&&hasRelic(CounterCatchSpring)){
    for(int slot:{Hammer,Chair})if(cool[slot]>0)cool[slot]=std::max(0.f,cool[slot]-.75f);
    emitBurst(BurstKind::Check,g.x,.47f,g.z);
   }
  }
  touched|=bit;
  int amount=1+(ranks[SteelSpool]+1)/3+(back?ranks[RatchetReturn]+2*ranks[ShortReel]:0);
  if(back&&alternateForm(SpoolSlot)&&(spool.outbound&bit)){
   amount+=3;emitBurst(BurstKind::Snare,u.x,.45f,u.z,direction);
  }
  vec2 shove=direction;
  if(back&&(ranks[RatchetReturn]||ranks[LongString])){
   const vec2 pull=direction*.65f-offset;
   shove=pull/(glm::length(pull)+.001f);
   if(firstContact&&ranks[RatchetReturn])emitBurst(BurstKind::Snare,u.x,.48f,u.z,shove);
  }
  const float force=back?2.4f+2.2f*ranks[RatchetReturn]:1.55f;
  if(back&&firstContact&&classicForm(ArcSlot)){
   emitBurst(BurstKind::ShortCircuit,u.x,.58f,u.z,direction);
   for(auto& other:units){
    if(&other==&u||other.hp<=0||std::hypot(other.x-u.x,other.z-u.z)>1.65f||
       !dungeon.clear(u.x,u.z,other.x,other.z,.05f))continue;
    damage(other,1,0,0,0,0,false,true,ArcSlot);
    emitBurst(BurstKind::ShortCircuit,other.x,.55f,other.z);
   }
  }
  const bool snag=back&&firstContact&&classicForm(SpoolSlot)&&u.kind!=4;
  const float before=u.hp;
  damage(u,amount,shove.x,shove.y,force,0,snag,false,SpoolSlot);
  if(back&&u.hp<before){
   if(u.hp<=0)performFeat(Rewind);
   if(spool.outbound&bit)performFeat(RoundTrip);
   if(__builtin_popcountll(touched)>=3)performFeat(Trawl);
  }
  if(snag&&u.hp>0){
   u.stun=std::max(.55f,u.stun);
   emitBurst(BurstKind::Snare,u.x,.48f,u.z,shove);
  }
 }
}
