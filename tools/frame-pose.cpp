// Linux EGL diagnostic. Compile with -I pointing at the game revision under test.
#define ROOK_BENCH
#include "src/app.cpp"
#include "capture-context.hpp"
#include <sys/resource.h>
#include <time.h>

static double wallMilliseconds(){
 return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static double threadMilliseconds(){
 timespec now{};
 clock_gettime(CLOCK_THREAD_CPUTIME_ID,&now);
 return now.tv_sec*1000.0+now.tv_nsec*1e-6;
}
int main(int argc,char** argv){
 if(argc!=2){std::fprintf(stderr,"Usage: frame-pose output.csv\n");return 1;}
 constexpr int width=1280,height=720;
 if(!captureContext(width,height))return 2;
 std::ofstream out(argv[1]);if(!out)return 3;
 resizeGame(width,height);initGame();start(Hammer,707);rig.reset();show(Screen::Play);sound=false;
 g.inv=0;g.level=2;g.xp=1;g.goal=5;g.phase=5;g.clock=5;
 g.heading=g.dirX=0;g.dirZ=1;court.arrival=0;
 for(int i=0;i<6;++i){
  auto& unit=units[i];unit={};unit.kind=i%4;unit.hp=unit.maxHp=2;
  unit.x=(i%3-1)*.84f;unit.z=1.2f+.62f*(i/3);
 }
 out<<"frame,impact,submit_wall,submit_cpu,wait_wall,wait_cpu,voluntary,involuntary,triangles,ui_indices,draws\n";
 for(int frame=0;frame<384;++frame){
  const int phase=frame%16;
  if(phase==0)resetHit();
  flashAge=phase/60.f;
  hammerContact[0]={{g.x,.68f,g.z+1.6f},{0,1},flashAge,unsigned(frame/16+1),false,phase==0};
  worldUploadNeeded=true;
  rusage before{},after{};
  getrusage(RUSAGE_THREAD,&before);
  const double start=wallMilliseconds(),startCPU=threadMilliseconds();
  render();
  const double submitted=wallMilliseconds(),submitCPU=threadMilliseconds();
  glFinish();
  const double complete=wallMilliseconds(),completeCPU=threadMilliseconds();
  getrusage(RUSAGE_THREAD,&after);
  if(frame<64)continue;
  out<<frame-64<<','<<(flashAge<.082f)<<','<<submitted-start<<','<<submitCPU-startCPU<<','
     <<complete-submitted<<','<<completeCPU-submitCPU<<','<<after.ru_nvcsw-before.ru_nvcsw<<','
     <<after.ru_nivcsw-before.ru_nivcsw<<','<<perf.triangles<<','<<uiIndices.size()<<','<<perf.calls<<'\n';
 }
 return out.good()&&glGetError()==GL_NO_ERROR?0:4;
}
