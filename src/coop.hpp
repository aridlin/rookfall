#pragma once

// A shared feed and shared health bar keep the two players in the same fight.
struct CoopPartner {
 vec2 position{},facing{0,-1},dashDirection{};
 float cooldown=0,dash=0,dashCooldown=0,swing=0;
};
static bool coopActive=false;
static CoopPartner partner;
static constexpr float coopLeash=2.65f;
static vec2 partnerMove{},partnerStick{};
static bool partnerDash=false;

static void resetPartner(){
 partner={};
 partner.position={g.x+.55f,g.z};
 if(!dungeon.fits(partner.position.x,partner.position.y,.30f))partner.position={g.x,g.z};
 partnerMove=partnerStick={};partnerDash=false;
}
static vec2 stayWithPartner(vec2 position,vec2 other,vec2 movement){
 vec2 separation=position-other;
 float distance=glm::length(separation);
 if(distance>coopLeash-.12f){
  vec2 outward=separation/distance;
  float away=glm::dot(movement,outward);
  if(away>0)movement-=outward*away*std::clamp((distance-coopLeash+.12f)/.12f,0.f,1.f);
 }
 return movement;
}
