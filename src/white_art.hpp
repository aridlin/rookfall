#pragma once

// The slimmer head and fitted clothes share a single, full-height mesh.
static constexpr vec3 whiteHead(0,1.454f,.014f);
static constexpr vec3 whiteFace(.150f,.171f,.137f);
static constexpr int whiteSprite=58;
static constexpr float whiteScale=.011f;
static GLuint whiteTexture;
static std::array<SpriteBounds,views*(tiers+1)> whiteBounds;


static AtlasMesh makeWhiteModel(){
 Mesh mesh;
 auto ellipsoid=[&](vec3 at,vec3 size,int sides,int rows,float pigment,bool shaded=false){
  const auto& circle=unitCircle(sides);
  auto point=[&](int row,int side){
   const float angle=Pi*row/rows;
   return at+size*vec3(sinf(angle)*circle[side].y,cosf(angle),sinf(angle)*circle[side].x);
  };
  for(int row=0;row<rows;++row)for(int side=0;side<sides;++side){
   const float tone=shaded?std::min(1.f,pigment-.11f*(float(row)/rows)-.09f*std::max(0.f,-circle[side].x)):pigment;
   quad(mesh,point(row,side),point(row+1,side),point(row+1,side+1),point(row,side+1),tone);
  }
 };

 for(float side:{-1.f,1.f}){
  const vec3 shoe(side*.07f,.045f,.030f+side*.035f);
  ellipsoid(shoe,{.052f,.044f,.100f},10,5,.055f);
  const vec3 knee(side*.067f,.37f,shoe.z-.039f),hip(side*.068f,.72f,-.015f);
  tube(mesh,shoe+vec3(0,.035f,-.029f),knee,.042f,.048f,9,.13f);
  tube(mesh,knee,hip,.048f,.059f,9,.14f);
  const vec3 shoulder(side*.150f,1.145f,-.015f);
  const vec3 elbow(side*.185f,.950f,-.071f);
  const vec3 wrist(side*.120f,.847f,-.133f);
  ellipsoid(shoulder,{.053f,.066f,.057f},10,5,.14f);
  tube(mesh,shoulder,elbow,.046f,.037f,9,.16f);
  tube(mesh,elbow,wrist,.038f,.025f,9,.13f);
  ellipsoid(wrist,{.029f,.043f,.027f},10,5,.84f);
 }

 // Tapered seams preserve the jacket rather than swelling into a pawn base.
 struct Waist {float y,x,z,depth;};
 constexpr Waist jacket[]={{.67f,.126f,.079f,-.010f},{.79f,.129f,.088f,-.008f},
  {.91f,.103f,.080f,0},{1.13f,.147f,.085f,0},{1.19f,.126f,.064f,0},{1.235f,.057f,.049f,.008f}};
 const auto& cloth=unitCircle(16);
 for(size_t row=1;row<std::size(jacket);++row)for(int side=0;side<16;++side){
  auto point=[&](size_t level,int i){
   const auto& ring=jacket[level];
   return vec3(ring.x*cloth[i].x,ring.y,ring.depth+ring.z*cloth[i].y);
  };
  const float tone=side==2||side==3?.22f:side==12||side==13?.045f:.12f;
  quad(mesh,point(row-1,side),point(row,side),point(row,side+1),point(row-1,side+1),tone);
 }
 tube(mesh,{0,1.19f,.009f},{0,1.323f,.016f},.047f,.051f,12,.98f);
 tube(mesh,{0,1.210f,.009f},{0,1.245f,.014f},.059f,.053f,12,.16f);
 const size_t headStart=mesh.size();
 ellipsoid(whiteHead,whiteFace,22,10,1.f,true);

 // One continuous bob sweeps across the right eye and wraps around the skull.
 // The lower edge flares into longer points behind the jaw.
 constexpr int sectors=28,rows=9;
 auto hair=[&](int row,int sector){
  const float a=2*Pi*sector/sectors;
  const float t=float(row)/rows;
  const float side=sinf(a),front=cosf(a);
  const float sweep=.96f+1.23f*smooth(-.21f,.31f,side);
  const float fringe=glm::mix(2.26f,sweep,smooth(.05f,.89f,front));
  const float tips=.205f*sinf(a*5.f+.70f)+.065f*sinf(a*9.f);
  const float angle=t*(fringe+tips*smooth(.0f,.88f,1.f-front));
  const float flick=smooth(.72f,1.f,t)*smooth(.05f,.95f,1.f-front);
  return whiteHead+vec3((.171f+.041f*flick)*sinf(angle)*side+.012f,
    (.180f)*cosf(angle)+.013f,
    (.160f+.045f*flick)*sinf(angle)*front-.014f);
 };
 // Outer contour, swept shell and a narrow dark rim at the physical hairline.
 for(int row=0;row<rows;++row)for(int i=0;i<sectors;++i){
  const float tone=row==rows-1?.79f:cosf(2*Pi*i/sectors)<-.20f?.86f:1.f;
  quad(mesh,hair(row,i),hair(row+1,i),hair(row+1,i+1),hair(row,i+1),tone);
 }
 for(int i=0;i<sectors;++i){
  const vec3 a=hair(rows,i),b=hair(rows,i+1);
  quad(mesh,a,b,glm::mix(b,whiteHead,.12f),glm::mix(a,whiteHead,.12f),.03f);
 }

 for(float side:{-1.f,1.f}){
  // Horns curve out from under the hair and turn inward only at the tips.
  const vec3 base(side*.103f,1.582f,-.031f),bend(side*.187f,1.736f,-.040f),
             tip(side*.130f,1.821f,-.057f);
  auto horn=[&](int row,int sector){
   const float t=row/7.f;
   const vec3 a=glm::mix(base,bend,t),b=glm::mix(bend,tip,t);
   const vec3 at=glm::mix(a,b,t),axis=glm::normalize(b-a);
   const vec3 cross(axis.y,-axis.x,0);
   const auto& c=unitCircle(10)[sector];
   const float radius=.050f*powf(1.f-t,1.04f)+.001f;
   return at+radius*(cross*c.y+vec3(0,0,c.x));
  };
  // This ring runs from horn root to tip, opposite the head latitude.
  for(int row=0;row<7;++row)for(int sector=0;sector<10;++sector){
   quad(mesh,horn(row,sector),horn(row,sector+1),horn(row+1,sector+1),horn(row+1,sector),.96f);
  }
 }

 // Paint the eye and expression onto the curved face with small conforming
 // triangles. Their perspective and occlusion come from the head geometry.
 auto face=[&](vec2 p,float lift=.0032f){
  const float x=p.x/whiteFace.x,y=p.y/whiteFace.y;
  return whiteHead+vec3(p.x,p.y,whiteFace.z*sqrtf(std::max(.0f,1.f-x*x-y*y))+lift);
 };
 const vec2 eye(-.068f,-.009f);
 const auto eyeRay=[&](float theta,float scale){
  return eye+vec2(.055f*cosf(theta),.064f*sinf(theta))*scale;
 };
 constexpr int eyeSteps=22;
 for(int i=0;i<eyeSteps;++i){
  const float a=Pi+.25f+(2*Pi-.5f)*i/eyeSteps,b=Pi+.25f+(2*Pi-.5f)*(i+1)/eyeSteps;
  const vec3 small=face(eyeRay(a,.48f)),next=face(eyeRay(b,.48f));
  tri(mesh,face(eye),small,next,.025f);
  quad(mesh,small,face(eyeRay(a,1)),face(eyeRay(b,1)),next,.025f);
 }
 auto line=[&](vec2 a,vec2 b,vec2 c,float thick,float tail,float tone){
  vec2 p=a;
  for(int i=1;i<=8;++i){
   const float t=i/8.f;
   const vec2 q=glm::mix(glm::mix(a,b,t),glm::mix(b,c,t),t);
   const vec2 direction=glm::normalize(q-p),normal(direction.y,-direction.x);
   const float start=glm::mix(thick,tail,(i-1)/8.f),end=glm::mix(thick,tail,t);
   quad(mesh,face(p+normal*start),face(q+normal*end),
         face(q-normal*end),face(p-normal*start),tone);
   p=q;
  }
 };
 line({-.124f,.055f},{-.081f,.094f},{-.027f,.057f},.003f,.009f,.025f);
 line({-.106f,-.048f},{-.117f,-.059f},{-.127f,-.061f},.006f,.0009f,.025f);
 line({-.080f,-.089f},{-.059f,-.104f},{-.035f,-.089f},.002f,.002f,.06f);
 // Fit the entire head, including horns and facial ink, around the collar.
 const vec3 collar(0,1.29f,.015f),headScale(.81f,.82f,.86f);
 for(size_t i=headStart;i<mesh.size();++i)mesh[i].p=collar+(mesh[i].p-collar)*headScale;
 AtlasMesh model;
 model.points.reserve(mesh.size());
 model.triangles.reserve(mesh.size());
 model.inks.reserve(mesh.size()/3);
 for(size_t i=0;i<mesh.size();++i){
  model.points.push_back(mesh[i].p/whiteScale);
  model.triangles.push_back(uint16_t(i));
  // The atlas reserves zero for transparency and 254 for accent ink.
  if(i%3==0)model.inks.push_back(mesh[i].tone>=.99f?255:std::max(1,int(mesh[i].tone*253)));
 }
 return model;
}

static void loadWhiteAtlas(){
 if(whiteTexture)return;
 const auto model=makeWhiteModel();
 const std::array<unsigned char,tileSize*tileSize> intact{};
 const auto angles=generateChessAtlas(intact,false,&model,whiteBounds.data(),whiteLayout);
 const auto overhead=generateChessAtlas(intact,true,&model,whiteBounds.data()+views*tiers,whiteLayout);
 glGenTextures(1,&whiteTexture);
 glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,whiteTexture);
 const int width=whiteLayout.width*views,height=whiteLayout.height;
 glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,width,height*(tiers+1),0,GL_RG,GL_UNSIGNED_BYTE,nullptr);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height*tiers,GL_RG,GL_UNSIGNED_BYTE,angles.data());
 glTexSubImage2D(GL_TEXTURE_2D,0,0,height*tiers,width,height,GL_RG,GL_UNSIGNED_BYTE,overhead.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0);
}

static void whiteBillboard(Mesh& sprites,vec3 foot,vec3 eye,float heading){
 const auto facing=pieceView(foot+vec3(0,.87f,0),eye);
 const int tile=facing.tier*views+atlasAngle(facing.azimuth,heading);
 // Scale from the ground contact so the pose does not suddenly look
 // shorter when the ceiling camera crosses an elevation boundary.
 constexpr float projectedHeight[]={.9848f,.8660f,.6428f,.2756f,.0698f};
 const float height=std::clamp(facing.up.y/projectedHeight[facing.tier],.76f,1.50f);
 drawAtlasCell(sprites,foot,facing.right,facing.up*height,whiteScale,whiteBounds[tile],tile,whiteSprite,PieceSize::Flat,whiteLayout);
}

static void drawWhite(Mesh& mesh,Mesh& sprites,const ViewVolume& view,vec3 eye){
 if(!whitePresent())return;
 const vec3 foot(whiteCenter.x,0,whiteCenter.y);
 if(!view.containsSphere(foot+vec3(0,.9f,0),1.02f))return;
 loadWhiteAtlas();
 ring(mesh,foot+vec3(0,.018f,0),.37f,.023f,0,2*Pi,1,1);
 const vec2 toward(g.x-foot.x,g.z-foot.z);
 float heading=atan2f(toward.x,toward.y);
 if(screen==Screen::WhiteOffer){
  const float lens=atan2f(eye.x-foot.x,eye.z-foot.z);
  heading+=std::clamp(std::remainder(lens-heading,2*Pi),-1.10f,1.10f);
 }
 whiteBillboard(sprites,foot,eye,heading);
}
