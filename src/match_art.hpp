#pragma once

// Low-sided, shaded geometry shared by the chess towers and duel pieces.
static Mesh matchPieceModel(int kind,int theme){
 Mesh mesh;
 constexpr int segments=12;
 int trim=theme?6:7;
 float body=theme?.74f:.23f;
 const auto& circle=unitCircle(segments);
 auto lathe=[&](std::initializer_list<Section> sections,float tone){
  auto previous=sections.begin();
  for(auto current=previous+1;current!=sections.end();++current,++previous)
   for(int i=0;i<segments;++i){
    const auto& a=circle[i];const auto& b=circle[i+1];
    quad(mesh,{a.x*previous->r,previous->h,a.y*previous->r},
              {b.x*previous->r,previous->h,b.y*previous->r},
              {b.x*current->r,current->h,b.y*current->r},
              {a.x*current->r,current->h,a.y*current->r},tone*a.shade,8);
   }
 };
 lathe({{0,0},{.29f,0},{.34f,.050f},{.32f,.11f},{.25f,.135f}},body);
 tube(mesh,{0,.113f,0},{0,.151f,0},.252f,.24f,segments,1,trim);
 lathe({{.24f,.15f},{.15f,.213f},{.119f,.38f},{.14f,.51f},{.198f,.55f},{.16f,.60f}},body);
 if(kind==0)lathe({{.12f,.58f},{.18f,.66f},{.165f,.76f},{.105f,.82f},{0,.84f}},body);
 if(kind==1){
  lathe({{.13f,.58f},{.18f,.68f},{.15f,.78f},{.078f,.89f},{0,.94f}},body);
  mat4 slit=glm::rotate(mat4(1),-.48f,vec3(0,0,1));
  slit=glm::translate(mat4(1),vec3(.32f,.10f,.13f))*slit;
  box(mesh,{.01f,.69f,0},{.035f,.19f,.032f},1,trim,slit);
 }
 if(kind==2){
  lathe({{.14f,.58f},{.23f,.65f},{.23f,.77f},{.16f,.77f},{.16f,.69f},{0,.69f}},body);
  for(int i=0;i<6;++i){
   const auto pose=glm::rotate(mat4(1),i*2*Pi/6,vec3(0,1,0));
   box(mesh,{0,.815f,.195f},{.13f,.105f,.082f},body,8,pose);
  }
 }
 if(kind==3){
  const vec2 outline[]={{-.12f,.55f},{-.14f,.82f},{-.045f,.97f},{.047f,.93f},
   {.14f,.84f},{.24f,.73f},{.18f,.66f},{.06f,.70f},{.052f,.56f}};
  const vec2 origin(.027f,.73f);
  for(size_t i=0;i<std::size(outline);++i){
   vec2 a=outline[i],b=outline[(i+1)%std::size(outline)];
   tri(mesh,{-.094f,origin.y,origin.x},{-.094f,a.y,a.x},{-.094f,b.y,b.x},body*.74f,8);
   tri(mesh,{.094f,origin.y,origin.x},{.094f,a.y,a.x},{.094f,b.y,b.x},body,8);
   quad(mesh,{-.094f,a.y,a.x},{.094f,a.y,a.x},{.094f,b.y,b.x},{-.094f,b.y,b.x},body*.83f,8);
  }
  for(float side:{-.096f,.096f})box(mesh,{side,.843f,.067f},{.012f,.026f,.027f},1,trim);
 }
 if(kind==4){
  lathe({{.14f,.58f},{.17f,.68f},{.24f,.79f},{.17f,.80f},{.14f,.71f},{0,.71f}},body);
  for(int i=0;i<7;++i){
   float angle=i*2*Pi/7;
   vec3 crown(.20f*cosf(angle),.78f,.20f*sinf(angle));
   tube(mesh,crown,crown*vec3(1.13f,1,1.13f)+vec3(0,.136f,0),.052f,0,5,body,8);
  }
 }
 if(kind==5){
  lathe({{.14f,.58f},{.20f,.69f},{.15f,.78f},{.13f,.85f},{0,.85f}},body);
  box(mesh,{0,.905f,0},{.071f,.17f,.073f},body,8);
  box(mesh,{0,.930f,0},{.218f,.066f,.079f},1,trim);
 }
 return mesh;
}
static void matchPiece(Mesh& mesh,vec3 origin,int kind,int side,float yaw,float size=1.f,bool hit=false){
 static const auto models=[]{
  std::array<std::array<Mesh,6>,2> all;
  for(int team=0;team<2;++team)for(int piece=0;piece<6;++piece)all[team][piece]=matchPieceModel(piece,team);
  return all;
 }();
 float c=cosf(yaw),s=sinf(yaw);
 for(auto vertex:models[side][kind]){
  vec3 p=vertex.p*size;
  vertex.p=origin+vec3(p.x*c+p.z*s,p.y,p.z*c-p.x*s);
  if(hit&&vertex.kind==8){vertex.kind=6;vertex.tone=1;}
  mesh.push_back(vertex);
 }
}
static void matchViewport(float x,float y,float width,float height){
 glViewport(int(x*fw/uw),int((uh-y-height)*fh/uh),int(width*fw/uw),int(height*fh/uh));
}
static void drawMatchScene(const mat4& vp,const Mesh& mesh,float x,float y,float w,float h){
 matchViewport(x,y,w,h);
 glEnable(GL_DEPTH_TEST);
 useFlatInk(vp);drawMesh(1,mesh);
 glDisable(GL_DEPTH_TEST);glViewport(0,0,fw,fh);
}
