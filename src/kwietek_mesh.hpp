#pragma once

// Model coordinates use the chess atlases' 112-pixel tile and floor anchor.
enum class KwietekPose { Idle, Aim, Recoil, Reload };

static AtlasMesh kwietekMesh(KwietekPose pose){
 Mesh model;
 constexpr int accent=6,black=7,paper=5,shade=8;
 auto ellipsoid=[&](vec3 at,vec3 size,int ink,float angle=0.f,int sides=14,int rows=6){
  const auto& circle=unitCircle(sides);
  const float cs=cosf(angle),sn=sinf(angle);
  auto point=[&](int row,int side){
   const float phase=Pi*row/rows;
   const vec3 p=size*vec3(sinf(phase)*circle[side].x,cosf(phase),sinf(phase)*circle[side].y);
   return at+vec3(p.x*cs-p.y*sn,p.x*sn+p.y*cs,p.z);
  };
  for(int row=0;row<rows;++row)for(int side=0;side<sides;++side)
   quad(model,point(row,side),point(row,side+1),point(row+1,side+1),point(row+1,side),1,ink);
 };

 // A fluted clay pot and exposed roots keep the silhouette planted.
 tube(model,{0,0,0},{0,3,0},13,15,14,1,black);
 tube(model,{0,3,0},{0,17,0},14,20,16,1,shade);
 tube(model,{0,15,0},{0,21,0},21,21,16,1,paper);
 tube(model,{0,21,0},{0,21.5f,0},19,18.5f,16,1,black);
 for(int i=0;i<8;++i){
  const auto& d=unitCircle(8)[i];
  const vec3 root(d.x*14,22,d.y*14);
  tube(model,root,{1,24,0},1.6f,2.1f,6,1,i%2?shade:paper);
 }
 const float recoil=pose==KwietekPose::Recoil?1.f:0.f;
 const vec3 joint(1,33,1),neck(-2-2*recoil,53,-3*recoil);
 tube(model,{0,21,0},joint,4.2f,3.8f,10,1,shade);
 tube(model,joint,neck,3.8f,3.1f,10,1,paper);
 tube(model,neck,{neck.x,62,neck.z},3.1f,3.3f,10,1,shade);

 // The broad face has scalloped petals and the original solid dark eye.
 const vec3 face(neck.x,59+recoil,neck.z);
 ellipsoid(face,{25,23,9},accent);
 for(int i=0;i<16;++i){
  const float a=2*Pi*i/16,cs=cosf(a),sn=sinf(a);
  const float uneven=i%3==0?1.07f:.97f;
  ellipsoid(face+vec3(cs*21.5f,sn*20.f,(i%3-1)*1.3f),
    {9.7f*uneven,5.8f,4.7f},accent,a,10,5);
 }
 ellipsoid(face+vec3(0,0,6.8f),{19,17.4f,5.8f},paper);
 for(int i=0;i<12;++i){
  const auto& d=unitCircle(12)[i];
  ellipsoid(face+vec3(d.x*14.1f,d.y*13.4f,11.1f),{3.4f,3.3f,1.35f},shade,0,8,4);
 }
 ellipsoid(face+vec3(0,0,12.2f),{11.3f,10.6f,2.9f},black);

 // One humanoid arm off the stem: shoulder, bent elbow, wrist, palm,
 // hooked thumb and separate knuckles pinched around a stylized pistol.
 vec3 elbow(17,29,3),wrist(30,38,10),forward(.82f,0,.57f);
 if(pose==KwietekPose::Aim){elbow={18,29,4};wrist={29,38,15};forward={.25f,0,.97f};}
 if(pose==KwietekPose::Recoil){elbow={20,28,2};wrist={28,42,11};forward={.28f,.22f,.93f};}
 if(pose==KwietekPose::Reload){elbow={17,30,4};wrist={27,38,10};forward={.30f,.84f,.44f};}
 forward=glm::normalize(forward);
 const vec3 side=glm::normalize(glm::cross(vec3(0,1,0),forward));
 const vec3 up=glm::cross(forward,side);
 ellipsoid(joint+vec3(2,0,0),{4.4f,5.2f,4.6f},shade);
 tube(model,joint,elbow,5.1f,3.6f,10,1,shade);
 ellipsoid(elbow,{4.0f,3.8f,3.7f},shade);
 tube(model,elbow,glm::mix(elbow,wrist,.32f),3.7f,4.65f,10,1,paper);
 tube(model,glm::mix(elbow,wrist,.32f),wrist,4.65f,2.65f,10,1,paper);
 ellipsoid(wrist+forward*1.6f,{4.2f,4.3f,3.6f},paper);
 mat4 held(1);
 held[0]=glm::vec4(side,0);held[1]=glm::vec4(up,0);held[2]=glm::vec4(forward,0);
 held[3]=glm::vec4(wrist,1);
 box(model,{0,.2f,1.8f},{5.9f,10.2f,5.8f},1,black,held);
 box(model,{0,5.5f,7.f},{6.8f,4.6f,18.f},1,black,held);
 box(model,{0,6.3f,7.5f},{7.f,2.5f,16.3f},1,shade,held);
 box(model,{0,7.7f,12.8f},{1.35f,1.1f,1.6f},1,paper,held);
 box(model,{0,7.7f,0},{3.1f,1.4f,1.2f},1,black,held);
 box(model,{0,3.15f,6.6f},{3.5f,1.15f,5.5f},1,black,held);
 box(model,{0,4.17f,9.0f},{3.5f,2.2f,1.1f},1,black,held);
 for(int i=0;i<3;++i){
  const float y=.15f-1.6f*i;
  const vec3 knuckle=wrist+up*y+forward*(3.25f-.3f*i)+side*2.7f;
  ellipsoid(knuckle,{1.9f,1.12f,1.7f},paper,0,8,4);
 }
 const vec3 thumb=wrist+up*2.7f+forward*2.75f-side*2.2f;
 ellipsoid(thumb,{2.1f,1.45f,1.65f},paper,0,8,4);
 if(pose==KwietekPose::Recoil){
  const vec3 muzzle=wrist+forward*16.f+up*5.6f;
  const vec3 core=muzzle+forward*2.f;
  tri(model,muzzle-side*3.f,core+forward*5.8f,muzzle+side*3.f,1,accent);
  tri(model,muzzle-up*3.f,core+forward*5.8f,muzzle+up*3.f,1,accent);
 }
 if(pose==KwietekPose::Reload){
  box(model,{0,-6.7f,1.8f},{5.f,4.5f,5.f},1,shade,held);
 }
 AtlasMesh atlas;
 atlas.points.reserve(model.size());
 atlas.triangles.reserve(model.size());
 for(size_t i=0;i<model.size();++i){
  const auto& v=model[i];
  atlas.triangles.push_back(uint16_t(i));
  atlas.points.push_back(v.p*.56f);
  if(i%3==0)atlas.inks.push_back(v.kind==accent?254:v.kind==black?5:v.kind==paper?255:
                               static_cast<unsigned char>(140.f+40.f*v.tone));
 }
 return atlas;
}
