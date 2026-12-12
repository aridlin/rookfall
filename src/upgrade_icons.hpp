#pragma once

// Each stamp is a small geometric drawing in a 16-unit square.
static void upgradeIcon(int id,float x,float y,float scale,int ink){
 auto block=[&](float a,float b,float w,float h){rect(x+a*scale,y+b*scale,w*scale,h*scale,ink);};
 auto point=[&](vec2 p){return vec3(x+p.x*scale,y+p.y*scale,0);};
 auto stroke=[&](vec2 a,vec2 b,float width){
  vec2 normal=glm::normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
  quad(ui,point(a-normal),point(a+normal),point(b+normal),point(b-normal),1,ink);
 };
 auto curve=[&](vec2 a,vec2 b,vec2 c,vec2 d,float width=1.6f){
  constexpr int steps=8;
  vec2 low{},high{};
  for(int i=0;i<=steps;++i){
   const float t=float(i)/steps,u=1-t;
   const vec2 p=u*u*u*a+3*u*u*t*b+3*u*t*t*c+t*t*t*d;
   const vec2 tangent=u*u*(b-a)+2*u*t*(c-b)+t*t*(d-c);
   const vec2 normal=glm::normalize(vec2(-tangent.y,tangent.x))*(width*.5f);
   if(i)quad(ui,point(low),point(high),point(p+normal),point(p-normal),1,ink);
   low=p-normal;high=p+normal;
  }
 };
 auto loop=[&](vec2 center,float rx,float ry,float width){
  constexpr int steps=16;
  const auto& circle=unitCircle(steps);
  for(int i=0;i<steps;++i){
   vec2 a(circle[i].x,circle[i].y),b(circle[i+1].x,circle[i+1].y);
   const vec2 radii(rx,ry),inner=radii-width*.5f,outer=radii+width*.5f;
   quad(ui,point(center+a*inner),point(center+a*outer),point(center+b*outer),point(center+b*inner),1,ink);
  }
 };
 auto join=[&](vec2 before,vec2 corner,vec2 after,float width){
  const vec2 incoming=glm::normalize(corner-before),outgoing=glm::normalize(after-corner);
  const float turn=incoming.x*outgoing.y-incoming.y*outgoing.x;
  if(std::abs(turn)<.0001f)return;
  // Only the outside of the bend is exposed. Fill that gap at the same
  // radius as both strokes, so acute points never grow a long miter.
  const float side=turn>0?-1.f:1.f,radius=width*.5f;
  const vec2 from=side*vec2(-incoming.y,incoming.x),to=side*vec2(-outgoing.y,outgoing.x);
  const float sweep=atan2f(turn,glm::dot(incoming,outgoing));
  const int steps=std::max(1,int(std::ceil(std::abs(sweep)/(Pi/8))));
  vec2 previous=from;
  for(int i=1;i<=steps;++i){
   const float angle=sweep*float(i)/steps,c=cosf(angle),s=sinf(angle);
   const vec2 next=i==steps?to:vec2(c*from.x-s*from.y,s*from.x+c*from.y);
   tri(ui,point(corner),point(corner+radius*previous),point(corner+radius*next),1,ink);
   previous=next;
  }
 };
 auto path=[&](std::initializer_list<vec2> points,float width=1.6f){
  auto first=points.begin(),last=points.end()-1;
  for(auto p=first+1;p<=last;++p){
   stroke(*(p-1),*p,width);
   if(p<last)join(*(p-1),*p,*(p+1),width);
  }
  if(points.size()>3&&*first==*last)join(*(last-1),*first,*(first+1),width);
 };
 auto diamond=[&](float a,float b,float r){path({{a,b-r},{a+r,b},{a,b+r},{a-r,b},{a,b-r}},1.4f);};
 switch(id){
 case Hammer:
  path({{2,11},{8,5}},3);path({{6,3},{12,9}},4);
  path({{9,2},{14,7}},2);path({{2,14},{5,11}},1.4f);break;
 case Chair:
  path({{3,2},{10,2},{11,6},{4,6},{3,2}},1.6f);
  path({{4,5},{6,9},{14,9}},2);
  path({{6,9},{3,14}},1.6f);path({{7,9},{12,14}},1.8f);break;
 case Cards:
  path({{2,10},{1,5},{5,3}},1.4f);
  path({{4,12},{3,4},{7,2}},1.4f);
  path({{6,13},{6,3},{13,3},{13,13},{6,13}},1.6f);diamond(9.5f,8,1.8f);break;
 case Boots: block(5,2,5,8);block(2,8,8,3);block(2,12,12,2);break;
 case Spring: for(int i=1;i<5;i++)stroke({4,(float)(i*3)},{12,float(i*3-2)},1.4f);break;
 case Plating: path({{3,3},{13,3},{12,10},{8,14},{4,10},{3,3}},2);break;
 case Aftershock: path({{8,2},{5,8},{11,8},{8,14}},2);break;
 case WideSweep:
  curve({1,8},{3,1},{13,1},{15,8});curve({3,9},{6,5},{10,5},{13,9});
  path({{6,10},{8,14},{10,10},{6,10}},1.4f);break;
 case SplitDeck:
  block(1,2,14,2);path({{2,13},{8,5},{14,9}},1.8f);
  path({{8,5},{9,13}},1.5f);block(12,9,3,3);block(8,12,3,3);break;
 case Piercing: stroke({2,13},{13,2},1.8f);block(8,2,6,2);block(12,2,2,6);break;
 case Recovery: block(6,2,4,12);block(2,6,12,4);break;
 case SteelSpool:
  curve({1,2},{6,2},{3,10},{7.4f,10},1.4f);
  loop({11,8.5f},3.2f,4.4f,1.8f);block(10,7.5f,2,2);break;
 case LongString: stroke({2,11},{13,5},1.6f);block(1,10,3,4);block(12,3,3,4);break;
 case RatchetReturn: path({{6,7},{3,10},{6,13}},2);stroke({3,10},{12,10},2);block(11,4,2,6);break;
 case QuickCastle: path({{2,5},{6,8},{2,11}},1.7f);path({{8,4},{13,8},{8,12}},2.4f);break;
 case MintDies: block(2,2,12,2);block(7,4,2,4);block(4,8,8,3);block(2,13,12,1);break;
 case PatchKit: block(2,3,12,2);block(2,5,2,7);block(12,5,2,7);block(2,12,12,2);block(7,6,2,5);block(6,7,4,2);break;
 case FieldCoil: curve({3,3},{3,9},{3,13},{8,13},2);curve({8,13},{13,13},{13,9},{13,3},2);break;
 case Grounding: block(7,2,2,7);block(3,8,10,2);block(5,11,6,1);block(7,13,2,1);break;
 case CrownBreaker:
  path({{2,4},{5,7},{7,3},{8,7},{6,9},{8,12},{3,12},{2,4}});
  path({{11,4},{11,7},{14,5},{13,12},{10,12}},1.8f);break;
 case PileDriver:
  block(2,2,6,3);block(4,5,2,6);path({{2,10},{5,14},{8,10}},2);
  block(10,5,4,4);path({{9,11},{12,9}},1.4f);break;
 case Counterweight:
  path({{2,4},{5,8},{11,8},{13,12}},2);block(1,8,4,4);
  path({{6,12},{10,12},{9,14}},1.5f);break;
 case StraightFlush:
  path({{2,12},{11,3}},2);path({{5,14},{14,5}},1.4f);
  block(9,2,4,2);block(12,3,2,3);break;
 case ShortReel:
  curve({2,3},{7,4},{2,10},{4,13});
  curve({14,3},{4,7},{9,15},{14,12},2);
  path({{12,7},{10,9},{12,10}},1.5f);break;
 case RivetGun: block(2,5,10,5);block(11,6,4,2);block(4,10,4,4);break;
 case BoredBarrel:
  path({{1,9},{14,9}},1.6f);block(3,4,2,4);block(3,10,2,3);
  block(8,3,2,5);block(8,10,2,4);path({{11,6},{15,9},{11,12}},1.6f);break;
 case PneumaticBolt:
  block(13,2,2,12);path({{1,8},{12,8}},2.2f);
  path({{9,4},{12,8},{9,12}},1.8f);block(3,4,2,8);break;
 case Bomb:
  loop({7.5f,9.5f},5.1f,4.5f,1.7f);block(5.5f,3.8f,4.2f,1.8f);
  curve({8,4},{8,1},{10.5f,.5f},{12.7f,2},1.5f);
  curve({4.3f,9.7f},{4.3f,8.5f},{5.1f,7.8f},{6.1f,7.6f},1.2f);break;
 case ArcLance:
  path({{2,12},{6,8}},3);path({{5,6},{8,7},{8,10}},1.7f);
  path({{8,6},{11,3},{10,7},{14,4}},1.5f);break;
 case ArcBridge:
  block(1,7,3,4);block(11,2,3,3);block(12,11,3,3);
  path({{3,8},{7,6},{6,9},{12,4}});path({{6,9},{9,9},{12,12}});break;
 case ArcFocus:
  path({{1,10},{9,7}},2);curve({9,3},{12,2.7f},{14,4},{14,6});
  curve({14,9},{14,11},{11.5f,12},{9,12});diamond(10,7,1.7f);break;
 case Counterplay: path({{3,9},{7,13},{14,4}},2);block(2,4,5,2);break;
 case Pomeranian: block(5,11,6,3);block(5,5,6,2);block(3,7,10,5);
  stroke({4,8},{4,3},2);stroke({12,8},{12,3},2);break;
 case Kukirin: loop({3.5f,12.7f},1.65f,1.65f,1.15f);loop({12.5f,12.7f},1.65f,1.65f,1.15f);block(3,10,9,2);
  stroke({11,11},{12,3},1.7f);block(9,2,5,2);break;
 case Overclock: path({{3,12},{6,5},{9,12},{13,3}},2);break;
 case BellowsBomb:
  diamond(8,9,2.4f);path({{1,4},{5,7},{2,7}});
  path({{15,4},{11,7},{14,7}});path({{5,14},{8,12},{11,14}});break;
 case PercussionFuse:
  path({{2,14},{5,11},{3,9},{6,7}},2);
  path({{5,3},{8,5},{9,1},{10,5},{14,4},{12,7},{15,9},{11,10},{11,14},{8,11}},1.5f);break;
 case SealShunt: path({{4,5},{8,2},{12,5},{12,11},{8,14},{4,11},{4,5}},1.4f);
  path({{9,4},{6,8},{10,8},{7,12}},1.25f);break;
 case BlastSpring: path({{2,11},{5,7},{7,11},{10,7},{13,11},{15,7}},1.5f);
  path({{8,5},{7,2},{10,3}},1.25f);break;
 case ChargeDie: path({{3,5},{10,5},{10,8},{3,8},{3,5}},1.5f);
  path({{7,8},{7,14},{12,14}},1.5f);break;
 case MutualDestruction:
  for(int i=0;i<8;i++){
   float a=i*Pi*.25f;
   path({{8+3*cosf(a),8+3*sinf(a)},{8+7*cosf(a),8+7*sinf(a)}},1.6f);
  }
  diamond(8,8,2);break;
 case LiveWire:
  path({{2,11},{7,4},{7,10},{14,4}},1.7f);diamond(2,11,2);diamond(14,4,2);break;
 case EnPassant:
  curve({1,13},{7,12},{12,8},{14,2},1.6f);
  path({{4,4},{9,9},{12,13}},1.4f);diamond(4,4,2);break;
 case PromotionFraud:
  path({{2,4},{5,8},{8,2},{11,8},{14,4},{12,11},{4,11},{2,4}},1.4f);block(4,13,8,2);break;
 case DivineIntervention:
  block(5,1,6,6);block(3,7,10,2);
  path({{4,11},{8,15},{12,11}},1.6f);break;
 case IllegalMove:
  block(5,1,2,5);block(5,10,2,5);
  path({{1,8},{15,8},{11,4}},1.6f);path({{15,8},{11,12}},1.6f);break;
 case LoadedDice:
  path({{2,4},{12,2},{14,12},{4,14},{2,4}},1.4f);
  for(vec2 p:{vec2(5,6),vec2(8,8),vec2(11,10),vec2(6,11),vec2(10,5)})diamond(p.x,p.y,1.15f);
  break;
 case LuckyPenny:
  curve({8,2},{0,2},{0,14},{8,14});curve({8,2},{16,2},{16,14},{8,14});
  diamond(8,8,2.7f);break;
 case CompoundInterest:
  for(int j=0;j<3;++j)block(2+5*j,11-2*j,2.5f,3+2*j);
  path({{2,8},{7,4},{9,5},{14,1},{11,1}},1.3f);break;
 case LastDeal:
  path({{8,12},{2,10},{4,3},{9,5},{8,12}},1.35f);
  path({{9,6},{13,5},{15,12},{9,14},{8,12}},1.35f);break;
 case GrandArsenal:
  for(int row=0;row<2;++row)for(int col=0;col<2;++col){
   float a=2.f+7*col,b=2.f+7*row;
   path({{a,b},{a+4,b},{a+4,b+4},{a,b+4},{a,b}});
  }break;
 // Crown relic silhouettes share the same 16-unit die as the armory, but
 // are cut from their own art. These UI-only IDs never enter saved ranks.
 case UpgradeCount+IronSigil:diamond(8,8,6);block(7,4,2,8);block(5,6,6,2);break;
 case UpgradeCount+Heartwood:
  curve({8,14},{6,12},{1.6f,8.6f},{1.7f,5.9f});
  curve({1.7f,5.9f},{1.7f,2.3f},{6,1.3f},{8,5});
  curve({8,5},{10,1.3f},{14.3f,2.3f},{14.3f,5.9f});
  curve({14.3f,5.9f},{14.4f,8.6f},{10,12},{8,14});break;
 case UpgradeCount+Lodestone:
  curve({3,3},{3,8},{2.5f,13},{8,13},2.8f);curve({8,13},{13.5f,13},{13,8},{13,3},2.8f);break;
 case UpgradeCount+ClockSpring:
  curve({3,4},{7,-.2f},{14,1.3f},{14,7});
  curve({14,7},{14,14},{3,16},{3,9});
  curve({3,9},{3,4.3f},{10.7f,4.1f},{10.2f,8.5f});
  curve({10.2f,8.5f},{10,10},{7,11},{6,9.7f});break;
 case UpgradeCount+LongStep:
  diamond(4,11,2.5f);path({{6,9},{13,2},{14,4},{12,6},{10,5}},2);break;
 case UpgradeCount+QuietBell:
  curve({2,11},{5.3f,8.4f},{3.6f,2.6f},{8,2.6f});
  curve({8,2.6f},{12.4f,2.6f},{10.7f,8.4f},{14,11});
  stroke({2,11},{14,11},1.6f);loop({8,12.9f},1.32f,1.10f,1.17f);break;
 case UpgradeCount+KingBrand:
  path({{2,4},{5,7},{8,2},{11,7},{14,4},{12,11},{4,11},{2,4}},1.65f);
  block(4,13,8,1.5f);break;
 case UpgradeCount+RedThread:
  curve({1,13},{6,7},{7.5f,2},{11,2});
  curve({11,2},{13.5f,2},{12.2f,7},{8,6});
  curve({9,4},{20,8},{8,18},{7,12},1.4f);break;
 case UpgradeCount+AmberVial:
  block(5,2,6,2);curve({6,4},{6,7.7f},{3,7.4f},{3,10.8f});
  curve({3,10.8f},{3,15},{13,15},{13,10.8f});
  curve({13,10.8f},{13,7.4f},{10,7.7f},{10,4});
  curve({5,11},{6.6f,10},{9.4f,12},{11,11},1.3f);break;
 default: block(3,6,10,4);break;
 }
}
