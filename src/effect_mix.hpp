#pragma once

// Resolve simultaneous contacts before handing them to Web Audio or the
// native mixer. Control feedback outside the simulation stays immediate.
static void outputClip(int id,float gain);
static int cuePriority(int id){
 switch(id){
  case KwietekDemandCue:case KwietekCollectionCue:case VictoryFanfareCue:
  case RookGuardCue:case RookDamageCue:case RoyalShearCue:case WhiteFreezeCue:return 4;
  case CastleCheckCue:return 4;
  case BossArriveCue:case BombBlastCue:case PinLock:
  case BellLift:case SweepDraw:case MortarLift:case GateLift:case IronTell:
  case GlassTell:case HoofTell:return 3;
  case CeilingTing:case CeilingTingAlt:case ShardPickup:case Landing:
  case CardStick:case RivetHitCue:case ArcContactCue:return 0;
  default:return 1;
 }
}
// Briefly make room in the music for nearby tells and player feedback.
static bool duckMusicFor(int id,float gain){
 return gain>=.26f&&cuePriority(id)>=3&&id!=BombBlastCue;
}
struct EffectMix {
 struct Event {int id;float gain;};
 Event events[6];
 int count=0;
 bool collecting=false;
 void add(int id,float gain){
  for(int i=0;i<count;++i)if(events[i].id==id){
   events[i].gain=std::max(events[i].gain,gain);
   return;
  }
  if(count<int(std::size(events))){events[count++]={id,gain};return;}
  auto weaker=[](Event a,Event b){
   const int x=cuePriority(a.id),y=cuePriority(b.id);
   return x==y?a.gain<b.gain:x<y;
  };
  auto& weakest=*std::min_element(events,events+count,weaker);
  if(weaker(weakest,{id,gain}))weakest={id,gain};
 }
 void flush(){
  collecting=false;
  int priority=0;
  for(int i=0;i<count;++i)priority=std::max(priority,cuePriority(events[i].id));
  for(int i=0;i<count;++i){
   const auto& e=events[i];
   float gain=e.gain;
   if(cuePriority(e.id)<priority)gain*=priority==4?.44f:priority==3?.68f:.82f;
   if(count>2&&cuePriority(e.id)<3)gain*=.78f;
   outputClip(e.id,gain);
  }
  count=0;
 }
};
static EffectMix effectMix;
static void playClip(int id,float gain){
 if(effectMix.collecting)effectMix.add(id,gain);
 else outputClip(id,gain);
}
