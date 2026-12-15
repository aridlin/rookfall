#define ROOK_BENCH
#include "../src/app.cpp"
#include <cassert>

// Exercise real menu layout and the generated turntable without a GPU.
int main(){
 sound=false;
 auto sheet=generateChessAtlas(makeFractureMask());
 for(int slot=0;slot<coverActors;slot++){
  int base=-1;
  for(int view=0;view<views;view++){
   int frame=slot*views+view,tile=overheadBase+frame;
   const auto& b=spriteBounds[coverBase+frame];
   assert(b.left>0&&b.top>0&&b.right<tileSize&&b.bottom<tileSize);
   assert(b.right-b.left>=48&&b.bottom-b.top>=68);
   if(base<0)base=b.bottom;
   assert(std::abs(base-int(b.bottom))<=1);
   int pixel=(tile/atlasColumns*tileSize+b.bottom-2)*atlasColumns*tileSize+tile%atlasColumns*tileSize+tileSize/2;
   assert(sheet[pixel*3]!=0);
  }
 }
 start(Hammer,117);
 auto save=captureRun();
 show(Screen::Title,1);screenAge=1.5f;
 for(bool resume:{false,true})for(bool extra:{false,true})for(language=0;language<4;language++){
  savedRun=resume?save:Bytes{};sandboxShortcut=extra;
  for(auto screenSize:{vec2(320,480),vec2(390,844),vec2(640,640),vec2(1024,768),vec2(1920,1080),vec2(2560,1080)}){
   resizeGame(screenSize.x,screenSize.y);
   for(int role=0;role<roleCount;role++){
    chosenRole=PieceRole(role);
    clearUi();buttons.clear();title();
    assert(buttons.size()==size_t(titleFocusCount-int(resume)-int(!extra)));
    for(auto a:buttons){
     assert(a.x>=0&&a.x+a.w<=uw+.001f&&a.y>=0&&a.y+a.h<=uh+.001f&&a.w>0&&a.h>=24);
     for(auto b:buttons)if(a.id!=b.id)
      assert(a.x+a.w<=b.x+.001f||b.x+b.w<=a.x+.001f||a.y+a.h<=b.y+.001f||b.y+b.h<=a.y+.001f);
     if(a.id!=titlePiece)continue;
     auto click=[&](float x){
      for(int phase:{0,2})pointer(phase,x/uw,(a.y+12)/uh,false);
     };
     click(a.x+12);assert(int(chosenRole)==(role+roleCount-1)%roleCount);
     click(a.x+a.w-12);assert(int(chosenRole)==role);
    }
   }
  }
 }
 puts("96 grounded angles and 480 title layouts passed, including reverse and forward selection.");
}
