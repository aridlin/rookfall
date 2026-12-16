#pragma once
struct Discharge {vec2 from{},to{};float life=0;};
static std::array<Discharge,8> discharges{};
static void resetField(){field={};screens={};discharges={};}

// One live machine can drive a struck piece through two neighbours.
// Keep each hop short and in sight, and never count the same piece twice.
static void conduct(Unit& contact,vec2 origin,bool electric){
 vec2 at=pieceAt(contact);
 Unit* first=nullptr;
 for(int hop=0;hop<2;hop++){
  float best=electric?2.75f:1.9f;
  Unit* pick=nullptr;
  for(auto& u:units){
   if(&u==&contact||&u==first||u.hp<=0||u.y>.5f||u.kind==4)continue;
   float gap=glm::distance(at,pieceAt(u));
   if(gap<best&&dungeon.clear(at.x,at.y,u.x,u.z,.12f)){pick=&u;best=gap;}
  }
  if(!pick)break;
  auto to=pieceAt(*pick);
  if(electric){
   auto& bolt=*std::min_element(discharges.begin(),discharges.end(),[](auto& a,auto& b){return a.life<b.life;});
   bolt={at,to,.27f};
  }
  auto delta=to-origin;delta/=std::max(.01f,glm::length(delta));
  emitBurst(electric?BurstKind::ShortCircuit:BurstKind::Heavy,to.x,.42f,to.y,delta);
  damage(*pick,2-hop,delta.x,delta.y,electric?1.f:6.f,1.4f,true,false,7,false);
  first=pick;at=to;
  if(!electric)break;
 }
}
static void stepFalls(float dt){
 if(!fieldEnabled())return;
 for(auto& arc:discharges)arc.life=std::max(0.f,arc.life-dt);
 for(size_t i=0;i<field.fall.size();i++){
  float& t=field.fall[i];if(t<=0)continue;
  const float before=t;t=std::max(0.f,t-dt);
  if(before<=.30f||t>.30f)continue;
  const auto& bay=wallFixtures()[i];
  if(bay.score==-1000)continue;
  const vec2 end=bay.center+bay.inward*2.1f;
  for(auto& u:units){
   if(u.hp<=0||u.kind==4||u.y>.65f)continue;
   vec2 delta=pieceAt(u)-bay.center;
   float depth=glm::dot(delta,bay.inward);
   if(depth<=0||depth>2.42f||absf(glm::dot(delta,vec2(-bay.inward.y,bay.inward.x)))>bay.widthScale+.22f||
      !dungeon.clear(u.x,u.z,end.x,end.y,.06f))continue;
   damage(u,3,bay.inward.x,bay.inward.y,7.f,2.4f,true,false,7,false);
  }
  emitBurst(BurstKind::Ram,end.x,.15f,end.y,bay.inward);
  if(dungeon.fits(end.x,end.y,.06f))hitScenery(end,1.38f,false);
 }
}
