// Feed the poster renderer directly from the same five meshes as the atlas.
#define ROOK_BENCH
#include "../../src/app.cpp"
int main(){
 for(int i=0;i<roleCount;++i){
  auto model=pieceMesh(roleData(PieceRole(i)).actor);
  const uint32_t n=model.triangles.size()/3;
  fwrite(&n,sizeof n,1,stdout);
  for(auto index:model.triangles)
   fwrite(glm::value_ptr(model.points[index]),sizeof(float),3,stdout);
 }
}
