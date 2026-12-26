#pragma once
enum class PieceRole : uint8_t { Rook, Knight, Bishop, Pawn, Queen, Fishguy, Count };
struct RoleInfo {
 const char* name;
 const char* ability;
 const char* hint;
 int actor;
 float pace,reach,recharge;
};
static constexpr RoleInfo roleInfo[]={
 {"ROOK","CASTLE","CHECK TO STUN AND HALVE RECHARGE",2,1,1,1},
 {"KNIGHT","JUMP","CHAIN HOPS / AIR HAMMER SHOCKWAVE",3,.98f,.38f,1.15f},
 {"BISHOP","BLINK","BLINK / TAP AGAIN TO CUT BACK",1,.97f,1,1.22f},
 {"PAWN","PARRY","BLOCK A HIT TO BECOME A QUEEN",0,1.09f,1,.85f},
 {"QUEEN","ORBIT","ORBIT THREE PIECES / TAP TO RECALL",7,1.02f,1,1.6f},
 {"FISHGUY","SCOOP","FACE A HIT TO POWER UP YOUR SWEEP",8,1.f,1.f,1.05f},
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
