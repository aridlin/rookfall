#pragma once

// Each stamp is a small geometric drawing in a 16-unit square.
static void upgradeIcon(int id,float x,float y,float scale,int ink){
 auto block=[&](float a,float b,float w,float h){rect(x+a*scale,y+b*scale,w*scale,h*scale,ink);};
 auto stroke=[&](vec2 a,vec2 b,float width){
  vec2 normal=glm::normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
  auto p=[&](vec2 q){return vec3(x+q.x*scale,y+q.y*scale,0);};
  quad(ui,p(a-normal),p(a+normal),p(b+normal),p(b-normal),1,ink);
 };
 auto path=[&](std::initializer_list<vec2> points,float width=1.6f){
  for(auto p=points.begin()+1;p!=points.end();++p)stroke(*(p-1),*p,width);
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
 case Plating: stroke({3,3},{13,3},2);stroke({13,3},{12,10},2);stroke({12,10},{8,14},2);
  stroke({8,14},{4,10},2);stroke({4,10},{3,3},2);break;
 case Aftershock: stroke({8,2},{5,8},2);stroke({5,8},{11,8},2);stroke({11,8},{8,14},2);break;
 case WideSweep:
  path({{1,8},{4,4},{8,3},{12,4},{15,8}});path({{3,9},{8,6},{13,9}});
  path({{6,10},{8,14},{10,10},{6,10}},1.4f);break;
 case SplitDeck:
  block(1,2,14,2);path({{2,13},{8,5},{14,9}},1.8f);
  path({{8,5},{9,13}},1.5f);block(12,9,3,3);block(8,12,3,3);break;
 case Piercing: stroke({2,13},{13,2},1.8f);block(8,2,6,2);block(12,2,2,6);break;
 case Recovery: block(6,2,4,12);block(2,6,12,4);break;
 case SteelSpool:
  path({{1,2},{4,3},{6,10},{11,9}},1.4f);
  path({{8,6},{11,4},{14,6},{14,11},{11,13},{8,11},{8,6}},1.8f);
  block(10,8,2,2);break;
 case LongString: stroke({2,11},{13,5},1.6f);block(1,10,3,4);block(12,3,3,4);break;
 case RatchetReturn: stroke({3,10},{12,10},2);stroke({3,10},{6,7},2);stroke({3,10},{6,13},2);block(11,4,2,6);break;
 case QuickCastle: stroke({2,5},{6,8},1.7f);stroke({6,8},{2,11},1.7f);stroke({8,4},{13,8},2.4f);stroke({13,8},{8,12},2.4f);break;
 case MintDies: block(2,2,12,2);block(7,4,2,4);block(4,8,8,3);block(2,13,12,1);break;
 case PatchKit: block(2,3,12,2);block(2,5,2,7);block(12,5,2,7);block(2,12,12,2);block(7,6,2,5);block(6,7,4,2);break;
 case FieldCoil: stroke({3,3},{3,10},2);stroke({3,10},{8,13},2);stroke({8,13},{13,10},2);stroke({13,10},{13,3},2);break;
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
  path({{2,3},{5,5},{3,8},{6,10},{4,13}},1.6f);
  path({{14,3},{9,6},{8,10},{11,13},{14,12}},2);
  path({{12,7},{10,9},{12,10}},1.5f);break;
 case RivetGun: block(2,5,10,5);block(11,6,4,2);block(4,10,4,4);break;
 case BoredBarrel:
  path({{1,9},{14,9}},1.6f);block(3,4,2,4);block(3,10,2,3);
  block(8,3,2,5);block(8,10,2,4);path({{11,6},{15,9},{11,12}},1.6f);break;
 case PneumaticBolt:
  block(13,2,2,12);path({{1,8},{12,8}},2.2f);
  path({{9,4},{12,8},{9,12}},1.8f);block(3,4,2,8);break;
 case Bomb:
  path({{5,4},{10,4},{10,6},{13,9},{12,12},{10,14},{5,14},{2,11},{2,9},{5,6},{5,4}},1.7f);
  path({{8,4},{9,1},{12,2}},1.5f);block(5,8,2,2);break;
 case ArcLance:
  path({{2,12},{6,8}},3);path({{5,6},{8,7},{8,10}},1.7f);
  path({{8,6},{11,3},{10,7},{14,4}},1.5f);break;
 case ArcBridge:
  block(1,7,3,4);block(11,2,3,3);block(12,11,3,3);
  path({{3,8},{7,6},{6,9},{12,4}});path({{6,9},{9,9},{12,12}});break;
 case ArcFocus:
  path({{1,10},{9,7}},2);path({{9,3},{13,3},{14,6}});
  path({{14,9},{12,12},{9,12}});diamond(10,7,1.7f);break;
 case Counterplay: stroke({3,9},{7,13},2);stroke({7,13},{14,4},2);block(2,4,5,2);break;
 case Pomeranian: block(5,11,6,3);block(5,5,6,2);block(3,7,10,5);
  stroke({4,8},{4,3},2);stroke({12,8},{12,3},2);break;
 case Kukirin: block(2,12,3,3);block(11,12,3,3);block(3,10,9,2);
  stroke({11,11},{12,3},1.7f);block(9,2,5,2);break;
 case Overclock: stroke({3,12},{6,5},2);stroke({6,5},{9,12},2);stroke({9,12},{13,3},2);break;
 case BellowsBomb:
  diamond(8,9,2.4f);path({{1,4},{5,7},{2,7}});
  path({{15,4},{11,7},{14,7}});path({{5,14},{8,12},{11,14}});break;
 case PercussionFuse:
  path({{2,14},{5,11},{3,9},{6,7}},2);
  path({{5,3},{8,5},{9,1},{10,5},{14,4},{12,7},{15,9},{11,10},{11,14},{8,11}},1.5f);break;
 case GrandArsenal:
  for(int row=0;row<2;++row)for(int col=0;col<2;++col){
   float a=2.f+7*col,b=2.f+7*row;
   path({{a,b},{a+4,b},{a+4,b+4},{a,b+4},{a,b}});
  }break;
 // Crown relic silhouettes share the same 16-unit die as the armory, but
 // are cut from their own art. These UI-only IDs never enter saved ranks.
 case UpgradeCount+IronSigil:diamond(8,8,6);block(7,4,2,8);block(5,6,6,2);break;
 case UpgradeCount+Heartwood:
  path({{8,14},{2,7},{2,4},{5,2},{8,5},{11,2},{14,4},{14,7},{8,14}});
  path({{5,7},{8,10},{11,7}},1.3f);break;
 case UpgradeCount+Lodestone:
  path({{2,3},{2,9},{5,13},{10,13},{13,9},{13,3}},2.8f);block(4,2,2,3);block(10,2,2,3);break;
 case UpgradeCount+ClockSpring:
  path({{3,4},{10,2},{14,6},{13,11},{8,14},{3,11},{3,7},{7,5},{10,7},{9,10},{6,10}});break;
 case UpgradeCount+LongStep:
  diamond(4,11,2.5f);path({{6,9},{13,2},{14,4},{12,6},{10,5}},2);break;
 case UpgradeCount+QuietBell:
  path({{2,11},{4,8},{5,4},{8,2},{11,4},{12,8},{14,11},{2,11}});block(6,13,4,1.5f);break;
 case UpgradeCount+KingBrand:
  path({{2,4},{5,7},{8,2},{11,7},{14,4},{12,11},{4,11},{2,4}});block(4,13,8,1.5f);break;
 case UpgradeCount+RedThread:
  path({{1,13},{7,3},{11,2},{12,4},{11,6},{8,6}},1.6f);
  path({{9,4},{14,8},{12,13},{8,14},{7,12}},1.4f);break;
 case UpgradeCount+AmberVial:
  block(5,2,6,2);path({{6,4},{6,6},{3,9},{3,13},{13,13},{13,9},{10,6},{10,4}});block(5,10,6,2);break;
 default: block(3,6,10,4);break;
 }
}
