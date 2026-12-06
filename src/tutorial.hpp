#pragma once

enum Lesson : unsigned { SealLesson=1u, DodgeLesson=2u, FindLesson=4u };
static constexpr unsigned lessonMask=SealLesson|DodgeLesson|FindLesson;
static unsigned learnedCues=0;
struct DodgeLessonState {bool tracking=false,escaped=false;int hits=0;};
static DodgeLessonState dodgeLesson;
static bool needsLesson(Lesson id){return !sandboxRun&&!coopActive&&(learnedCues&id)==0;}
static void finishLesson(Lesson id){
 if(!needsLesson(id))return;
 learnedCues|=id;savePrefs();
}
static bool markedByBoss(Dungeon::Cell at){
 return std::any_of(court.target.begin(),court.target.end(),[at](Dungeon::Cell marked){return marked.x==at.x&&marked.z==at.z;});
}
static void stepLessons(int oldSeals){
 if(court.seals>oldSeals)finishLesson(SealLesson);
 if(!needsLesson(DodgeLesson)||!court.summoned||court.defeated){dodgeLesson={};return;}
 if(court.warning>0||court.strike>0){
  bool threatened=markedByBoss(Dungeon::cell(g.x,g.z));
  if(!dodgeLesson.tracking&&court.warning>0&&threatened)dodgeLesson={true,false,court.hits};
  if(dodgeLesson.tracking)dodgeLesson.escaped=!threatened;
 }else if(dodgeLesson.tracking){
  if(dodgeLesson.escaped&&dodgeLesson.hits==court.hits){
   finishLesson(DodgeLesson);
   emitBurst(BurstKind::Check,g.x,.47f,g.z);
  }
  dodgeLesson={};
 }
}
static const Drop* firstLessonSeal(){
 if(!needsLesson(SealLesson))return nullptr;
 const Drop* best=nullptr;
 int distance=Dungeon::area;
 for(const auto& drop:drops){
  if(drop.type!=Loot::Seal||drop.age<.20f)continue;
  auto at=Dungeon::cell(drop.x,drop.z);
  if(!dungeon.open(at.x,at.z))continue;
  const int flow=dungeon.distance[Dungeon::index(at.x,at.z)];
  if(flow>=0&&flow<distance){distance=flow;best=&drop;}
 }
 return best;
}
static vec2 suggestedDodge(){
 vec2 rook(g.x,g.z),best=rook;
 if(!needsLesson(DodgeLesson)||court.warning<=0)return best;
 auto origin=Dungeon::cell(rook.x,rook.y);
 if(!markedByBoss(origin))return best;
 const auto& boss=units[kingSlot];
 float score=100.f;
 for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){
  Dungeon::Cell at{origin.x+dx,origin.z+dz};
  if(!dungeon.open(at.x,at.z)||markedByBoss(at))continue;
  vec2 goal(Dungeon::center(at.x),Dungeon::center(at.z));
  float cost=glm::distance(goal,rook);
  if(glm::distance(goal,vec2(boss.x,boss.z))<1.38f)cost+=1.2f;
  if(cost>=score||!dungeon.clear(rook.x,rook.y,goal.x,goal.y,.35f))continue;
  best=goal;score=cost;
 }
 return best;
}
