#pragma once

// A small directional atlas for animated characters, baked through the same
// ink/depth rasterizer as the chess pieces. Populate only views seen in play.
static constexpr int variationAngles=8,variationTiers=3,variationColumns=32;
static constexpr int variationFramesPerActor=12;
static constexpr AtlasLayout variationCell{64,64,32,42,2,28.f,72.f,2.55f};
static constexpr int variationCells=variationAngles*variationTiers*(variationFramesPerActor*3+4);
static constexpr int variationRows=(variationCells+variationColumns-1)/variationColumns;
static constexpr float variationScale=.028f/.85f;
static GLuint variationTexture;
static std::array<SpriteBounds,variationCells> variationBounds;

struct VariationModel {
 AtlasMesh mesh;

 void face(uint16_t a,uint16_t b,uint16_t c,unsigned char ink){
  mesh.triangles.insert(mesh.triangles.end(),{a,b,c});
  mesh.inks.push_back(ink);
 }

 void form(vec3 center,vec3 size,unsigned char ink){
  constexpr int sides=12,rings=6;
  const auto& circle=unitCircle(sides);
  const uint16_t first=uint16_t(mesh.points.size());
  for(int row=0;row<=rings;++row){
   const float latitude=Pi*row/rings;
   for(int side=0;side<sides;++side)
    mesh.points.push_back(center+size*vec3(sinf(latitude)*circle[side].x,
                         cosf(latitude),sinf(latitude)*circle[side].y));
  }
  for(int row=0;row<rings;++row)for(int side=0;side<sides;++side){
   const uint16_t a=first+row*sides+side,b=first+row*sides+(side+1)%sides;
   face(a,b,a+sides,ink);face(b,b+sides,a+sides,ink);
  }
 }

 void solid(const Mesh& volume,unsigned char ink){
  for(size_t i=0;i<volume.size();i+=3){
   const uint16_t first=uint16_t(mesh.points.size());
   mesh.points.insert(mesh.points.end(),{volume[i].p,volume[i+1].p,volume[i+2].p});
   face(first,first+1,first+2,ink);
  }
 }

 void block(vec3 p,vec3 size,unsigned char ink){
  Mesh volume;box(volume,p,size,1);solid(volume,ink);
 }

 void shell(vec3 from,vec3 to,float start,float end,unsigned char ink){
  Mesh volume;tube(volume,from,to,start,end,12,1,7);solid(volume,ink);
 }
};

static AtlasMesh pigeonPose(int frame){
 VariationModel pigeon;
 constexpr float nod[]={0.f,1.3f,2.4f,-.5f};
 constexpr float chatter[]={0.f,1.1f,2.0f,.7f};
 const float stretch=nod[frame],jaw=chatter[frame];
 // The crop and folded wings form one tapered silhouette even in the overhead tiles.
 pigeon.form({0,11,-2},{10.4f,8.7f,15.2f},195);
 pigeon.form({0,12.2f,6.8f},{9.5f,9.3f,9.6f},246);
 for(float side:{-1.f,1.f}){
  pigeon.form({side*7.7f,12.0f,-4.8f},{4.2f,5.3f,12.8f},143);
  pigeon.form({side*10.0f,11.3f,-6.7f},{2.4f,4.0f,9.2f},197);
  for(int stripe=0;stripe<2;++stripe){
   const float z=-2.6f-stripe*4.4f;
   pigeon.shell({side*10.4f,14.4f,z},{side*11.3f,9.2f,z-2.5f},.80f,1.10f,32);
  }
  pigeon.shell({side*4.9f,.9f,2.2f},{side*4.55f,5.4f,.3f},.80f,1.f,254);
  for(float toe:{-1.f,0.f,1.f})
   pigeon.shell({side*4.9f,1.f,2.0f},{side*4.9f+toe*1.6f,.46f,4.75f-.48f*std::abs(toe)},.53f,.34f,254);
 }
 for(int feather=-2;feather<=2;++feather){
  const float offset=float(feather),length=10.6f-.85f*std::abs(offset);
  pigeon.form({offset*2.35f,8.5f,-18.0f},{2.25f,1.25f,length*.67f},52);
  pigeon.form({offset*2.60f,8.40f,-22.f},{2.0f,.88f,2.35f},22);
 }
 // Short head, two-tone neck, pale cere and a tapered beak that opens on syllables.
 const float neck=7.8f+stretch*.65f,head=10.7f+stretch;
 pigeon.form({0,17.4f+stretch*.20f,neck},{6.7f,7.2f,7.1f},202);
 pigeon.form({0,19.5f+stretch*.36f,neck+1.4f},{5.9f,3.8f,5.6f},254);
 pigeon.form({0,24.1f+stretch*.43f,head},{5.3f,5.25f,6.0f},126);
 pigeon.form({0,23.2f+stretch*.44f,head+5.25f},{2.25f,1.55f,1.85f},245);
 pigeon.shell({0,23.18f+stretch*.44f,head+5.5f},{0,22.58f+stretch*.44f,head+10.3f},1.53f,.37f,23);
 pigeon.shell({0,22.0f+stretch*.44f-jaw*.55f,head+5.9f},
              {0,21.92f+stretch*.44f-jaw,head+9.4f},1.15f,.29f,29);
 for(float side:{-1.f,1.f}){
  pigeon.form({side*4.3f,25.15f+stretch*.43f,head+2.0f},{1.6f,1.9f,1.9f},250);
  pigeon.form({side*5.09f,25.15f+stretch*.43f,head+2.5f},{1.04f,1.23f,1.22f},5);
 }
 for(auto& point:pigeon.mesh.points)point*=.85f;
 return std::move(pigeon.mesh);
}

template<class Pose> static void variationBillboard(Mesh& sprites,vec3 foot,vec3 eye,float heading,
                                                   int actor,int frame,Pose pose,int damage=0,float tilt=0,float squash=0){
 constexpr std::array<unsigned char,tileSize*tileSize> intact{};
 const auto facing=pieceView(foot+vec3(0,.50f,0),eye);
 const int angle=(int(std::round((facing.azimuth-heading)*variationAngles/(2*Pi)))+
                  4*variationAngles)%variationAngles;
 const int tier=facing.tier<2?0:facing.tier==2?1:2;
 constexpr int sourceTiers[]={0,2,3};
 const int tile=((actor*variationFramesPerActor+frame)*variationTiers+tier)*variationAngles+angle;
 if(!variationTexture){
  variationBounds={};
  glGenTextures(1,&variationTexture);
  glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,variationCell.width*variationColumns,
      variationCell.height*variationRows,0,GL_RG,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glActiveTexture(GL_TEXTURE0);
 }
 if(!variationBounds[tile].right){
  const AtlasMesh model=pose(frame);
  const auto pixels=generateChessAtlas(intact,false,&model,&variationBounds[tile],variationCell,
                                      sourceTiers[tier]*views+angle*views/variationAngles);
  glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,variationTexture);
  glTexSubImage2D(GL_TEXTURE_2D,0,(tile%variationColumns)*variationCell.width,
   (tile/variationColumns)*variationCell.height,variationCell.width,variationCell.height,
   GL_RG,GL_UNSIGNED_BYTE,pixels.data());
  glActiveTexture(GL_TEXTURE0);
 }
 if(!variationBounds[tile].right)return;
 const vec3 right=facing.right*cosf(tilt)-facing.up*sinf(tilt);
 const vec3 up=facing.up*cosf(tilt)+facing.right*sinf(tilt);
 drawAtlasCell(sprites,foot,right*(1+squash),up*(1-squash),variationScale,variationBounds[tile],tile+chessSpriteStride*damage,barePiecesActive()&&actor<3?74:63,
               PieceSize::Opponent,variationCell);
}


static AtlasMesh variantPose(int kind,int frame){
 VariationModel model;
 const int pose=frame%4,animation=frame/4;
 const float cycle=pose/3.f;
 const float stride=animation==0?sinf(2*Pi*pose/4):0.f;
 const float wind=animation==1?cycle:0.f;
 const float recoil=animation==2?1.f-cycle:0.f;
 const float bob=1.2f*std::abs(stride);
 // Turned ivory, a recessed dark groove and one lacquer inlay. The moving
 // upper works sit on the same foot as the other chess pieces.
 const float sway=stride*1.35f;
 auto band=[&](float y,float h,float r,float top,unsigned char ink){
  model.shell({0,y,0},{0,y+h,0},r,top,ink);
 };
 const float radius=kind==SweeperKind?11.f:13.f;
 band(0,2,radius-.6f,radius,220);
 band(2,2,radius,radius-1,65);
 band(4,3,radius-1,radius-4,244);
 band(7,1.6f,radius-4,radius-4,58);
 if(kind==SweeperKind){
  // A hooked crozier turns independently of the mitre during the sweep.
  const vec3 collar(sway,23+bob,-3*wind+2*recoil);
  model.shell({0,8,0},collar,7,3.8f,244);
  model.shell(collar,collar+vec3(0,3,0),8,7,254);
  model.form(collar+vec3(0,8,0),{6.8f,7,6.8f},245);
  model.shell(collar+vec3(0,11,0),collar+vec3(0,17,0),6,1,234);
  model.shell(collar+vec3(-2,6,6),collar+vec3(3,14,4),1.2f,1.3f,24);
  const float swing=-.95f-1.42f*wind+2.25f*recoil;
  const vec3 dir(sinf(swing),0,cosf(swing));
  const vec3 grip=collar+dir*13.f-vec3(0,4,0);
  model.shell(collar-vec3(0,3,0),grip,2.1f,1.8f,56);
  model.shell(grip-vec3(0,12,0),grip+vec3(0,10,0),1.5f,1.5f,68);
  model.form(grip,{3,3,3},235);
  const auto tip=grip+vec3(0,10,0);
  model.shell(tip,tip+dir*7.f+vec3(0,4,0),3,3,254);
  model.shell(tip+dir*7.f+vec3(0,4,0),tip+dir*7.f-vec3(0,4,0),3,0,254);
 }else if(kind==MortarKind){
  band(8,7,9,7,235);
  band(15,3,8,11,67);
  const vec3 heel(0,19+bob,-5);
  const vec3 muzzle(sway,29+bob+4*wind,14-6*recoil);
  const vec3 axis=glm::normalize(muzzle-heel);
  model.form(heel,{10,9,10},225);
  model.shell(heel,muzzle,8.5f,7,235);
  model.shell(muzzle-axis*7.f,muzzle-axis*4.f,8,8,254);
  model.shell(muzzle-axis*3.f,muzzle+axis*1.f,9,9,76);
  model.shell(muzzle+axis,muzzle+axis*1.5f,8,8,250);
  model.shell(muzzle+axis*1.6f,muzzle+axis*2.f,5.7f,5.7f,18);
  for(float side:{-1.f,1.f})
   model.shell(heel,heel+vec3(side*11,0,0),4,3.5f,254);
 }else{
  const vec3 rim(sway+wind*3.2f-recoil*4.5f,14+bob+2*wind,0),cap(0,29+bob,0);
  band(8,13,5,3,90);
  model.shell(rim,cap,12,7,243);
  model.shell(rim,rim+vec3(0,5,0),16,10,232);
  model.shell(rim-vec3(0,1.5f,0),rim+vec3(0,1,0),16,16,254);
  model.form(cap,{7,5,7},245);
  model.shell(cap,cap+vec3(0,2,0),7.8f,7.8f,60);
  model.form(cap+vec3(0,7,0),{3.8f,4,3.8f},69);
  model.form(rim+vec3(recoil*5.7f,-3.1f,9),{3.5f,3.5f,3.5f},254);
 }
 // Keep a narrow shaded flank even at a head-on camera angle.
 for(size_t i=0;i<model.mesh.inks.size();++i){
  auto& ink=model.mesh.inks[i];
  if(ink<200||ink==254)continue;
  const auto* v=&model.mesh.triangles[3*i];
  const auto& p=model.mesh.points;
  if((p[v[0]].x+p[v[1]].x+p[v[2]].x)<-14.f)ink=168;
 }
 for(auto& point:model.mesh.points)point*=.85f;
 return std::move(model.mesh);
}

static void drawEnemyPiece(Mesh& sprites,const Unit& unit,vec3 at,vec3 eye,float tilt=0,int fracture=-1,float squash=0,float turn=0){
 if(!variantKind(unit.kind)){
  piece(sprites,at,eye,unit.heading+turn,enemyAtlasActor(int(unit.kind)),unit.kind?PieceSize::Opponent:PieceSize::Pawn,
        tilt,barePiecesActive()?73:14,fracture>=0?fracture:fractureStage(unit.hp,unit.maxHp),squash);
  return;
 }
 const int kind=int(unit.kind);
 const int damage=fracture>=0?fracture:fractureStage(unit.hp,unit.maxHp);
 const auto& attack=variantAttack(kind);
 int frame=0;
 if(unit.hp<=0)frame=11;
 else if(unit.wind>0)frame=4+std::clamp(int(4*(1.f-unit.wind/attack.wind)),0,3);
 else if(unit.burst>0)frame=8+std::clamp(int(4*(1.f-unit.burst/attack.flash)),0,3);
 else if(!accessibilityMode&&unit.vx*unit.vx+unit.vz*unit.vz>.07f)frame=int(unit.phase*9.f)%4;
 variationBillboard(sprites,at,eye,unit.heading+turn,kind-SweeperKind,frame,
                    [kind](int frame){return variantPose(kind,frame);},damage,tilt,squash);
}
