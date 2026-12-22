#pragma once
#include <glm/gtc/quaternion.hpp>

// The selfie rig works in a small frame around the rook. Pick an open sightline
// once per position so the stick points along a corridor instead of into a wall.
static float selfieBearing(){
 static unsigned gen=0;static vec2 last(-999);static float angle=0;
 vec2 p(g.x,g.z);
 if(gen==dungeon.generation&&p==last)return angle;
 gen=dungeon.generation;last=p;float best=-1;
 for(int i=0;i<16;++i){
  float a=i*Pi/8;vec2 f(sinf(a),cosf(a)),r(f.y,-f.x);
  float score=0;
  for(float d=.35f;d<4.6f;d+=.35f){
   vec2 v=p+f*d+r*.23f;
   if(!dungeon.clear(p.x,p.y,v.x,v.y,.09f))break;
   score+=1;
  }
  vec2 bot=p+r*.95f;
  if(dungeon.clear(p.x,p.y,bot.x,bot.y,.16f))score+=3;
  if(score>best){best=score;angle=a;}
 }
 return angle;
}

static void selfieShell(Mesh& mesh,const mat4& body,float y,float a,float z,
                        float width,float height,float bevel,int ink){
 const vec2 outline[]={
  {-width+bevel,-height},{width-bevel,-height},{width,-height+bevel},{width,height-bevel},
  {width-bevel,height},{-width+bevel,height},{-width,height-bevel},{-width,-height+bevel}
 };
 constexpr float tones[]={.23f,.36f,.81f,.67f,1.f,.82f,.62f,.34f};
 auto vertex=[&](vec2 p,float depth){return worldAt(body,{p.x,p.y+y,depth});};
 for(int i=0;i<8;++i){
  auto u=outline[i],v=outline[(i+1)%8];
  quad(mesh,vertex(u,a),vertex(v,a),vertex(v,z),vertex(u,z),tones[i],ink);
  tri(mesh,vertex(vec2(0),a),vertex(v,a),vertex(u,a),.42f,ink);
  tri(mesh,vertex(vec2(0),z),vertex(u,z),vertex(v,z),.64f,ink);
 }
}

static void selfieHousing(Mesh& m,const mat4& body){
 auto shell=[&](float y,float a,float z,float w,float h,float bevel,int ink){
  selfieShell(m,body,y,a,z,w,h,bevel,ink);
 };
 auto plate=[&](vec3 at,vec3 size,float tone,int ink){b(m,body,at,size,tone,ink);};
 // Dark end caps and chamfers frame the exposed enamel, like the hammer's collar.
 shell(0,-.745f,.625f,.35f,.235f,.077f,7);
 shell(.018f,-.656f,.534f,.359f,.202f,.075f,8);
 shell(0,.587f,.644f,.326f,.208f,.069f,8);
 shell(.255f,-.849f,.827f,.425f,.088f,.061f,7);
 shell(.276f,-.797f,.759f,.431f,.061f,.037f,8);
 shell(.254f,.763f,.831f,.376f,.067f,.037f,8);
 for(float side:{-1.f,1.f}){
  plate({side*.361f,-.079f,-.20f},{.021f,.043f,.70f},1,7);
  plate({side*.374f,-.080f,.025f},{.014f,.020f,.22f},1,6);
  for(int j=0;j<4;++j)
   plate({side*.362f,.049f,-.49f+j*.094f},{.022f,.091f,.035f},1,7);
  plate({side*.432f,.279f,-.658f},{.011f,.052f,.085f},1,6);
 }
 auto barrel=[&](float a,float z,float r,float R,float tone,int ink){
  limb(m,body,{0,-.018f,a},{0,-.018f,z},r,R,tone,ink,10);
 };
 barrel(.626f,.667f,.214f,.217f,1,7);
 barrel(.667f,.731f,.205f,.171f,.69f,8);
 barrel(.731f,.744f,.171f,.169f,1,7);
 barrel(.744f,.751f,.132f,.132f,1,6);
 barrel(.751f,.757f,.104f,.104f,1,7);
 limb(m,body,{-.037f,.024f,.758f},{-.037f,.024f,.761f},.023f,.023f,1,5,5);
 plate({.247f,.080f,.646f},{.057f,.032f,.018f},1,6);
 shell(-.281f,-.424f,.142f,.181f,.090f,.048f,8);
 shell(-.372f,-.39f,.112f,.135f,.021f,.019f,6);
}

static void selfieJoint(Mesh& m,vec3 p,float r){
 tube(m,p-vec3(0,0,.033f),p+vec3(0,0,.033f),r,r,8,.12f,7);
 tube(m,p+vec3(0,0,.034f),p+vec3(0,0,.040f),r*.48f,r*.48f,8,1,5);
}
static void selfieLeg(Mesh& m,vec3 root,vec3 elbow,vec3 ankle,vec3 foot){
 tube(m,root,elbow,.069f,.046f,6,.22f,8);
 tube(m,glm::mix(root,elbow,.25f),glm::mix(root,elbow,.74f),.074f,.064f,6,.60f,8);
 tube(m,elbow,ankle,.048f,.027f,6,.22f,8);
 tube(m,ankle,foot,.031f,.013f,5,.24f,7);
 selfieJoint(m,elbow,.085f);
}
static void selfieLegs(Mesh& m,const mat4& body,int pose,float age,vec3 grip){
 float wave=sinf(age*2.7f);
 auto root=[&](float x,float z){return worldAt(body,{x,-.15f,z});};
 // Two rear legs keep their magnetic pads against the ceiling.
 for(int i=0;i<2;++i){
  float s=i?1.f:-1.f;
  vec3 shoulder=root(.27f*s,-.62f);
  vec3 knee=shoulder+vec3(s*.51f,.31f,-.21f);
  vec3 pad{1.15f+s*.80f,4.18f,-1.03f+s*.21f};
  vec3 ankle=pad+vec3(s*.13f,-.25f,.19f);
  selfieLeg(m,shoulder,knee,ankle,pad);
  box(m,pad,{.24f,.065f,.17f},.20f,8);
  // A thin mounting plate against the ceiling makes the contact read in tall shots.
  box(m,pad+vec3(0,.035f,0),{.40f,.017f,.29f},.63f,8);
 }
 for(int i=0;i<2;++i)for(int j=0;j<2;++j){
  float s=i?1.f:-1.f;
  vec3 shoulder=root(s*.30f,j?-.22f:.11f);
  vec3 knee=shoulder+vec3(s*(j?.54f:.70f),j?.15f:-.22f,j?-.27f:.14f);
  vec3 ankle=knee+vec3(s*(j?.21f:.20f),j?-.36f:-.42f,-.05f);
  selfieLeg(m,shoulder,knee,ankle,ankle+vec3(-s*.12f,-.055f,.07f));
 }
 // The front left leg makes a two-pronged peace sign when selected.
 vec3 wrist=worldAt(body,{-.70f,.09f,.67f});
 vec3 shoulder=root(-.28f,.42f);
 if(pose==1)wrist+=vec3(-.12f,.46f+.06f*wave,0);
 selfieLeg(m,shoulder,worldAt(body,{-1.02f,-.08f,.30f}),wrist,wrist+vec3(0,.08f,0));
 vec3 palm=wrist+vec3(0,.065f,0);
 tube(m,palm-vec3(.078f,0,0),palm+vec3(.078f,0,0),.059f,.059f,8,.12f,7);
 for(float s:{-1.f,1.f}){
  vec3 knuckle=palm+vec3(s*.056f,0,0);
  vec3 tip=palm+vec3(s*(pose==1?.18f:.10f),pose==1?.30f:-.11f,.024f);
  tube(m,knuckle,tip,.037f,.024f,5,.12f,7);
  tube(m,tip,tip+vec3(-s*.041f,pose==1?.037f:-.029f,0),.026f,.018f,5,1,6);
 }
 // The eighth leg wraps a three-finger gripper around the stick's rubber handle.
 shoulder=root(.28f,.46f);
 vec3 elbow=worldAt(body,{.86f,-.30f,.65f});
 selfieLeg(m,shoulder,elbow,grip+vec3(.11f,-.035f,0),grip);
 for(float dz:{-.055f,.055f}){
  tube(m,grip+vec3(.09f,-.04f,dz),grip+vec3(0,.094f,dz),.043f,.036f,5,.1f,7);
  tube(m,grip+vec3(0,.094f,dz),grip+vec3(-.071f,.019f,dz),.037f,.022f,5,.18f,7);
 }
}

static void selfieStick(Mesh& m,vec3 grip,vec3 eye,bool onStick){
 vec3 mount=eye+vec3(.105f,-.19f,.17f);
 vec3 axis=glm::normalize(mount-grip);
 tube(m,grip-axis*.25f,grip+axis*.22f,.087f,.082f,9,.13f,7);
 for(float t:{-.19f,-.11f,-.03f,.05f,.13f})tube(m,grip+axis*t,grip+axis*(t+.026f),.089f,.089f,9,1,6);
 for(int j=0;j<3;++j){
  vec3 a=glm::mix(grip+axis*.20f,mount,j/3.f),b=glm::mix(grip+axis*.20f,mount,(j+1)/3.f);
  float r=.052f-.009f*j;
  tube(m,a,b,r,r,8,.50f,8);
  tube(m,b-axis*.06f,b,r+.006f,r+.006f,8,.05f,7);
 }
 if(onStick)return; // The taking lens sees the subject side of its stick.
 box(m,mount+vec3(-.05f,.07f,0),{.17f,.19f,.12f},.15f,7);
 mat4 camera=glm::translate(mat4(1),eye+vec3(0,0,.274f));
 camera=glm::rotate(camera,Pi,vec3(0,1,0));
 selfieHousing(m,glm::scale(camera,vec3(.36f)));
}

static void drawSelfieScene(float age,int pose){
 const float aspect=float(fw)/fh;
 constexpr float unfoldEnd=.70f;
 const bool unfolding=age<=unfoldEnd,portrait=aspect<.9f;
 const float transfer=smooth(unfoldEnd,1.18f,age);
 const mat4 stage=glm::rotate(glm::translate(mat4(1),{g.x,0,g.z}),selfieBearing(),vec3(0,1,0));
 float settle=sinf(age*2.4f)*.018f,lean=pose==0?.08f:pose==1?-.10f:.17f;
 vec3 bodyAt(portrait?.83f:1.27f,portrait?1.96f:1.60f,.015f);
 if(pose==2)bodyAt+=vec3(.05f,-.08f,1.08f);
 mat4 body=glm::rotate(glm::translate(mat4(1),bodyAt),-.77f+(pose==2?.50f:0),vec3(0,1,0));
 body=glm::rotate(body,lean+settle,vec3(0,0,1));
 body=glm::rotate(body,pose==2?-.11f:.045f,vec3(1,0,0));
 vec3 grip=bodyAt+vec3(.39f,-.55f,1.19f);
 float extended=smooth(.03f,unfoldEnd,age);
 vec3 eye=glm::mix(grip+vec3(-.06f,.12f,.76f),vec3(.43f,1.78f,3.8f),extended);
 vec3 target(portrait?.54f:.63f,portrait?1.51f:1.24f,0);
 const vec3 selfieEye=worldAt(stage,eye),selfieTarget=worldAt(stage,target);
 const mat4 entryView=glm::lookAt(selfieEntryEye,selfieEntryTarget,vec3(0,0,-1));
 const mat4 stickView=glm::lookAt(selfieEye,selfieTarget,vec3(0,1,0));
 const vec3 worldEye=glm::mix(selfieEntryEye,selfieEye,transfer);
 const float selfieFov=std::max(glm::radians(45.f),2.f*atanf(tanf(glm::radians(24.5f))/aspect));
 const float fov=glm::mix(CeilingRig::fieldOfView(aspect),selfieFov,transfer);
 mat4 viewMatrix=entryView;
 if(!unfolding){
  const auto entryRotation=glm::quat_cast(glm::mat3(glm::transpose(entryView)));
  const auto stickRotation=glm::quat_cast(glm::mat3(glm::transpose(stickView)));
  const auto orientation=glm::slerp(entryRotation,stickRotation,transfer);
  viewMatrix=glm::lookAt(worldEye,worldEye+orientation*vec3(0,0,-1),orientation*vec3(0,1,0));
 }
 mat4 vp=glm::perspective(fov,aspect,.055f,70.f)*viewMatrix;
 glViewport(0,0,fw,fh);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
 float fill=paperClear();glClearColor(fill,fill,fill,1);
 const bool shadows=ambient.begin(fw,fh);
 const GLuint sceneTarget=shadows?ambient.scene:0;
 if(!shadows)glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 usePalette();
 setThemeEye(worldEye);
 glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(uEye,1,glm::value_ptr(worldEye));
 if(drawnGeneration!=dungeon.generation||drawnDamageRevision!=damageRevision)createMap();
 drawDungeonMap(vp,worldEye,false);
 glUseProgram(prog);
 auto& m=actorsMesh;m.clear();
 spriteRight=glm::normalize(vec3(vp[0][0],vp[1][0],vp[2][0]));
 const ViewVolume view(vp);
 vec3 rook(g.x,0,g.z);
 architecture::animate(m,view,worldEye);floorSections::ripples(m,view);
 drawTrial(m,view,worldEye);drawFoundry(m,view,worldEye);drawHotPlates(m,view);drawField(m,view);drawDetours(m,view);drawLoot(m,view);drawWorldBursts(m,view,worldEye);
 contact(m,rook+vec3(0,.012f,0),.52f);
 combatMotion::shadow(m,rook,1.42f,.44f);

 auto& enemies=actorSprites;enemies.clear();
 drawPieceMove(m,rook,worldEye);
 for(const Unit& u:units){
  if(u.hp<=0||std::hypot(u.x-g.x,u.z-g.z)>12.f||!view.containsSphere({u.x,1.f,u.z},3.5f+u.y))continue;
  vec3 at(u.x,.01f,u.z);
  contact(m,at,.36f);
  if(u.kind==4){
   if(debt.active){
    loadKwietekAtlas();
    kwietekActor(enemies,worldEye);
   }else royalPiece(enemies,u);
   continue;
  }
  drawScreen(m,int(&u-units));
  enemyTell(m,u,at);
  at.y+=u.y;
  combatMotion::enemy(enemies,m,u,int(&u-units),at,worldEye);
 }
 drawMesh(1,m);

 // Capture the true depth of the rook, dancer and camera rig, including sprite cutouts.
 m.clear();
 if(danceLatched&&danceTime[0]>0&&g.hp>0)
  danceBillboard(m,rook,worldEye,selfieBearing()-.30f,danceTime[0]);
 else
  piece(m,rook,worldEye,selfieBearing()-.30f,playerActor(displayedRole(),runRookActor(equippedRook())),PieceSize::Rook,
        pose==1?-.065f:.032f,runRookMaterial(equippedRook()),fractureStage(g.hp,float(court.maxHP())));
 size_t local=m.size();
 if(unfolding){
  const vec3 handle(.32f,-.27f,-.83f),tip(.12f,-.13f,-1.34f-extended*1.78f);
  selfieLeg(m,{.77f,-.66f,-.51f},{.65f,-.17f,-.64f},handle+vec3(.11f,-.035f,0),handle);
  selfieStick(m,handle,tip,false);
  mat4 mount=glm::inverse(entryView);
  for(size_t i=local;i<m.size();++i)m[i].p=worldAt(mount,m[i].p);
 }else{
  selfieHousing(m,body);
  selfieLegs(m,body,pose,age,grip);
  selfieStick(m,grip,eye,true);
  for(size_t i=local;i<m.size();++i)m[i].p=worldAt(stage,m[i].p);
 }
 const bool masked=!enemies.empty()&&selfieDepth.bind(fw,fh,sceneTarget);
 if(masked){
  glClear(GL_DEPTH_BUFFER_BIT);
  drawMesh(4,m);
  selfieDepth.sample(sceneTarget);
  glDepthFunc(GL_ALWAYS);
  glUniform1i(uSelfieDepthMode,-1);
  drawMesh(4,m,false);
  glDepthFunc(GL_LESS);
  glUniform1i(uSelfieDepthMode,std::clamp(fh/90,5,14));
  drawMesh(4,enemies);
  glUniform1i(uSelfieDepthMode,0);
 }else{
  drawMesh(4,enemies);
  glClear(GL_DEPTH_BUFFER_BIT);
  drawMesh(4,m);
 }

 // Use the frozen combat state and the same weapon art as the gameplay view.
 m.clear();bombSmoke.clear();activeCards.fill(0);
 if(bomb.age>=0)drawBombAttack(m,bombSmoke,worldEye,view);
 drawHammerWave(m);
 if(activeRole()==PieceRole::Knight&&!danceLatched)drawFlourish(m,rook,worldEye,knightHop);
 drawRunWeapons(m,rook,worldEye,view,false);
 useFlatInk(vp);
 drawMesh(1,m);
 drawCards(true);
 glUseProgram(prog);
 if(!bombSmoke.empty()){
  glDepthMask(GL_FALSE);
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  drawMesh(smokeBuffer,bombSmoke);
  glDisable(GL_BLEND);glDepthMask(GL_TRUE);
 }
 if(shadows)ambient.finish(vp);
}
