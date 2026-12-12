#pragma once
enum class PieceRole : uint8_t { Rook, Knight, Bishop, Pawn, Queen, Count };
struct RoleInfo {
 const char* name;
 const char* ability;
 const char* hint;
 int actor;
 float pace,reach,recharge;
};
static constexpr RoleInfo roleInfo[]={
 {"ROOK","CASTLE","CHECK TO STUN AND HALVE RECHARGE",2,1,1,1},
 {"KNIGHT","LEAP","L-SHAPED LEAP / STUN ON LANDING",3,.98f,1.52f,1.15f},
 {"BISHOP","SLIDE","FASTER DIAGONALS / CHECK RESETS SLIDE",1,.97f,1.22f,1.12f},
 {"PAWN","STEP","SHORT STEP / TRIPLE CHECK DAMAGE",0,1.09f,.64f,.58f},
 {"QUEEN","SWEEP","STEER THE DASH / PUSH ENEMIES BACK",7,1.02f,1.36f,1.35f},
};
static constexpr int roleCount=int(PieceRole::Count);
static_assert(std::size(roleInfo)==roleCount);
static PieceRole chosenRole=PieceRole::Rook;
static std::array<PieceRole,2> roles{};
static PieceRole activeRole(){return roles[guestFighterActive?1:0];}
static const RoleInfo& roleData(PieceRole role){return roleInfo[int(role)];}
static int playerActor(PieceRole role,int skinActor){return role==PieceRole::Rook?skinActor:roleData(role).actor;}
static float rolePace(PieceRole role,vec2 input){
 float speed=roleData(role).pace;
 if(role==PieceRole::Bishop){
  float length2=glm::dot(input,input);
  if(length2>.001f)speed+=.25f*std::abs(2*input.x*input.y)/length2;
 }
 return speed;
}
// Split the knight's stride at the corner even on a frame crossing the bend.
// Integrate the same displacement on the authoritative and predicted paths.
template<class Slide> static void strideAbility(PieceRole role,vec2& direction,vec2 input,float remaining,float duration,float slice,float scale,Slide slide){
 float speed=(4.f+8.f*remaining/duration)*scale*roleData(role).reach;
 if(role==PieceRole::Knight){
  vec2 longLeg=std::abs(direction.x)>std::abs(direction.y)?vec2(direction.x>0?1:-1,0):vec2(0,direction.y>0?1:-1);
  vec2 turn(-longLeg.y,longLeg.x);
  if(glm::dot(turn,direction)<0)turn=-turn;
  float first=std::clamp(remaining-duration*.45f,0.f,slice);
  if(first>0)slide(longLeg*(speed*first));
  if(first<slice)slide(turn*(speed*(slice-first)));
 }else{
  if(role==PieceRole::Queen&&glm::dot(input,input)>.04f){
   vec2 steer=direction+glm::normalize(input)*(slice*14);
   if(glm::dot(steer,steer)>.001f)direction=glm::normalize(steer);
  }
  slide(direction*(speed*slice));
 }
}
