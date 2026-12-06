#pragma once

// Each stamp is a small geometric drawing in a 16-unit square.
static void upgradeIcon(int id,float x,float y,float scale,int ink){
 auto block=[&](float a,float b,float w,float h){rect(x+a*scale,y+b*scale,w*scale,h*scale,ink);};
 auto stroke=[&](vec2 a,vec2 b,float width){
  vec2 normal=glm::normalize(vec2(a.y-b.y,b.x-a.x))*width*.5f;
  auto p=[&](vec2 q){return vec3(x+q.x*scale,y+q.y*scale,0);};
  quad(ui,p(a-normal),p(a+normal),p(b+normal),p(b-normal),1,ink);
 };
 switch(id){
 case Hammer: block(2,2,12,5);block(7,7,3,7);break;
 case Chair: block(4,2,2,12);block(5,7,7,2);block(10,9,2,5);break;
 case Cards: block(3,3,10,1);block(3,4,1,9);block(12,4,1,9);block(3,12,10,1);
  stroke({6,8},{8,6},1.6f);stroke({8,6},{10,8},1.6f);stroke({10,8},{8,10},1.6f);stroke({8,10},{6,8},1.6f);break;
 case Boots: block(5,2,5,8);block(2,8,8,3);block(2,12,12,2);break;
 case Spring: for(int i=1;i<5;i++)stroke({4,(float)(i*3)},{12,float(i*3-2)},1.4f);break;
 case Plating: stroke({3,3},{13,3},2);stroke({13,3},{12,10},2);stroke({12,10},{8,14},2);
  stroke({8,14},{4,10},2);stroke({4,10},{3,3},2);break;
 case Aftershock: stroke({8,2},{5,8},2);stroke({5,8},{11,8},2);stroke({11,8},{8,14},2);break;
 case WideSweep: stroke({2,10},{8,4},2);stroke({8,4},{14,10},2);block(7,4,2,10);break;
 case SplitDeck: block(2,3,4,10);block(7,5,3,9);block(11,3,3,10);break;
 case Piercing: stroke({2,13},{13,2},1.8f);block(8,2,6,2);block(12,2,2,6);break;
 case Recovery: block(6,2,4,12);block(2,6,12,4);break;
 case SteelSpool: block(3,3,3,10);block(10,3,3,10);block(6,7,4,2);break;
 case LongString: stroke({2,11},{13,5},1.6f);block(1,10,3,4);block(12,3,3,4);break;
 case RatchetReturn: stroke({3,10},{12,10},2);stroke({3,10},{6,7},2);stroke({3,10},{6,13},2);block(11,4,2,6);break;
 case QuickCastle: stroke({2,5},{6,8},1.7f);stroke({6,8},{2,11},1.7f);stroke({8,4},{13,8},2.4f);stroke({13,8},{8,12},2.4f);break;
 case MintDies: block(2,2,12,2);block(7,4,2,4);block(4,8,8,3);block(2,13,12,1);break;
 case PatchKit: block(2,3,12,2);block(2,5,2,7);block(12,5,2,7);block(2,12,12,2);block(7,6,2,5);block(6,7,4,2);break;
 case FieldCoil: stroke({3,3},{3,10},2);stroke({3,10},{8,13},2);stroke({8,13},{13,10},2);stroke({13,10},{13,3},2);break;
 case Grounding: block(7,2,2,7);block(3,8,10,2);block(5,11,6,1);block(7,13,2,1);break;
 case CrownBreaker: block(2,11,12,2);stroke({2,10},{2,4},2);stroke({2,4},{5,7},1.5f);
  stroke({5,7},{8,3},1.5f);stroke({8,3},{11,7},1.5f);stroke({11,7},{14,4},1.5f);stroke({14,4},{14,10},2);break;
 case PileDriver: block(6,2,4,8);block(3,9,10,2);block(1,13,14,2);break;
 case Counterweight: block(2,7,12,2);block(7,3,2,10);block(2,9,4,4);block(11,5,3,2);break;
 case StraightFlush: block(4,2,8,2);block(4,12,8,2);block(4,4,1,8);block(11,4,1,8);block(7,6,2,4);break;
 case ShortReel: block(3,4,4,8);block(9,4,4,8);block(6,7,4,2);break;
 case RivetGun: block(2,5,10,5);block(11,6,4,2);block(4,10,4,4);break;
 case BoredBarrel: stroke({2,8},{14,8},1.6f);block(4,5,2,6);block(8,5,2,6);block(12,5,2,6);break;
 case PneumaticBolt: block(2,7,9,3);stroke({10,4},{14,8},2);stroke({14,8},{10,12},2);break;
 case Bomb:block(5,5,6,7);block(4,7,8,4);stroke({8,5},{10,2},1.7f);break;
 case ArcLance:case ArcBridge:case ArcFocus:
  block(2,7,5,3);stroke({7,8},{10,4},1.6f);stroke({10,4},{11,8},1.6f);stroke({11,8},{14,5},1.6f);
  if(id==ArcBridge)stroke({11,8},{14,12},1.6f);
  if(id==ArcFocus)block(13,2,2,2);
  break;
 case Counterplay: stroke({3,9},{7,13},2);stroke({7,13},{14,4},2);block(2,4,5,2);break;
 case Pomeranian: block(5,11,6,3);block(5,5,6,2);block(3,7,10,5);
  stroke({4,8},{4,3},2);stroke({12,8},{12,3},2);break;
 case Kukirin: block(2,12,3,3);block(11,12,3,3);block(3,10,9,2);
  stroke({11,11},{12,3},1.7f);block(9,2,5,2);break;
 case Overclock: stroke({3,12},{6,5},2);stroke({6,5},{9,12},2);stroke({9,12},{13,3},2);break;
 default: block(3,6,10,4);break;
 }
}
