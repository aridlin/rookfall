// Build with the same flags as verify-hammer. Use an isolated XDG_DATA_HOME.
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <cassert>

static void checkPoses(){
 start(Hammer,717);
 g.serial=1;g.dirX=1;g.dirZ=0;spriteRight={1,0,0};
 auto sample=[](float phase){
  g.phase=phase;
  return combatMotion::fighter(false,{});
 };
 assert(sample(.15f).shift.x<0&&sample(.23f).shift.x>0);
 assert(sample(.72f).shift==vec3(0));
 Unit u{};u.hp=u.maxHp=3;u.kind=2;u.ax=1;
 u.wind=enemyWind(2,false,false)*.24f;
 assert(combatMotion::opponent(u,0).shift.x<0);
 u.wind=0;u.burst=enemyBurst(2,false,false)*.7f;
 assert(combatMotion::opponent(u,0).shift.x>0);
 Mesh streaks;combatMotion::skid(streaks,u,{});
 assert(!streaks.empty());
 for(auto& v:streaks)assert(v.p.x<=0);
 for(int kind:{SweeperKind,MortarKind,BellKind}){
  u.kind=kind;
  u.burst=variantAttack(kind).flash;
  auto release=combatMotion::opponent(u,0);
  assert(release.press!=0||release.shift!=vec3(0));
 }
 accessibilityMode=true;
 assert(sample(.23f).shift==vec3(0)&&combatMotion::opponent(u,0).press==0);
 accessibilityMode=false;
}

static void checkEntrances(){
 for(int floor=1;floor<=5;++floor){
  if(floor>1)advanceFloor();
  dungeon.updateFlow(g.x,g.z);rig.reset();
  for(int hz:{10,30,60,120}){
   resetBursts();summonKing();
   Unit& king=units[kingSlot];
   const float health=king.hp;
   Mesh mesh;
   int ticks=0;
   while(king.wait>0){
    assert(++ticks<=int(royalEntryTime*hz)+2);
    assert(king.hp==health);
    const mat4 view=rig.matrix(ticks%2==0?.58f:2.33f);
    const auto crop=royalEntrance::frame(view,king);
    for(int col=0;col<4;col++)for(int row=0;row<4;row++)assert(std::isfinite(crop[col][row]));
    mesh.clear();royalPiece(mesh,king);
    assert(mesh.size()&&mesh.size()%3==0);
    for(auto& v:mesh)assert(std::isfinite(glm::length(v.p)));
    stepKing(king,1.f/hz,true,5,{g.x,g.z});
   }
   assert(nextBlow==1);
   mat4 view=rig.matrix(1.7f);
   assert(royalEntrance::frame(view,king)==view);
   assert(std::abs(float(ticks)/hz-royalEntryTime)<=1.01f/hz);
  }
 }
}

static void checkBreaks(){
 using namespace architecture;
 start(Hammer,717);resetEnemyDoors();createMap();
 auto& parts=architecture::mechanisms;
 auto window=std::find_if(parts.begin(),parts.end(),[](const Moving& item){
  if(item.kind!=Motion::Window||item.size<.6f)return false;
  vec3 n(-item.axis.z,0,item.axis.x);
  vec3 p=item.center+n*3.f;
  return dungeon.clear(p.x,p.z,item.center.x+n.x*.55f,item.center.z+n.z*.55f,.03f);
 });
 assert(window!=parts.end());
 const auto index=window-parts.begin();
 vec3 n(-window->axis.z,0,window->axis.x);
 vec3 target=window->center+vec3(0,1.1f,0),eye=target+n*3.f;
 vec2 impact(target.x+n.x*1.12f,target.z+n.z*1.12f);
 g.x=eye.x;g.z=eye.z;
 auto oldFloor=dungeon.floor;
 mat4 vp=glm::perspective(glm::radians(65.f),1.6f,.06f,56.f)*glm::lookAt(eye,target,vec3(0,1,0));
 auto picture=[&](){
  glEnable(GL_DEPTH_TEST);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  drawDungeonMap(vp,eye,false);
  std::vector<uint32_t> pixels(320*200);
  glReadPixels(0,0,320,200,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  assert(glGetError()==GL_NO_ERROR);
  return pixels;
 };
 auto before=picture();
 updateBreaks();
 breakNear(impact-vec2(n.x,n.z)*1.6f,2,0);
 assert(!window->broken);
 hitScenery(impact,1.71f,true);
 updateBreaks();
 assert(window->broken&&glassSound&&dungeon.floor==oldFloor);
 assert(before!=picture());
 float when=window->brokenAt;
 g.clock+=.25f;
 hitScenery(impact,1.71f,true);updateBreaks();
 assert(window->brokenAt==when&&!glassSound);
 auto after=picture();
 resetBursts();build(FloorTheme::Gallery);upload();
 assert(!parts[index].broken);
 updateBreaks();
 assert(parts[index].broken&&!glassSound&&picture()==after);
 const unsigned gameState=rng;
 Mesh first,second;
 animate(first,ViewVolume(vp),eye);animate(second,ViewVolume(vp),eye);
 assert(!first.empty()&&first.size()==second.size()&&rng==gameState);
 for(size_t i=0;i<first.size();i++)assert(first[i].p==second[i].p);
 for(int i=0;i<64;i++)strikeFloor(impact,.6f);
 assert(nextBlow==64);updateBreaks();assert(processedBlows==64);
 advanceFloor();resetEnemyDoors();createMap();updateBreaks();
 assert(nextBlow==0&&std::none_of(parts.begin(),parts.end(),[](const Moving& p){return p.broken;}));
}
int main(){
 if(!captureContext(320,200))return 1;
 resizeGame(320,200);initGame();usePalette();glViewport(0,0,320,200);
 checkPoses();checkEntrances();checkBreaks();
 puts("Attack poses, skid direction, reduced motion, boss clocks, pane damage, restore, floor reset and repeat draws passed.");
}
