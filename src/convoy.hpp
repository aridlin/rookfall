#pragma once
// The cart follows a ribbon of open cells through the entrance. Generate it
// independently of the player's flow field, so a save needs only distance.
static constexpr int convoyPay=48,convoyFloor=4;
static constexpr float yokeLead=2.39f;
static constexpr int crewKinds[]={2,2,0,0,1};
struct ConvoyRoad {
 std::vector<vec2> points;
 float length=0,crossing=0;
 bool narrow=false;
 vec2 lever{};
 vec2 at(float distance)const{
  if(points.empty())return {};
  float index=clamp(distance/Dungeon::tile,0,float(points.size()-1));
  size_t i=size_t(index);
  return glm::mix(points[i],points[std::min(i+1,points.size()-1)],index-float(i));
 }
 vec2 tangent(float distance)const{
  vec2 step=at(distance+.34f)-at(distance-.34f);
  return glm::length(step)>.001f?glm::normalize(step):vec2(0,1);
 }
};
static const ConvoyRoad& convoyRoad(){
 static ConvoyRoad road;
 static unsigned generation=~0u;
 if(generation==dungeon.generation)return road;
 generation=dungeon.generation;road={};
 // The wheels need more clearance than a piece. Use the intersections of
 // four open tiles. This keeps even the diagonal of the wagon inside a bend.
 // Some doors have a one-tile throat. Dispatch a short-wheelbase cart
 // through the tile centres if no full-width route crosses the entrance.
 for(bool narrow:{false,true}){
  auto point=[&](int cell){return vec2(Dungeon::center(cell%Dungeon::side),Dungeon::center(cell/Dungeon::side))+vec2(narrow?0.f:.5f*Dungeon::tile);};
  float radius=narrow?.66f:1.04f;
  int best=10000;
  constexpr int mid=Dungeon::side/2;
  for(int x=mid-1;x<=mid+int(narrow);x++)for(int z=mid-1;z<=mid+int(narrow);z++){
   int home=Dungeon::index(x,z);
   if(!dungeon.fits(point(home).x,point(home).y,radius))continue;
   std::array<short,Dungeon::area> from{};
   std::array<int,Dungeon::area> queue;
   from[home]=home;queue[0]=home;
   int count=1;
   for(int head=0;head<count;head++){
    int c=queue[head];
    for(int off:Dungeon::offsets){
     int next=c+off;
     if(next<0||next>=Dungeon::area||from[next])continue;
     vec2 p=point(next);
     if(!dungeon.fits(p.x,p.y,radius))continue;
     queue[count++]=next;from[next]=c;
    }
   }
   std::array<std::vector<int>,9> paths;
   for(int i=1;i<count;i++){
    int at=queue[i];
    for(int room=0;room<9;room++){
     auto c=dungeon.rooms[room].center;
     if(!paths[room].empty()||std::abs(at%Dungeon::side-c.x+0.5f)>1.5f||
        std::abs(at/Dungeon::side-c.z+0.5f)>1.5f)continue;
     for(int node=at;node!=home;node=from[node])paths[room].push_back(node);
    }
   }
   for(const auto& in:paths)for(const auto& out:paths){
    if(in.size()<8||out.size()<8||in.back()==out.back())continue;
    auto approach=[&](const auto& path){
     int off=path.back()-home;
     return path[path.size()-3]==home+3*off?0:4;
    };
    int cost=(narrow?(std::abs(mid-x)+std::abs(mid-z))*4:0)+std::abs(int(in.size())-14)+std::abs(int(out.size())-15)+approach(in)+approach(out)+
      (in.back()+out.back()==2*home?0:6);
    if(cost>=best)continue;
    best=cost;road.points.clear();
    for(int cell:in)road.points.push_back(point(cell));
    road.points.push_back(point(home));
    for(auto it=out.rbegin();it!=out.rend();it++)road.points.push_back(point(*it));
    road.crossing=in.size()*Dungeon::tile;
    road.length=(road.points.size()-1)*Dungeon::tile;
   }
  }
  if(!road.points.empty()){road.narrow=narrow;break;}
 }
 if(road.points.empty())return road;
 vec2 f=road.tangent(road.crossing-1);
 float bestLever=0;
 for(float side:{1.f,-1.f})for(float shift:{0.f,1.f,-1.f}){
  vec2 p=vec2(-f.y,f.x)*(side*1.44f)+f*shift;
  if(!dungeon.fits(p.x,p.y,.46f)||!dungeon.clear(0,0,p.x,p.y,.3f))continue;
  float score=3.f;
  for(auto q:road.points)score=std::min(score,glm::distance(q,p));
  score-=.42f*absf(shift);
  if(score>bestLever){road.lever=p;bestLever=score;}
 }
 return road;
}
static bool delivering(){return field.delivery==Delivery::Moving&&fieldEnabled();}
static bool crew(int i){return i>=0&&i<5&&(field.escorts&(1u<<i))&&delivering();}
static bool hauling(int i){return i<2&&crew(i);}
static bool frontPlate(const Unit& u){
 if(!delivering()||field.braked>0)return false;
 for(int i=0;i<2;i++)if(hauling(i)&& &u==&units[i]){
  vec2 gap=vec2(g.x,g.z)-pieceAt(u);
  return glm::dot(gap,convoyRoad().tangent(field.travelled+yokeLead))>.57f*glm::length(gap);
 }
 return false;
}
static bool canCut(){return delivering()&&!field.cut&&field.travelled<convoyRoad().crossing;}
static vec2 crewStation(int slot){
 const auto& road=convoyRoad();
 static constexpr float spacing[]={yokeLead,yokeLead,3.58f,-1.68f,-2.87f};
 float dist=field.travelled+spacing[slot];
 vec2 p=road.at(dist);
 if(slot>=2)return p;
 vec2 f=road.tangent(dist),offset=vec2(-f.y,f.x)*(slot?-.55f:.55f);
 if(glm::distance(p+offset,road.at(field.travelled))<1.82f)
  return road.at(dist+(slot?.92f:.12f));
 if(dungeon.fits(p.x+offset.x,p.y+offset.y,.32f))return p+offset;
 return road.at(dist+(slot?-.46f:.46f));
}
static bool startConvoy(){
 if(!fieldEnabled()||court.floor!=convoyFloor||field.delivery!=Delivery::None||convoyRoad().length<12)return false;
 field.delivery=Delivery::Moving;field.escorts=31;field.travelled=3.f;field.notice=4;
 night.event=Disturbance::Quiet;
 for(int i=0;i<5;i++){
  auto& u=units[i];u={};
  auto pos=crewStation(i);u.x=pos.x;u.z=pos.y;
  u.kind=crewKinds[i];u.wait=.8f;
  if(i==4)u.phase=-1;
  u.maxHp=u.hp=pieceHealth(u,court.floor,g.clock,runDifficulty)+(i<2?3:0);
 }
 spawn=3.6f;
 return true;
}
static void strikeSwitch(vec2 origin,float radius){
 if(!canCut())return;
 vec2 p=convoyRoad().lever;
 if(glm::distance(p,origin)>radius||!dungeon.clear(p.x,p.y,origin.x,origin.y,.08f))return;
 field.cut=1;field.notice=2.3f;
 emitBurst(BurstKind::Check,p.x,.36f,p.y);
}
static void resolveConvoy(bool caught){
 if(!delivering())return;
 field.delivery=caught?Delivery::Intercepted:Delivery::Escaped;
 field.notice=3.2f;field.braked=0;field.escorts=0;
 vec2 at=convoyRoad().at(field.travelled);
 if(caught)earnMarks(convoyPay);
 emitBurst(caught?BurstKind::Royal:BurstKind::Dust,at.x,.68f,at.y);
}
static void convoyArmour(){
 if(!fieldEnabled())return;
 if(delivering()){
  // A seal and a lethal hit can be recorded in the same fixed tick.
  bool left=hauling(0)&&units[0].hp>0,right=hauling(1)&&units[1].hp>0;
  resolveConvoy((!left&&!right)||(field.braked>0&&(!left||!right)));
 }
 if(field.delivery!=Delivery::Escaped)return;
 field.plate=uint8_t(std::clamp((court.kingHealth+5)/6,1,255));
 court.kingHealth+=field.plate;
}
static bool plated(){
 return field.plate&&fieldEnabled()&&court.summoned&&units[kingSlot].hp>court.kingHealth-field.plate;
}
static void stepConvoy(float dt){
 if(field.delivery==Delivery::None||!fieldEnabled()||court.arrival>0)return;
 field.notice=std::max(0.f,field.notice-dt);
 if(!delivering())return;
 const auto& road=convoyRoad();
 for(int i=0;i<5;i++)if(units[i].hp<=0)field.escorts&=~(1u<<i);
 if(canCut())strikeSwitch({g.x,g.z},.85f);
 int team=field.escorts&3;
 if(!team||(field.braked>0&&team!=3)){resolveConvoy(true);return;}
 if(field.braked>0){field.braked=std::max(0.f,field.braked-dt);return;}
 float before=field.travelled;
 field.travelled+=dt*(team==3?1.96f:1.52f);
 if(field.cut&&before<road.crossing&&field.travelled>=road.crossing){
  field.travelled=road.crossing;field.braked=5;
  for(int i=0;i<2;i++)if(hauling(i)){
   units[i].stun=std::max(.78f,units[i].stun);units[i].dust=.5f;
  }
  vec2 p=road.at(road.crossing);
  emitBurst(BurstKind::Heavy,p.x,.24f,p.y);
  if(team!=3)resolveConvoy(true);
 }
 if(field.travelled>=road.length)resolveConvoy(false);
}
static bool followCart(int i,vec2& target,bool sight,float d){
 if(!crew(i))return false;
 if(i>=2&&sight&&d<5.5f)return false;
 auto& u=units[i];vec2 station=crewStation(i);
 if(dungeon.clear(u.x,u.z,station.x,station.y,.28f))target=station;
 else{
  // A corner can hide a station. Follow the last visible rail back to it.
  float best=1e5f;
  for(float t=-5;t<=5;t+=.65f){
   vec2 q=convoyRoad().at(field.travelled+t);
   float gap=glm::distance(q,station);
   if(gap<best&&dungeon.clear(u.x,u.z,q.x,q.y,.29f)){target=q;best=gap;}
  }
 }
 return true;
}
