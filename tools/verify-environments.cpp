// Build like the other EGL capture tools. Run with an isolated XDG_DATA_HOME.
// Compare the optimized dungeon against a full draw of the same mesh.
#define ROOK_BENCH
#include "../src/app.cpp"
#include "capture-context.hpp"

int main(){
 constexpr int w=416,h=234;
 if(!captureContext(w,h))return 1;
 resizeGame(w,h);initGame();usePalette();
 glViewport(0,0,w,h);
 glEnable(GL_DEPTH_TEST);
 glClearColor(1,0,1,1);
 std::vector<uint32_t> reference(w*h),actual(w*h);
 int views=0,bad=0,peak=0;
 long long submitted=0,full=0;
 for(unsigned seed:{717u,4051u}){
  start(Hammer,seed);
  for(int i=1;i<=14;++i){
   if(i>1)advanceFloor(i==11?Route::Foundry:i==12?Route::Archive:i==13?Route::Subbasement:i==14?Route::Treasury:Route::Regular);
   resetEnemyDoors();
   auto floor=dungeon.floor;
   createMap();
   if(floor!=dungeon.floor||architecture::spans.empty())return 2;
   for(int sample=0;sample<12;++sample){
    auto cell=dungeon.rooms[sample%9].center;
    if(sample>=9){
     int k=(sample*17+i*61)%Dungeon::area;
     for(int j=0;j<Dungeon::area;++j,k=(k+1)%Dungeon::area)
      if(dungeon.floor[k]&&dungeon.roomAt[k]<0){cell={k%Dungeon::side,k/Dungeon::side};break;}
    }
    g.x=Dungeon::center(cell.x)+.26f*sinf(sample);
    g.z=Dungeon::center(cell.z)+.23f*cosf(sample);
    rig.reset();
    vec3 eye=rig.lens();
    float aspect=sample%4==0?.63f:sample%4==1?2.36f:16.f/9;
    const auto vp=rig.matrix(aspect);
    auto capture=[&](bool optimize,std::vector<uint32_t>& pixels){
     glEnable(GL_CULL_FACE);
     glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
     drawDungeonMap(vp,eye,optimize);
     glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    };
    capture(false,reference);capture(true,actual);
    if(glGetError()!=GL_NO_ERROR||architecture::indices.empty())return 3;
    full+=architecture::vertexCount;
    submitted+=architecture::indices.size();
    int diff=0,holes=0;
    for(int k=0;k<w*h;k++){
     diff+=reference[k]!=actual[k];
     holes+=actual[k]==0xffff00ffu;
    }
    peak=std::max(peak,diff);
    if(diff||holes){
     fprintf(stderr,"%u F%d sample %d: %d mismatches, %d clear pixels\n",seed,i,sample,diff,holes);
     ++bad;
    }
    ++views;
   }
  }
 }
 printf("%d views, %d failed, peak difference %d px, %.1f%% of environment triangles submitted.\n",
        views,bad,peak,100.*submitted/full);
 return bad?4:0;
}
