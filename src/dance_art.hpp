#pragma once

// Four sculpted poses with depth-aware billboard views baked as they are needed.
constexpr int dancePoses=4,danceAngles=8,danceTiers=3,danceColumns=8;
constexpr int danceTiles=dancePoses*danceAngles*danceTiers;
constexpr int danceRows=danceTiles/danceColumns;
// Leave space below the pivot for kicks projected toward the overhead lens.
constexpr AtlasLayout danceCell{112,128,56,83,2,32.f,128.f,4.f};
constexpr float danceScale=.019f;
constexpr uint8_t inkBlack=1,inkAccent=254,inkWhite=255;

static AtlasMesh dancePose(int index){
 Mesh mesh;
 const float side=index<2?-1.f:1.f;
 const bool extended=index%2==0;
 const float lift=extended?.047f:0.f;
 const vec3 hipCenter(-side*(extended?.066f:.032f),.365f+lift,-.066f);
 auto pig=[](uint8_t shade){return shade/255.f;};
 const vec3 keyLight=glm::normalize(vec3(-.44f,.83f,.34f));
 auto litInk=[&](uint8_t shade,vec3 normal,float strength){
  const float light=glm::clamp(.45f+.65f*dot(normal,keyLight),0.f,1.f);
  // Keep lighting below the atlas value reserved for the accent ink.
  return shade==inkWhite?glm::mix(1.f-.34f*strength,253.f/255.f,light):
   .005f+.185f*strength*light;
 };
 auto oval=[&](vec3 at,vec3 size,uint8_t shade,int sides=14,int rows=7,float light=0.f){
  const auto& circle=unitCircle(sides);
  auto point=[&](float row,vec2 sector){
   const float angle=Pi*row/rows;
   return vec3(sinf(angle)*sector.x,cosf(angle),sinf(angle)*sector.y);
  };
  for(int row=0;row<rows;++row)for(int col=0;col<sides;++col){
   const vec2 a(circle[col].x,circle[col].y),b(circle[col+1].x,circle[col+1].y);
   const float tone=light>0?litInk(shade,glm::normalize(point(row+.5f,(a+b)*.5f)/size),light):pig(shade);
   quad(mesh,at+size*point(row,a),at+size*point(row,b),
    at+size*point(row+1,b),at+size*point(row+1,a),tone);
  }
 };
 auto seam=[&](vec3 a,vec3 b,float ra,float rb,uint8_t shade,int sides=10,float light=0.f){
  const vec3 axis=glm::normalize(b-a);
  const vec3 u=glm::normalize(glm::cross(axis,std::abs(axis.y)>.9f?vec3(1,0,0):vec3(0,1,0)));
  const vec3 v=glm::cross(axis,u);
  const auto& circle=unitCircle(sides);
  for(int i=0;i<sides;++i){
   const auto dir=[&](int j){return u*circle[j].x+v*circle[j].y;};
   const vec3 d=dir(i),e=dir(i+1);
   const float tone=light>0?litInk(shade,glm::normalize(d+e),light):pig(shade);
   quad(mesh,a+d*ra,a+e*ra,b+e*rb,b+d*rb,tone);
   tri(mesh,a,a+e*ra,a+d*ra,light>0?litInk(shade,-axis,light):pig(shade));
   tri(mesh,b,b+d*rb,b+e*rb,light>0?litInk(shade,axis,light):pig(shade));
  }
 };

 // Kick along the dancer's forward axis, with the other foot under his weight.
 const vec3 farHip=hipCenter+vec3(-side*.108f,0,-.015f);
 const vec3 nearHip=hipCenter+vec3(side*.108f,0,.018f);
 const vec3 supportKnee(-side*.204f,.238f+lift*.28f,.220f);
 const vec3 supportAnkle(-side*.171f,.069f,-.020f);
 seam(farHip,supportKnee,.103f,.082f,inkBlack,10,.63f);
 oval(supportKnee,{.084f,.082f,.081f},inkBlack,12,5,.63f);
 seam(supportKnee,supportAnkle,.082f,.059f,inkBlack,10,.63f);
 oval(supportAnkle+vec3(0,-.015f,.062f),{.079f,.055f,.138f},inkBlack,14,7,.82f);
 const vec3 kickKnee=extended?vec3(side*.136f,.360f,.352f):vec3(side*.165f,.310f,.290f);
 const vec3 kickAnkle=extended?vec3(side*.151f,.328f,.730f):vec3(side*.178f,.077f,.195f);
 seam(nearHip,kickKnee,.101f,.081f,inkBlack,10,.63f);
 oval(kickKnee,{.081f,.077f,.081f},inkBlack,12,5,.63f);
 seam(kickKnee,kickAnkle,.081f,.057f,inkBlack,10,.63f);
 if(extended){
  const vec3 toe=kickAnkle+vec3(0,.080f,.106f);
  seam(kickAnkle,toe,.071f,.060f,inkBlack,16,.82f);
  oval(toe,{.065f,.061f,.068f},inkBlack,18,8,.82f);
 }else oval(kickAnkle+vec3(0,-.020f,.066f),{.074f,.055f,.126f},inkBlack,14,7,.82f);

 const vec3 chest=hipCenter+vec3(side*.044f,.397f,-.015f);
 oval(hipCenter,{.190f,.121f,.139f},inkBlack,14,7,.49f);
 oval(hipCenter+vec3(0,.072f,.011f),{.191f,.026f,.151f},inkAccent);
 oval(glm::mix(hipCenter,chest,.56f),{.212f,.251f,.150f},inkBlack,14,7,.46f);
 oval(chest+vec3(0,-.070f,-.075f),{.205f,.170f,.111f},inkBlack,14,7,.46f);

 // Fold the forearms across the chest, with each hand seated on the
 // opposite sleeve. Keep the elbow volume attached to the shoulder.
 for(float arm:{-1.f,1.f}){
  const vec3 shoulder=chest+vec3(arm*.143f,-.020f,.010f);
  const vec3 elbow=chest+vec3(arm*.218f,-.140f,.096f);
  const vec3 wrist=chest+vec3(-arm*.146f,-.119f+arm*.031f,.202f+arm*.019f);
  oval(shoulder,{.089f,.089f,.080f},inkBlack,14,7,1.f);
  seam(shoulder,elbow,.084f,.075f,inkBlack,16,1.f);
  oval(elbow,{.076f,.075f,.076f},inkBlack,14,7,1.f);
  seam(elbow,wrist,.071f,.043f,inkBlack,16,1.f);
  const vec3 cuff=glm::mix(elbow,wrist,.84f);
  seam(cuff,wrist,.050f,.044f,inkAccent,16);
  oval(wrist+vec3(-arm*.016f,.007f,.007f),{.042f,.027f,.032f},inkWhite,14,7,1.f);
 }

 const vec3 head=chest+vec3(0,.189f,.048f);
 oval(chest+vec3(0,.065f,.050f),{.064f,.081f,.062f},inkBlack);
 const vec3 collar=chest+vec3(0,.045f,.141f);
 tri(mesh,collar+vec3(-.059f,.023f,0),collar+vec3(.059f,.023f,0),
  collar+vec3(0,-.041f,.024f),pig(inkWhite));

 // A single closed head shell includes the cheeks, jaw, nose and back of the skull.
 // Color boundaries on the shell give the beard and hair clean silhouettes.
 constexpr int headSectors=64;
 constexpr vec3 skull[]{
  {0,.146f,0},{.083f,.128f,.079f},{.119f,.090f,.112f},
  {.132f,.041f,.122f},{.129f,-.005f,.130f},{.123f,-.051f,.126f},
  {.113f,-.090f,.117f},{.086f,-.121f,.091f},{.045f,-.139f,.055f},{0,-.143f,0}
 };
 auto headPoint=[&](float row,float azimuth,float offset=0.f){
  const int ring=std::min(int(row),int(std::size(skull))-2);
  const vec3 p=glm::mix(skull[ring],skull[ring+1],row-ring);
  const float front=cosf(azimuth);
  const float nose=.038f*std::exp(-38.f*azimuth*azimuth-1.6f*(row-4.1f)*(row-4.1f));
  return head+vec3((p.x+offset)*sinf(azimuth),p.y,(p.z+offset)*front+nose);
 };
 for(int row=0;row<int(std::size(skull))-1;++row){
  for(int sector=0;sector<headSectors;++sector){
   const float a=2*Pi*sector/headSectors-Pi,b=a+2*Pi/headSectors;
   const float front=cosf((a+b)*.5f);
   const bool cheek=row>=1&&row<=5&&front>(row==5?.28f:.07f);
   const vec3 upperA=headPoint(row,a),upperB=headPoint(row,b);
   const vec3 lowerB=headPoint(row+1,b),lowerA=headPoint(row+1,a);
   const vec3 normal=glm::normalize(glm::cross(lowerA-upperB,lowerB-upperA));
   quad(mesh,upperA,upperB,lowerB,lowerA,litInk(cheek?inkWhite:inkBlack,normal,cheek?.43f:.31f));
  }
 }

 // Paint the eyes onto the curved surface rather than attaching tiny solids.
 for(float side:{-1.f,1.f}){
  const float eyeAz=side*.43f;
  for(int segment=0;segment<12;++segment){
   const float a=segment*2*Pi/12,b=a+2*Pi/12;
   tri(mesh,headPoint(3.43f,eyeAz,.004f),
    headPoint(3.43f+.235f*sinf(a),eyeAz+.119f*cosf(a),.004f),
    headPoint(3.43f+.235f*sinf(b),eyeAz+.119f*cosf(b),.004f),pig(inkBlack));
  }
  // Each sidelock has a continuous tapered curl, attached at the temple.
  auto curl=[&](int row,int sector){
   const float t=row/14.f;
   const float wave=sinf(1.7f*t*Pi);
   const float radius=glm::mix(.022f,.008f,t);
   const auto& circle=unitCircle(12)[sector];
   return head+vec3(side*(.115f+.018f*wave+radius*circle.x),
    .092f-.246f*t,.071f+.037f*t+radius*circle.y);
  };
  for(int row=0;row<14;++row)for(int sector=0;sector<12;++sector)
   quad(mesh,curl(row,sector),curl(row,sector+1),curl(row+1,sector+1),curl(row+1,sector),pig(inkBlack));
 }

 // Broad brim with a rounded edge and a low cylindrical crown.
 const vec3 hat=head+vec3(0,.112f,-.006f);
 const auto& hatCircle=unitCircle(32);
 constexpr vec3 hatProfile[]{
  {0,-.013f,0},{.217f,-.016f,.190f},{.239f,-.009f,.205f},
  {.242f,.006f,.209f},{.228f,.014f,.200f},{.139f,.016f,.128f},{.138f,.054f,.127f},
  {.137f,.104f,.126f},{.119f,.132f,.112f},{.083f,.144f,.080f},{0,.145f,0}
 };
 for(size_t row=1;row<std::size(hatProfile);++row){
  auto point=[&](size_t ring,int sector){
   const vec3 p=hatProfile[ring];
   const float z=p.z*hatCircle[sector].y;
   return hat+vec3(p.x*hatCircle[sector].x,p.y+.059f*z,z);
  };
  for(int sector=0;sector<32;++sector){
   const vec3 a=point(row-1,sector),b=point(row-1,sector+1),c=point(row,sector+1),d=point(row,sector);
   const vec3 normal=glm::normalize(glm::cross(d-b,c-a));
   quad(mesh,a,b,c,d,row==6?pig(inkAccent):litInk(inkBlack,normal,.74f));
  }
 }

 AtlasMesh actor;
 actor.points.reserve(mesh.size());
 actor.triangles.reserve(mesh.size());
 actor.inks.reserve(mesh.size()/3);
 for(size_t i=0;i<mesh.size();++i){
  actor.points.push_back(mesh[i].p/danceScale);
  actor.triangles.push_back(uint16_t(i));
  if(i%3==0)actor.inks.push_back(uint8_t(std::lround(mesh[i].tone*255.f)));
 }
 return actor;
}

static GLuint danceTexture;
static std::array<SpriteBounds,danceTiles> danceBounds;

static void loadDanceView(int first,int angle,int tier){
 if(!danceTexture){
  danceBounds={};
  glGenTextures(1,&danceTexture);
  glActiveTexture(GL_TEXTURE7);
  glBindTexture(GL_TEXTURE_2D,danceTexture);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,danceCell.width*danceColumns,
   danceCell.height*danceRows,0,GL_RG,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glActiveTexture(GL_TEXTURE0);
 }
 if(danceBounds[first].right)return;
 static constexpr std::array<unsigned char,tileSize*tileSize> intact{};
 static const std::array<AtlasMesh,dancePoses> poses{dancePose(0),dancePose(1),dancePose(2),dancePose(3)};
 glActiveTexture(GL_TEXTURE7);
 glBindTexture(GL_TEXTURE_2D,danceTexture);
 for(int pose=0;pose<dancePoses;++pose){
  const int cell=first+pose;
  const auto tile=generateChessAtlas(intact,false,&poses[pose],&danceBounds[cell],danceCell,
   tier*views+angle*views/danceAngles);
  glTexSubImage2D(GL_TEXTURE_2D,0,(cell%danceColumns)*danceCell.width,
   (cell/danceColumns)*danceCell.height,danceCell.width,danceCell.height,
   GL_RG,GL_UNSIGNED_BYTE,tile.data());
 }
 glActiveTexture(GL_TEXTURE0);
}

static void danceBillboard(Mesh& sprites,vec3 foot,vec3 eye,float heading,float remaining){
 const auto facing=pieceView(foot+vec3(0,.70f,0),eye);
 const int angle=(int(std::round((facing.azimuth-heading)*danceAngles/(2*Pi)))+
  4*danceAngles)%danceAngles;
 const int tier=facing.tier<2?0:facing.tier==2?1:2;
 constexpr int sourceTiers[]={0,2,3};
 constexpr float projectedHeight[]={.9848f,.6428f,.2756f};
 const int first=(tier*danceAngles+angle)*dancePoses;
 loadDanceView(first,angle,sourceTiers[tier]);
 const float beat=std::fmod((danceTauntLength-remaining)/danceBeat,1.f);
 const int pose=(beat>=.5f?2:0)+(std::fmod(beat,.5f)>=.30f);
 const int cell=first+pose;
 const float height=std::clamp(facing.up.y/projectedHeight[tier],.76f,1.35f);
 drawAtlasCell(sprites,foot,facing.right,facing.up*height,danceScale,danceBounds[cell],cell,62,
  PieceSize::Flat,danceCell);
}
