#pragma once

// Bunt Black. Keep the existing encounter and save identifiers so a
// suspended deal restores to the same floor and terms.
static constexpr vec3 whiteHead(0,1.454f,.014f);
static constexpr vec3 whiteFace(.165f,.178f,.154f);
static constexpr int whiteSprite=58;
static constexpr float whiteScale=.0082f;
static GLuint whiteTexture;
static std::array<SpriteBounds,views*(tiers+1)> whiteBounds;


static AtlasMesh makeBlackModel(){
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
  ellipsoid(shoe,{.052f,.044f,.100f},10,5,.07f);
  const vec3 knee(side*.067f,.37f,shoe.z-.039f),hip(side*.068f,.72f,-.015f);
  tube(mesh,shoe+vec3(0,.035f,-.029f),knee,.046f,.050f,9,.16f);
  tube(mesh,knee,hip,.050f,.063f,9,.20f);
  const vec3 shoulder(side*.158f,1.155f,-.015f);
  const vec3 elbow(side*.181f,.955f,-.090f);
  const vec3 wrist(side*.062f,.832f,-.129f);
  ellipsoid(shoulder,{.053f,.066f,.057f},10,5,.23f);
  tube(mesh,shoulder,elbow,.053f,.041f,9,.23f);
  tube(mesh,elbow,wrist,.042f,.031f,9,.20f);
  tube(mesh,glm::mix(elbow,wrist,.72f),glm::mix(elbow,wrist,.84f),.038f,.037f,9,.93f);
  ellipsoid(wrist,{.029f,.043f,.027f},10,5,.70f);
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
  const float tone=side==2||side==3?.28f:side==12||side==13?.10f:.17f;
  quad(mesh,point(row-1,side),point(row,side),point(row,side+1),point(row-1,side+1),tone);
 }
 tube(mesh,{0,1.19f,.009f},{0,1.323f,.016f},.047f,.051f,12,.11f);
 tube(mesh,{0,1.210f,.009f},{0,1.245f,.014f},.059f,.053f,12,.16f);
 // Lapels sit proud of the double-breasted coat. The pale kite-shaped tie
 // is the brightest mark, kept clear of the collar even from above.
 for(float side:{-1.f,1.f}){
  vec3 shoulder(.094f*side,1.20f,.052f),fold(.074f*side,1.118f,.082f);
  vec3 front(0,.914f,.092f);
  tri(mesh,shoulder,vec3(.123f*side,1.153f,.061f),fold,.58f);
  tri(mesh,shoulder,fold,front,side<0?.42f:.31f);
  tri(mesh,fold,vec3(.104f*side,1.090f,.078f),front,.59f);
  tri(mesh,vec3(0,1.21f,.083f),vec3(.066f*side,1.221f,.056f),vec3(.045f*side,1.145f,.086f),.65f);
  vec3 knot(.029f*side,1.17f,.102f),neck(.014f*side,1.133f,.103f);
  // Close the side of the knot against the collar in profile views.
  quad(mesh,knot,neck,neck-vec3(0,0,.043f),knot-vec3(0,0,.055f),.51f);
  quad(mesh,neck,{.027f*side,.987f,.105f},{.027f*side,.987f,.072f},neck-vec3(0,0,.043f),.41f);
  quad(mesh,{0,1.21f,.101f},knot,neck,{0,1.13f,.106f},side>0?1.f:.82f);
  quad(mesh,{0,1.14f,.107f},neck,{.027f*side,.987f,.105f},{0,.949f,.105f},side>0?1.f:.83f);
 }
 // One vermilion pocket fold and a narrow matching seam at the waist.
 tri(mesh,{.065f,1.052f,.092f},{.127f,1.061f,.063f},{.108f,1.082f,.075f},-1);
 for(int i=0;i<16;++i){
  auto seam=[&](int j,float y){return vec3(.132f*cloth[j].x,y,.091f*cloth[j].y-.007f);};
  quad(mesh,seam(i,.786f),seam(i,.804f),seam(i+1,.804f),seam(i+1,.786f),-1);
 }
 const size_t headStart=mesh.size();
 ellipsoid(whiteHead,whiteFace,28,14,.99f,true);

 // One continuous bob sweeps across the right eye and wraps around the skull.
 // The lower edge flares into longer points behind the jaw.
 constexpr int sectors=28,rows=9;
 auto hair=[&](int row,int sector){
  const float a=2*Pi*sector/sectors;
  const float t=float(row)/rows;
  const float side=sinf(a),front=cosf(a);
  const float sweep=.67f+1.65f*smooth(-.41f,-.13f,side);
  const float fringe=glm::mix(2.29f,sweep,smooth(.14f,.74f,front));
  const float tips=.094f*sinf(a*5.f+.70f)+.041f*sinf(a*9.f);
  const float angle=t*(fringe+tips*smooth(.0f,.88f,1.f-front));
  const float flick=smooth(.72f,1.f,t)*smooth(.05f,.95f,1.f-front);
  return whiteHead+vec3((.178f+.042f*flick)*sinf(angle)*side+.012f,
    .188f*cosf(angle)+.012f-.019f*flick,
    (.195f+.019f*flick)*sinf(angle)*front-.005f);
 };
 // Outer contour, swept shell and a narrow dark rim at the physical hairline.
 for(int row=0;row<rows;++row)for(int i=0;i<sectors;++i){
  const float tone=row==rows-1?.055f:row<3?.28f:.16f;
  quad(mesh,hair(row,i),hair(row+1,i),hair(row+1,i+1),hair(row,i+1),tone);
 }
 for(int i=0;i<sectors;++i){
  const vec3 a=hair(rows,i),b=hair(rows,i+1);
  quad(mesh,a,b,glm::mix(b,whiteHead,.12f),glm::mix(a,whiteHead,.12f),.03f);
 }

 for(float side:{-1.f,1.f}){
  // Tall, almost straight points sit outside the swept fringe.
  const vec3 base(side*.112f,1.555f,-.031f),bend(side*.155f,1.69f,-.040f),
             tip(side*.148f,1.757f,-.043f);
  auto horn=[&](int row,int sector){
   const float t=row/7.f;
   const vec3 a=glm::mix(base,bend,t),b=glm::mix(bend,tip,t);
   const vec3 at=glm::mix(a,b,t),axis=glm::normalize(b-a);
   const vec3 cross(axis.y,-axis.x,0);
   const auto& c=unitCircle(10)[sector];
   const float radius=.060f*powf(1.f-t,.77f)+.001f;
   return at+radius*(cross*c.y+vec3(0,0,c.x));
  };
  // This ring runs from horn root to tip, opposite the head latitude.
  for(int row=0;row<7;++row)for(int sector=0;sector<10;++sector){
   quad(mesh,horn(row,sector),horn(row,sector+1),horn(row+1,sector+1),horn(row+1,sector),side<0?.69f:.21f);
  }
 }

 // Paint the eye and expression onto the curved face with small conforming
 // triangles. Their perspective and occlusion come from the head geometry.
 auto face=[&](vec2 p,float lift=.0032f){
  const float x=p.x/whiteFace.x,y=p.y/whiteFace.y;
  return whiteHead+vec3(p.x,p.y,whiteFace.z*sqrtf(std::max(.0f,1.f-x*x-y*y))+lift);
 };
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
 // One closed eyelid, with two lashes and a long arched brow.
 line({-.142f,.034f},{-.090f,.083f},{-.016f,.020f},.003f,.009f,.01f);
 line({-.131f,-.005f},{-.079f,-.039f},{-.015f,-.014f},.004f,.010f,.01f);
 line({-.112f,-.007f},{-.061f,-.017f},{-.017f,-.011f},.005f,.008f,.01f);
 line({-.092f,-.021f},{-.114f,-.019f},{-.134f,-.012f},.007f,.0009f,.01f);
 line({-.054f,-.111f},{-.026f,-.103f},{-.005f,-.112f},.005f,.003f,.025f);
 // Fit the entire head, including horns and facial ink, around the collar.
 const vec3 collar(0,1.29f,.015f),headScale(.86f,.86f,.88f);
 for(size_t i=headStart;i<mesh.size();++i)mesh[i].p=collar+(mesh[i].p-collar)*headScale;
 AtlasMesh model;
 model.points.reserve(mesh.size());
 model.triangles.reserve(mesh.size());
 model.inks.reserve(mesh.size()/3);
 for(size_t i=0;i<mesh.size();++i){
  model.points.push_back(mesh[i].p/whiteScale);
  model.triangles.push_back(uint16_t(i));
  // The atlas reserves zero for transparency and 254 for accent ink.
  if(i%3==0){
   float tone=mesh[i].tone;
   if(tone<0){model.inks.push_back(254);continue;}
   // Broad planes of paper and dense dots survive the CCTV camera. Split the
   // suit and the hair into light, half-light and shade like the black pieces.
   if(tone>=.07f&&tone<=.28f){
    vec3 n=glm::cross(mesh[i+1].p-mesh[i].p,mesh[i+2].p-mesh[i].p);
    float key=glm::dot(n,vec3(-.69f,.67f,.27f))/std::max(1.e-7f,glm::length(n));
    float exposure=i<headStart?std::abs(key):key;
    tone+=exposure>.82f?.30f:exposure>.51f?.12f:-.06f;
   }
   model.inks.push_back(tone>=.99f?255:std::max(2,int(tone*253)));
  }
 }
 return model;
}

static void loadWhiteAtlas(){
 if(whiteTexture)return;
 const auto model=makeBlackModel();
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
 if(!whitePresent()&&screen!=Screen::WhiteOffer)return;
 const vec3 foot(whiteCenter.x,0,whiteCenter.y);
 if(!view.containsSphere(foot+vec3(0,.9f,0),1.02f))return;
 loadWhiteAtlas();
 ring(mesh,foot+vec3(0,.018f,0),.37f,.023f,0,2*Pi,1,1);
 const vec2 toward(g.x-foot.x,g.z-foot.z);
 float heading=atan2f(toward.x,toward.y);
 if(screen==Screen::WhiteOffer){
  const float lens=atan2f(eye.x-foot.x,eye.z-foot.z);
  heading=lens;
 }
 whiteBillboard(sprites,foot,eye,heading);
}

// Frame the frozen exchange from the player's side. Pull round a corner if
// the usual angle would put the lens behind a wall.
static mat4 blackConversation(float aspect,vec3& eye){
 const bool wide=uw>=395.f;
 const float bearing=atan2f(g.x-whiteCenter.x,g.z-whiteCenter.y);
 float distance=0;
 vec2 axis{};
 for(float turn:{0.f,.45f,-.45f,.93f,-.93f,1.57f,-1.57f,Pi}){
  vec2 toward(sinf(bearing+turn),cosf(bearing+turn));
  for(float d=2.8f;d>distance;d-=.25f){
   vec2 end=whiteCenter+toward*d;
   if(dungeon.clear(whiteCenter.x,whiteCenter.y,end.x,end.y,.18f)){
    distance=d;axis=toward;break;
   }
  }
  if(distance>=2.75f)break;
 }
 if(distance<.5f){axis={sinf(bearing),cosf(bearing)};distance=.5f;}
 const vec3 subject(whiteCenter.x,.90f,whiteCenter.y);
 eye=subject+vec3(axis.x,.21f,axis.y)*distance;
 const float span=wide?2.75f:4.7f;
 const float fov=2*atanf(.5f*span/distance);
 const vec3 offset=wide?vec3(.39f,-.15f,0):vec3(0,.35f,0);
 return glm::translate(mat4(1),offset)*glm::perspective(fov,aspect,.075f,65.f)*
        glm::lookAt(eye,subject,vec3(0,1,0));
}
