// Orthographic view atlas. Coordinates follow the profile.svg construction drawing.
struct Section {float r,h;};
struct AtlasMesh {
 std::vector<vec3> points;
 std::vector<uint16_t> triangles;
 std::vector<unsigned char> inks;
 size_t latheEnd=0;
};
static AtlasMesh pomeranianMesh(){
 AtlasMesh atlas;
 constexpr unsigned char fur=0,ruff=247,shade=165,ink=5,accent=254;
 auto face=[&](uint16_t a,uint16_t b,uint16_t c,unsigned char pigment){
  atlas.triangles.insert(atlas.triangles.end(),{a,b,c});
  atlas.inks.push_back(pigment);
 };
 auto ellipsoid=[&](vec3 at,vec3 size,unsigned char pigment,int segments=12,int rows=6){
  const auto& circle=unitCircle(segments);
  uint16_t start=uint16_t(atlas.points.size());
  for(int row=0;row<=rows;++row){
   float angle=Pi*row/rows;
   for(int j=0;j<segments;++j)
    atlas.points.push_back(at+size*vec3(sinf(angle)*circle[j].x,cosf(angle),sinf(angle)*circle[j].y));
  }
  for(int row=0;row<rows;++row)for(int j=0;j<segments;++j){
   uint16_t a=start+row*segments+j,b=start+row*segments+(j+1)%segments;
   face(a,b,a+segments,pigment);face(b,b+segments,a+segments,pigment);
  }
 };
 // Short legs beneath the ruff, wedge muzzle, small upright ears and
 // a plume that curls forward over the back are distinct from any angle.
 for(float sign:{-1.f,1.f}){
  ellipsoid({sign*8,6,9},{4.3f,6,4.7f},shade,8,4);
  ellipsoid({sign*8,6,-13},{4.4f,6,4.9f},fur,8,4);
 }
 ellipsoid({0,15,-5},{13,11,21},fur);
 ellipsoid({0,21,10},{15,15,12},ruff,10,5);
 ellipsoid({0,28,11},{11.7f,6,10.5f},accent);
 ellipsoid({0,33,15},{13,10,11},fur);
 for(float side:{-1.f,1.f}){
  uint16_t a=uint16_t(atlas.points.size());
  atlas.points.insert(atlas.points.end(),{{side*3,37,19},{side*12,36,17},{side*8,37,10},{side*9,49,13}});
  face(a,a+1,a+3,shade);face(a+1,a+2,a+3,fur);face(a+2,a,a+3,fur);
  ellipsoid({side*7.7f,34.8f,23.1f},{2.1f,2.4f,2.15f},ink,8,4);
 }
 ellipsoid({0,28.5f,24},{7,4.8f,6.6f},ruff);
 ellipsoid({0,29.3f,29.5f},{3.6f,2.45f,2.25f},ink,8,4);
 ellipsoid({1,24,-23},{7.4f,11,8.2f},fur,10,5);
 ellipsoid({2,33,-19},{8.5f,8,10},ruff,10,5);
 ellipsoid({4,34,-10},{7.2f,6,8.4f},fur,10,5);
 return atlas;
}
static AtlasMesh kingerMesh(){
 Mesh model;
 // Build the fan skin from solid sections, including the king crown and ermine.
 tube(model,{0,1,0},{0,8,0},26,24,16,.20f,8);
 tube(model,{0,8,0},{0,45,0},24,13,16,1,6);
 tube(model,{0,39,0},{0,46,0},15,14,16,1,5);
 tube(model,{0,46,0},{0,64,0},9,11,14,.86f,8);
 tube(model,{0,64,0},{0,73,0},11,8,14,1,5);
 box(model,{0,80,0},{6,20,7},1,5);box(model,{0,83,0},{17,6,7},1,5);
 box(model,{0,24,20.2f},{5.3f,31,2.1f},1,5,glm::rotate(mat4(1),-.12f,vec3(1,0,0)));
 for(int i=0;i<8;i++){
  const float angle=i*Pi*.25f;
  box(model,{13.95f*cosf(angle),42.2f,13.95f*sinf(angle)},{2.5f,1.9f,2.4f},1,7);
 }
 for(int i=0;i<5;++i)box(model,{i%2?1.2f:-1.1f,10.f+6.f*i,22.9f-i*.87f},{1.6f,2.f,1.f},1,7);
 for(float side:{-1.f,1.f}){
  const vec3 eye(side*6.6f,63.f+(side>0?3.f:-.5f),9.2f);
  tube(model,eye,eye+vec3(0,0,4.7f),5.65f,4.4f,11,1,5);
  tube(model,eye+vec3(side*.7f,-.5f,4.60f),eye+vec3(side*.7f,-.5f,5.25f),2.65f,2.05f,10,1,7);
 }
 AtlasMesh atlas;
 atlas.points.reserve(model.size());atlas.triangles.reserve(model.size());atlas.inks.reserve(model.size()/3);
 for(size_t i=0;i<model.size();++i){
  const auto& v=model[i];
  atlas.triangles.push_back(uint16_t(i));atlas.points.push_back(v.p);
  if(i%3==0)atlas.inks.push_back(v.kind==6?254:v.kind==7?5:v.kind==5?255:178);
 }
 return atlas;
}

static AtlasMesh pieceMesh(int type){
    if(type==4)return pomeranianMesh();
    if(type==5)return kingerMesh();
    const bool rook=type==rookAtlasActor||type==sentryAtlasActor;
    Mesh m;
    std::vector<Section> profile={{0,0},{25,0},{26,3},{25,7},{21,8},{21,11},{17,13}};
    for(int j=1;j<=16;j++){float t=j/16.f,u=1-t;
        profile.push_back({17*u*u+14*u*t+8*t*t,13*u*u+60*u*t+47*t*t});}
    for(Section s: {Section{13,48},{14,51},{10,54}})profile.push_back(s);
    if(type==3){profile.resize(7);profile.push_back({16,16});profile.push_back({0,16});}
    else if(type==7){
        for(Section s:{Section{9,57},{17,61},{16,64},{10,66},{5,72},{3,78},{0,79}})profile.push_back(s);
    }
    else if(rook){for(Section s:{Section{18,56},{18,65},{0,65}})profile.push_back(s);}
    else if(type==1){for(Section s:{Section{6,55},{11,61},{12,66},{10,72},{3,81},{0,84}})profile.push_back(s);}
    else for(int j=0;j<=20;j++){float a=-1.05f+(Pi/2+1.05f)*j/20;profile.push_back({12*cosf(a),65+12*sinf(a)});}
    AtlasMesh atlas;
    constexpr int segments=48,stride=segments+1;
    atlas.points.reserve(profile.size()*stride);
    atlas.triangles.reserve((profile.size()-1)*segments*6);
    const auto& circle=unitCircle(segments);
    for(const auto& section:profile)for(int k=0;k<=segments;k++)
        atlas.points.emplace_back(section.r*circle[k].x,section.h,section.r*circle[k].y);
    for(unsigned row=1;row<profile.size();row++)for(unsigned side=0;side<segments;side++){
        uint16_t a=(row-1)*stride+side,b=row*stride+side;
        atlas.triangles.insert(atlas.triangles.end(),{a,uint16_t(a+1),uint16_t(b+1),a,uint16_t(b+1),b});
    }
    atlas.latheEnd=atlas.triangles.size();
    if(rook){
        for(int j=0;j<6;j++){
            mat4 rot=glm::rotate(mat4(1),j*Pi/3,{0,1,0});
            box(m,{0,68.5,14},{9,7,6},1,0,rot);
        }
    }
    if(type==7){
        for(int i=0;i<8;i++){
            float a=i*Pi*.25f;
            vec3 dir(cosf(a),0,sinf(a));
            vec3 tip=dir*20.f+vec3(0,75,0);
            tube(m,dir*13.f+vec3(0,62,0),tip,4.6f,1.3f,8,1,0);
            tube(m,tip-vec3(0,1,0),tip+vec3(0,3,0),2.8f,1.8f,8,1,0);
        }
    }
    if(type==sentryAtlasActor){
        // The sentry's steel runners and ram are baked into the same depth
        // billboard as its body so the base moves and fades with the piece.
        for(float side:{-14.2f,14.2f})box(m,{side,4.7f,0},{5.8f,7.9f,46.8f},1,7);
        box(m,{0,10.5f,22.6f},{39.5f,12.6f,5.8f},1,7);
        box(m,{0,11.6f,26.f},{23.2f,4.7f,1.3f},1,6);
        atlas.inks.resize(atlas.triangles.size()/3);
        for(size_t i=0;i<m.size();i+=3)
            atlas.inks.push_back(m[i].kind==6?254:m[i].kind==7?38:0);
    }
    if(type==3){
        for(float side:{-1.f,1.f})
         tube(m,{side*6,65,2},{side*12,80,-3},5.f,1.f,8,1,0);
        // Extrude the neck, muzzle and ears in profile. A triangle fan from
        // inside the neck closes each face, preserving the horse silhouette.
        const vec2 outline[]={{-16,15},{16,15},{12,31},{7,43},{11,51},{21,48},
         {25,53},{21,61},{11,68},{9,69},{5,70},{0,70},{-2,70},{-11,64},{-17,52},{-20,34}};
        for(int i=0;i<16;i++){
         vec2 a=outline[i],b=outline[(i+1)%16];
         auto v=[](vec2 q,float x){
          float width=q.y<=48?15.5f-(q.y-15)*.21f:std::min(11.f,9.f+(q.y-48)*.2f);
          if(q.y>=74)width=5.f;
          return vec3(x<0?-width:width,q.y,q.x);
         };
         quad(m,v(a,-6),v(b,-6),v(b,6),v(a,6),1);
         for(float x:{-6.f,6.f})tri(m,v({-2,51},x),v(a,x),v(b,x),1);
        }
    }
    for(const auto& vertex:m){
        atlas.triangles.push_back(static_cast<uint16_t>(atlas.points.size()));
        atlas.points.push_back(vertex.p);
    }
    return atlas;
}
static std::array<unsigned char,tileSize*tileSize> makeFractureMask(){
 std::array<unsigned char,tileSize*tileSize> mask{};
 constexpr int knots[]={53,58,50,59,47,55,49,52};
 for(int y=8;y<105;++y){
  int segment=std::min(y/16,6);
  int crackX=knots[segment]+(knots[segment+1]-knots[segment])*(y-segment*16)/16;
  int width=y<20||y>93?0:1;
  int stage=y>=43&&y<64?1:y>=25&&y<83?2:3;
  auto* row=mask.data()+y*tileSize;
  for(int x=crackX-width;x<=crackX+width;++x)row[x]=stage;
  int rim=crackX+width+1;
  if(((rim^y)&3)!=0)row[rim]=stage+3;
  // Secondary cracks grow out of the main split in the last damage stage.
  int branch=y-38;
  if(branch>=0&&branch<18){
   int x=57+branch/2+std::max(0,branch-7)/3;
   if(row[x]==0)row[x]=3;
  }
  branch=y-64;
  if(branch>=0&&branch<20){
   int x=47-branch/3-std::max(0,branch-8)/2;
   if(row[x]==0)row[x]=3;
  }
 }
 return mask;
}
static std::vector<unsigned char> generateChessAtlas(const std::array<unsigned char,tileSize*tileSize>& fracture,bool overhead=false,const AtlasMesh* actor=nullptr,SpriteBounds* actorBounds=nullptr,const AtlasLayout& cell={},int fixedTile=-1){
    const bool singleView=actor&&fixedTile>=0;
    const int firstView=singleView?fixedTile%views:0;
    const int lastView=singleView?firstView+1:views;
    const int firstTier=singleView?fixedTile/views:0;
    const int lastTier=singleView?firstTier+1:overhead?1:tiers;
    int columns=actor||overhead?views:atlasColumns, rows=actor?(overhead?1:tiers):overhead?atlasActors:atlasRows;
    if(singleView)columns=rows=1;
    int width=cell.width*columns,height=cell.height*rows;
    // Red holds the intact ink, green the depth, and blue the first damage
    // stage that reveals each fissure. All stages share the same texel grid.
    std::vector<unsigned char> result(width*height*cell.channels);
    std::vector<float> depth(cell.width*cell.height);
    std::vector<unsigned char> tone(cell.width*cell.height);
    for(int type=0;type<(actor?1:atlasActors);type++){
      AtlasMesh mesh=actor?*actor:pieceMesh(type);
      std::vector<vec2> projected(mesh.points.size());
      // One almost level rotation for the menu. Leave custom actor sheets,
      // all four dungeon elevations and the overhead pass byte-for-byte intact.
      const bool addCover=!actor&&!overhead&&coverSlot[type]>=0;
      for(int tier=firstTier;tier<lastTier+int(addCover);tier++)for(int view=firstView;view<lastView;view++){
        const bool menu=addCover&&tier==tiers;
        float az=view*2*Pi/views,el=glm::radians(menu?5.f:overhead?overheadElevation:tier==3?74.f:10.f+20*tier);
        vec3 right(cosf(az),0,-sinf(az)),front(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el)),up=glm::cross(front,right);
        std::fill(depth.begin(),depth.end(),-1000);
        for(size_t i=0;i<mesh.points.size();i++){
          vec3 point=mesh.points[i];
          projected[i]={cell.anchorX+glm::dot(point,right),(menu?coverAnchor:cell.anchorY)-glm::dot(point,up)};
        }
        for(size_t i=0;i<mesh.triangles.size();i+=3){
          unsigned first=mesh.triangles[i],second=mesh.triangles[i+1],third=mesh.triangles[i+2];
          vec3 a=mesh.points[first],b=mesh.points[second],c=mesh.points[third];
          vec2 A=projected[first],B=projected[second],C=projected[third];
          auto cross=[](vec2 p,vec2 q){return p.x*q.y-p.y*q.x;};
          // The lathed shells are closed and wound inward. The head details
          // can overlap the shell and retain their original two-sided raster.
          float area=cross(B-A,C-A);
          if(std::abs(area)<.0001f||(i<mesh.latheEnd&&area<0))continue;
          float facing=area<0?-1.f:1.f;
          const float bound=std::abs(area)*(1.f+1e-5f);
          // Only cover pixels whose centers land inside the projected bounds.
          const int top=std::max(0,int(ceil(std::min({A.y,B.y,C.y})-.5f)));
          const int bottom=std::min(cell.height-1,int(floor(std::max({A.y,B.y,C.y})-.5f)));
          const int left=std::max(0,int(ceil(std::min({A.x,B.x,C.x})-.5f)));
          const int rightEdge=std::min(cell.width-1,int(floor(std::max({A.x,B.x,C.x})-.5f)));
          for(int y=top;y<=bottom;y++)for(int x=left;x<=rightEdge;x++){
            vec2 q=vec2(x+.5f,y+.5f)-A;
            float vNumerator=cross(q,C-A)*facing,wNumerator=cross(B-A,q)*facing;
            // Keep the original division for points near the edge. Most
            // bounding-box pixels outside the triangle never need it.
            if(vNumerator<0||wNumerator<0||vNumerator+wNumerator>bound)continue;
            float v=vNumerator/std::abs(area),w=wNumerator/std::abs(area);
            if(v+w>1)continue;
            vec3 p=a+v*(b-a)+w*(c-a);int id=y*cell.width+x;float z=dot(p,front);
            if(z<depth[id])continue;
            depth[id]=z;
            unsigned char ink=dot(p,right)<-9?178:255;
            if((p.y>7&&p.y<9)||(p.y>48&&p.y<50))ink=63;
            if(type==1 && p.y>62 && p.z>1 && std::abs(p.x-(p.y-66)*.46f)<1.5f)ink=1;
            if(type==3 && p.y>61 && p.y<65 && p.z>7 && p.z<12)ink=1;
            bool accent=(type==3&&p.y>24&&p.y<30)||(type==7&&p.y>59&&p.y<65)||(type==rookAtlasActor||type==sentryAtlasActor)&&p.y>55&&p.y<61;
            if(!mesh.inks.empty()){
              unsigned char pigment=mesh.inks[i/3];
              // Center the marking on the rump so it stays attached as the view changes.
              vec3 rump=(p-vec3(2,17,-24))/vec3(10,8,7);
              bool patch=!pigment&&dot(rump,rump)<1.f+.14f*sinf(.6f*p.x+.8f*p.y);
              tone[id]=type==sentryAtlasActor&&!pigment?(accent?254:ink):patch?124:pigment?pigment:(dot(p,right)<-5?178:255);
            }else tone[id]=accent?254:ink;
          }
        }
        const int tile=singleView?0:overhead?type*views+view:
         menu?overheadBase+coverSlot[type]*views+view:(type*tiers+tier)*views+view;
        const int origin=(tile/columns)*cell.height*width+(tile%columns)*cell.width;
        SpriteBounds bounds{static_cast<uint8_t>(cell.width-1),static_cast<uint8_t>(cell.height-1),0,0};
        for(int y=1;y<cell.height-1;y++){
          for(int x=1;x<cell.width-1;x++){
            int id=y*cell.width+x;if(depth[id]<-900)continue;
            bounds.left=std::min(bounds.left,static_cast<unsigned char>(x-1));
            bounds.top=std::min(bounds.top,static_cast<unsigned char>(y-1));
            bounds.right=std::max(bounds.right,static_cast<unsigned char>(x+2));
            bounds.bottom=std::max(bounds.bottom,static_cast<unsigned char>(y+2));
            bool line=false;for(int off:{-1,1,-cell.width,cell.width})if(depth[id]-depth[id+off]>cell.edgeDepth)line=true;
            int dest=cell.channels*(origin+y*width+x);
            unsigned char intact=line?1:tone[id];
            result[dest]=intact;
            result[dest+1]=static_cast<unsigned char>(glm::clamp((depth[id]+cell.depthOffset)*255.f/cell.depthSpan,0.f,255.f));
            if(cell.channels==3)result[dest+2]=line||type==4?0:fracture[id];
          }
        }
        if(actorBounds)actorBounds[tile]=bounds;
        else if(!actor)spriteBounds[(overhead?overheadBase:menu?coverBase-overheadBase:0)+tile]=bounds;
      }
    }
    return result;
}
