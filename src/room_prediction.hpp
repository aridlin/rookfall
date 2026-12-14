#pragma once

// A movement command covers two 60 Hz simulation ticks. The host echoes the
// commands it actually ran so the local client can replay unconfirmed input.
static constexpr int moveAxis=201,moveDash=moveAxis*moveAxis,moveRadix=moveDash*2;
static constexpr float roomStep=1.f/60.f,moveInterval=2*roomStep;
struct MotionCommand {int sequence=0,packed=0;};
static std::array<std::deque<MotionCommand>,2> roomMoveInbox;
static std::array<int,2> applyingMove{},confirmedMove{};
static std::deque<MotionCommand> localMoveHistory;
static int localMoveSequence=0,roomMotionRevision=0,lastMotionRevision=-1;
static bool localCastlePress=false,roomMotionHalfTick=false;
static float localMoveClock=0;
static unsigned predictionFloor=0;
static vec2 roomCorrection{};

struct PredictedRook {
 KnightHop hop;
 PieceRole role=PieceRole::Rook;
 vec2 position{},walkVelocity{},travel{0,-1},castleDirection{0,-1},recoilDirection{};
 float heading=0,cooldown=0,dash=0,freeze=0,recoil=0,weaponPhase=0;
 float castleRecharge=0,castleScale=1,steer=1;
 int boots=0;
 bool scooter=false,alive=false,phase=false,crossed=false;
};
static PredictedRook roomPrediction,roomAuthoritative;
static unsigned authoritativeFloor=0;
static PredictedRook snapshotLocalRook();

static void requestRoomCastle(){localCastlePress=true;}
static void resetRoomMotion(){
 for(auto& inbox:roomMoveInbox)inbox.clear();
 localMoveHistory.clear();applyingMove={};confirmedMove={};
 localMoveSequence=roomMotionRevision=0;lastMotionRevision=-1;
 localCastlePress=roomMotionHalfTick=false;localMoveClock=0;predictionFloor=authoritativeFloor=0;
 roomCorrection={};roomPrediction={};roomRemoteVisualReady=false;
}
static vec2 localMovement(){
 if(roomDraftVisible()||roomSettingsOpen())return {};
 return glm::clamp(padTravel[0]+roomLocalTouch+vec2(float(roomLocalDirections[1])-roomLocalDirections[0],
                                    float(roomLocalDirections[3])-roomLocalDirections[2]),vec2(-1),vec2(1));
}
static int packMotion(vec2 move,bool dash){
 move=glm::clamp(move,vec2(-1),vec2(1));
 return (100+int(std::round(move.x*100)))*moveAxis+100+int(std::round(move.y*100))+(dash?moveDash:0);
}
static vec2 unpackMotion(int packed){
 packed%=moveDash;
 return {(packed/moveAxis-100)*.01f,(packed%moveAxis-100)*.01f};
}
static void queueRoomMovement(int seat,int sequence,int packed){
 if(!networkCoop||onlineSeat!=0||seat<0||seat>1||sequence<=applyingMove[seat]||packed<0||packed>=moveRadix)return;
 auto& inbox=roomMoveInbox[seat];
 if(!inbox.empty()&&sequence<=inbox.back().sequence)return;
 if(inbox.size()==7){
  if(inbox.front().packed>=moveDash)inbox[1].packed=inbox[1].packed%moveDash+moveDash;
  inbox.pop_front();
 }
 inbox.push_back({sequence,packed});
}
static double popRoomMovement(int seat){
 auto& inbox=roomMoveInbox[seat];
 if(inbox.empty())return 0;
 auto next=inbox.front();inbox.pop_front();
 return double(next.sequence)*moveRadix+next.packed;
}
static void applyRoomMovement(int seat,int sequence,int packed){
 if(!networkCoop||sequence<=applyingMove[seat]||packed<0||packed>=moveRadix)return;
 applyingMove[seat]=sequence;
 if(screen!=Screen::Play)return;
 vec2 movement=unpackMotion(packed);
 if(seat==0){
  stick=movement;
  if(packed>=moveDash)castle(movement);
 }else{
  partnerStick=movement;partnerDash=packed>=moveDash;
 }
}
static void finishRoomMotionTick(){
 roomMotionHalfTick=!roomMotionHalfTick;
 if(roomMotionHalfTick)return;
 confirmedMove=applyingMove;
 ++roomMotionRevision;
 if(networkCoop){
  if(roomLoadoutReady()){roomAuthoritative=snapshotLocalRook();authoritativeFloor=dungeon.generation;}
  stick=partnerStick={};partnerDash=false;
 }
}

static PredictedRook snapshotLocalRook(){
 GuestFighter fighter(onlineSeat==1);
 PredictedRook result;
 result.hop=knightHop;
 result.position={g.x,g.z};result.walkVelocity=walkVelocity;
 result.heading=ridingScooter()?scooter.yaw:g.heading;
 result.travel=travelDirection;result.castleDirection=castleDirection;
 result.phase=ranks[IllegalMove]!=0;result.crossed=castleChain.crossed;
 result.cooldown=castleCooldown;result.dash=castleTime;
 result.freeze=g.freeze;result.recoil=recoil;result.recoilDirection={g.dirX,g.dirZ};
 result.weaponPhase=g.phase;result.castleRecharge=castlePeriod();
 result.role=activeRole();result.castleScale=hasRelic(LongStep)?1.33f:1.f;
 result.steer=hasRelic(CounterBearing)?1.30f:1.f;
 result.boots=ranks[Boots];result.scooter=ridingScooter();result.alive=g.hp>0;
 return result;
}
static void predictRook(PredictedRook& state,vec2 movement,bool castling,float dt){
 if(!state.alive||dt<=0)return;
 const bool knight=state.role==PieceRole::Knight&&!state.scooter;
 const bool charged=state.dash<=0&&state.cooldown<=0;
 if(knight){
  castling=(castling||(state.hop.queued&&state.hop.air==0))&&state.hop.request();
  if(castling)state.hop.takeOff(charged);
 }
 if(castling&&!state.scooter&&(knight||charged))state.freeze=0;
 if(state.freeze>0){state.freeze=std::max(0.f,state.freeze-dt);return;}
 auto slide=[&](vec2 v){move(state.position.x,state.position.y,v.x,v.y,.35f);};
 if(state.recoil>.02f){
  slide(-state.recoilDirection*(state.recoil*dt));state.recoil/=1+dt*13.f;
 }
 if(state.scooter){
  state.heading=steerScooter(state.heading,movement.x,dt,state.steer);
  slide(scooterDirection(state.heading)*(scooterSpeed*(1+.06f*state.boots)*dt));
  return;
 }
 const vec2 before=state.position;
 float length=glm::length(movement);
 if(castling&&charged){
  state.crossed=false;state.dash=castleDuration;state.cooldown=state.castleRecharge;
  state.castleDirection=length>.05f?movement/length:state.travel;
 }
 state.cooldown=std::max(0.f,state.cooldown-dt);
 if(length>.1f)state.travel=movement/length;
 if(state.dash>0){
  const vec2 start=state.position;
  const float slice=std::min(dt,state.dash);
  strideAbility(state.role,state.castleDirection,movement,state.dash,castleDuration,slice,state.castleScale,
   [&](vec2 v){phaseStep(state.position.x,state.position.y,v,state.phase,state.crossed);});
  state.dash-=slice;
  if(state.dash<=0)carryCastle(state.role,state.castleDirection,movement,state.position-start,state.walkVelocity);
 }
 travelFighter(state.position.x,state.position.y,state.walkVelocity,movement,state.boots,dt,state.role,state.hop);
 if(knight)state.hop.step(dt,state.position-before,movement);
 const vec2 facing=knight&&state.hop.sliding()?state.walkVelocity:movement;
 if(facing!=vec2(0)&&state.weaponPhase>.6f)state.heading=atan2f(facing.x,facing.y);
 state.weaponPhase+=dt;
}
static void replayRoomMove(PredictedRook& rook,int command){
 vec2 movement=unpackMotion(command);
 predictRook(rook,movement,command>=moveDash,roomStep);
 predictRook(rook,movement,false,roomStep);
}
static void updateRemoteRook(float dt){
 if(!networkCoop||screen!=Screen::Play){roomRemoteVisualReady=false;return;}
 const vec2 next=onlineSeat==0?partnerPosition():vec2(g.x,g.z);
 if(!roomRemoteVisualReady||predictionFloor!=dungeon.generation||glm::distance(roomRemoteVisual,next)>1.1f)
  roomRemoteVisual=next;
 else{
  const vec2 eased=glm::mix(roomRemoteVisual,next,1.f-std::exp(-dt*33.f));
  roomRemoteVisual=dungeon.fits(eased.x,eased.y,.35f)?eased:next;
 }
 roomRemoteVisualReady=true;
}
static void updateLocalMovement(float dt){
 if(!networkCoop||!roomLoadoutReady()||screen!=Screen::Play){
  roomPartnerVisualReady=false;
  localMoveClock=0;localCastlePress=false;
  return;
 }
 if(predictionFloor!=dungeon.generation){
  predictionFloor=dungeon.generation;lastMotionRevision=-1;localMoveHistory.clear();
  roomCorrection={};localMoveClock=0;localCastlePress=false;
 }
 if(lastMotionRevision!=roomMotionRevision||!roomPartnerVisualReady){
  auto next=authoritativeFloor==dungeon.generation?roomAuthoritative:snapshotLocalRook();
  while(!localMoveHistory.empty()&&localMoveHistory.front().sequence<=confirmedMove[onlineSeat])
   localMoveHistory.pop_front();
  for(const auto& command:localMoveHistory)replayRoomMove(next,command.packed);
  vec2 error=roomPrediction.position-next.position;
  if(roomPartnerVisualReady&&glm::length(error)<.76f)
   roomCorrection=glm::clamp(roomCorrection+error,vec2(-.45f),vec2(.45f));
  else roomCorrection={};
  roomPrediction=next;lastMotionRevision=roomMotionRevision;
 }
 if(!roomPrediction.alive){
  roomPartnerVisualReady=false;
  localMoveHistory.clear();localCastlePress=false;localMoveClock=0;
  return;
 }
 const vec2 intent=localMovement();
 localMoveClock+=dt;
 while(localMoveClock>=moveInterval){
  localMoveClock-=moveInterval;
  const int packed=packMotion(intent,localCastlePress&&!roomDraftVisible());
  localCastlePress=false;
  if(packed==packMotion({},false)&&!roomPrediction.scooter&&roomPrediction.dash<=0&&roomPrediction.walkVelocity==vec2(0)&&localMoveHistory.empty())continue;
  if(localMoveHistory.size()>=90)localMoveHistory.pop_front();
  localMoveHistory.push_back({++localMoveSequence,packed});
  sendRoomInput(8,localMoveSequence,packed);
  replayRoomMove(roomPrediction,packed);
 }
 auto preview=roomPrediction;
 predictRook(preview,unpackMotion(packMotion(intent,false)),localCastlePress&&!roomDraftVisible(),localMoveClock);
 roomCorrection*=std::exp(-dt*21.f);
 vec2 displayed=preview.position+roomCorrection;
 roomPartnerVisual=dungeon.fits(displayed.x,displayed.y,.35f)?displayed:preview.position;
 roomLocalHop=preview.hop;
 roomLocalVelocity=preview.walkVelocity;roomLocalHeading=preview.heading;roomPartnerVisualReady=true;
}
