#pragma once

enum EnemyLesson { PawnLesson, BishopLesson, PinLesson, SentryLesson, HopperLesson,
 EliteSentryLesson, IronLesson, RegentLesson, ArbiterLesson, GateLesson, HollowLesson, SweeperLesson, MortarLesson, BellLesson };
struct EnemyEntry { const char* name;const char* lesson;float tell,attack;int tile; };
static constexpr EnemyEntry enemyEntries[]={
 {"PAWN","CLOSE CONTACT HURTS. BACK OUT OF REACH.",.52f,.42f,0},
 {"BISHOP","DASHES DIAGONALLY AFTER MARKING ITS LINE.",enemyWind(1,false,false),enemyBurst(1,false,false),1},
 {"PIN BISHOP / ELITE","FIRES ONCE BETWEEN THE RED RAILS. STEP OUT BEFORE THE SHOT.",enemyWind(1,true,true),enemyBurst(1,true,true),1},
 {"SENTRY","RAMS IN A STRAIGHT FILE. HIT IT WHILE IT RECOVERS.",enemyWind(2,false,false),enemyBurst(2,false,false),2},
 {"HOPPER","JUMPS TO THE MARKED RING. MOVE BEFORE IT LANDS.",enemyWind(3,false,false),enemyBurst(3,false,false),3},
 {"ELITE SENTRY","LONGER RAM. STEP SIDEWAYS AND PUNISH THE RECOVERY.",enemyWind(2,false,true),enemyBurst(2,false,true),2},
 {"IRON KING","ALTERNATES STRAIGHT AND DIAGONAL MARKS. LEAVE THE RED TILES.",1.04f,.26f,-1},
 {"GLASS REGENT","CUTS A ROW OR SLIDES ALONG IT. DODGE ACROSS THE LINE.",.92f,.36f,-1},
 {"THE ARBITER","SOLVE THE BOARD. ASKING FOR A HINT COSTS HEALTH.",.90f,.46f,-1},
 {"THE GATEKEEPER","STAMPS A STRIP OF TILES. DODGE ACROSS THE OPEN AXIS.",1.24f,.26f,-1},
 {"HOLLOW KNIGHT","LEAPS IN AN L AND SHOCKS THE TILES AROUND ITS LANDING.",.85f,.48f,-1},
 {"SWEEPER","DODGE OUT OF THE MARKED FAN OR INTERRUPT THE WIND-UP.",variantAttacks[0].wind,variantAttacks[0].flash,SweeperKind},
 {"MORTAR","LOCKS A SPOT WHEN THE RING APPEARS. MOVE OUT BEFORE IT CLOSES.",variantAttacks[1].wind,variantAttacks[1].flash,MortarKind},
 {"BELLMAN","CHARGES A RING IN EVERY DIRECTION. BACK PAST ITS EDGE OR INTERRUPT IT.",variantAttacks[2].wind,variantAttacks[2].flash,BellKind}
};

static void attackPreview(float x,float y,float width,float height){
 int id=indexPage;
 const auto& enemy=enemyEntries[id];
 const float wait=.54f,length=wait+enemy.tell+enemy.attack+1.25f;
 const float at=std::fmod(screenAge,length)-wait;
 const bool alternate=int(screenAge/length)%2==1;
 const float release=std::clamp((at-enemy.tell)/enemy.attack,0.f,1.f);
 const bool warning=at>=0&&at<enemy.tell,live=at>=enemy.tell&&at<enemy.tell+enemy.attack;
 const float fading=std::clamp((at-enemy.tell-enemy.attack)/.83f,0.f,1.f);
 const bool mark=warning||live;
 const vec3 eye(0,5.4f,5.4f);
 const float half=1.53f;
 mat4 vp=glm::ortho(-half*width/height,half*width/height,-half,half,.1f,20.f)*
         glm::lookAt(eye,vec3(0,.23f,0),vec3(0,1,0));
 Mesh flat,sprites;
 quad(flat,{-4.5f,0,-1.7f},{4.5f,0,-1.7f},{4.5f,0,1.7f},{-4.5f,0,1.7f},1,5);
 for(int j=-4;j<=4;++j)box(flat,{float(j),.012f,0},{.016f,.005f,3.4f},.35f,10);
 for(int j=-1;j<=1;++j)box(flat,{0,.013f,float(j)},{9.f,.004f,.016f},.35f,10);
 const vec3 start(id==BellLesson?-1.35f:-1.85f,.02f,id==BishopLesson?-.86f:0.f);
 vec3 target(1.0f,.02f,id==BishopLesson?.78f:0.f);
 bool jumping=id==HopperLesson||id==HollowLesson;
 bool rushing=id==PawnLesson||id==BishopLesson||id==SentryLesson||id==EliteSentryLesson||
     jumping||(id==RegentLesson&&!alternate)||id==ArbiterLesson;
 if(id==HollowLesson)target=vec3(.85f,.02f,-1.08f);
 const vec3 push=glm::normalize(target-start),side(-push.z,0,push.x);
 vec3 actor=start;
 if(rushing){
  actor=glm::mix(start,target-push*.38f,release*(2-release));
  if(jumping)actor.y+=1.03f*sinf(Pi*release);
  actor=glm::mix(actor,start,fading*fading);
 }
 auto tile=[&](vec3 center,float w,float d){
  center.y=.027f;
  quad(flat,center+vec3(-w,0,-d),center+vec3(w,0,-d),center+vec3(w,0,d),center+vec3(-w,0,d),live?.42f:.20f,10);
  ring(flat,center+vec3(0,.008f,0),.18f+.13f*release,.038f,0,2*Pi,1,6);
 };
 Unit variant{};
 if(variantKind(enemy.tile)){
  variant.kind=enemy.tile;variant.hp=variant.maxHp=1;variant.x=actor.x;variant.z=actor.z;
  variant.heading=atan2f(push.x,push.z);
  variant.wind=warning?enemy.tell-at:0.f;variant.burst=live?enemy.attack*(1-release):0.f;
  variant.ax=id==MortarLesson?target.x:push.x;
  variant.az=id==MortarLesson?target.z:push.z;
  variantTell(flat,variant,actor);
 }else if(mark){
  if(id==IronLesson||id==GateLesson){
   tile(target,.39f,.39f);
   for(float sign:{-1.f,1.f}){
    if(id==IronLesson&&alternate){
     tile(target+vec3(.85f*sign,0,.85f*sign),.39f,.39f);
     tile(target+vec3(.85f*sign,0,-.85f*sign),.39f,.39f);
    }else if(id==IronLesson||!alternate){
     tile(target+vec3(.85f*sign,0,0),.39f,.39f);
     if(id==IronLesson)tile(target+vec3(0,0,.85f*sign),.39f,.39f);
    }else tile(target+vec3(0,0,.85f*sign),.39f,.39f);
   }
  }else if(jumping){
   tile(target,.48f,.48f);
   ring(flat,target+vec3(0,.037f,0),.65f+.14f*release,.046f,0,2*Pi,1,6);
   if(id==HollowLesson)for(float sign:{-1.f,1.f})tile(target+vec3(sign*.80f,0,0),.37f,.37f);
  }else if(id==ArbiterLesson){
   for(int row=0;row<2;++row)for(int col=0;col<4;++col)
    if((row+col)%2)tile(vec3(-1.8f+col*.85f,.03f,-.5f+row),.37f,.37f);
  }else{
   vec3 base=start+vec3(0,.035f,0),end=target+vec3(0,.035f,0);
   float trail=id==RegentLesson?.34f:.09f;
   if(id==PinLesson){
    const float span=.25f;
    if(live)quad(flat,base-side*span,base+side*span,end+side*span,end-side*span,.35f,10);
    for(float sign:{-1.f,1.f})for(int segment=0;segment<8;++segment){
     const vec3 offset=side*(sign*span);
     const vec3 a=glm::mix(base,end,(segment+.14f)/8)+offset;
     const vec3 b=glm::mix(base,end,(segment+.76f)/8)+offset;
     quad(flat,a-side*.024f,a+side*.024f,b+side*.024f,b-side*.024f,1,6);
    }
   }else if(warning&&id!=RegentLesson){
    for(int segment=0;segment<8;++segment){
     vec3 a=glm::mix(base,end,(segment+.14f)/8),b=glm::mix(base,end,(segment+.76f)/8);
     quad(flat,a-side*trail,a+side*trail,b+side*trail,b-side*trail,1,6);
    }
   }else quad(flat,base-side*trail,base+side*trail,end+side*trail,end-side*trail,.42f,id==RegentLesson?10:6);
  }
 }
 const float yaw=atan2f(push.x,push.z);
 vec3 dummy=target+(mark?side*.64f*std::clamp((at+.04f)/enemy.tell,0.f,1.f):vec3(0));
 spriteRight={1,0,0};
 piece(sprites,dummy,eye,yaw,rookAtlasActor,PieceSize::Pawn,0,22);
 if(variantKind(enemy.tile))drawEnemyPiece(sprites,variant,actor,eye);
 else if(enemy.tile>=0){
  if(id==SentryLesson||id==EliteSentryLesson){
   Unit copy{};copy.kind=2;copy.hp=1;copy.heading=yaw;copy.phase=id==EliteSentryLesson?-2:0;
   enemyTell(flat,copy,actor);
  }
  float lean=warning?-.12f*at/enemy.tell:live?.16f:0.f;
  piece(sprites,actor,eye,yaw,enemyAtlasActor(enemy.tile),id==PawnLesson?PieceSize::Pawn:PieceSize::Rook,lean,19);
 }else{
  static const Mesh iron=makeIronKing(),regent=makeGlassRegent(),gate=makeGatekeeper(),knight=makeHollowKnight();
  const Mesh& model=id==RegentLesson?regent:id==GateLesson?gate:id==HollowLesson?knight:iron;
  auto pose=glm::rotate(glm::translate(mat4(1),actor),yaw,vec3(0,1,0));
  pose=glm::scale(pose,vec3(.83f));
  for(auto vertex:model){vertex.p=worldAt(pose,vertex.p);flat.push_back(vertex);}
 }
 glViewport(int(x*fw/uw),int((uh-y-height)*fh/uh),int(width*fw/uw),int(height*fh/uh));
 glEnable(GL_DEPTH_TEST);
 useFlatInk(vp);drawMesh(1,flat);
 glUseProgram(prog);
 glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(uEye,1,glm::value_ptr(eye));
 drawMesh(4,sprites);
 glDisable(GL_DEPTH_TEST);glViewport(0,0,fw,fh);
}
