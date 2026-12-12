#pragma once

static bool coopActive=false,guestFighterActive=false,networkCoop=false;
struct OnlineDraft {bool pending=false;int revision=0;};
static std::array<OnlineDraft,2> onlineDrafts{};
static unsigned onlineRoyalPicked=0,roomLoadouts=0;
static bool roomLoadoutReady(){return !networkCoop||roomLoadouts==3;}
static Run guestRook{};
static vec2 partnerMove{},partnerStick{};
static bool partnerDash=false;
static int coopDraftSeat=0;
static std::array<int,2> coopSkins{};
static vec2 partnerPosition(){return {guestRook.x,guestRook.z};}

static void resetPartnerPosition(){
 guestRook.x=g.x+.55f;guestRook.z=g.z;
 if(!dungeon.fits(guestRook.x,guestRook.z,.35f))guestRook.x=g.x;
 partnerMove=partnerStick={};partnerDash=false;
}

struct GuestFlow {
 std::array<short,Dungeon::area> distance{};
 std::array<int,Dungeon::area> queue{};
 int source=-1,count=0;
 unsigned generation=0;
 void update(){
  auto cell=Dungeon::cell(guestRook.x,guestRook.z);
  int at=Dungeon::index(cell.x,cell.z);
  if(generation==dungeon.generation&&at==source)return;
  generation=dungeon.generation;source=at;
  dungeon.flood(source,distance,queue,count);
 }
};
static GuestFlow guestFlow;
static const std::array<short,Dungeon::area>& fighterDistance(){
 return guestFighterActive?guestFlow.distance:dungeon.distance;
}

// Team effects run on simulation time. Never use presentation or network
// arrival times to decide which player made a follow-up.
struct TeamPlay {
 struct Tag {float remaining=0;int seat=-1;};
 std::array<Tag,N> tags{};
 float dashWindow[2]{},rescue=0,notice=0;
 unsigned rescued=0;
 int rescuerHits=0;
 enum Event { None, FollowUp, Tandem, Revived } event=None;
 unsigned serial=0;
 void signal(Event cue){
  if(notice>.45f&&cue<event)return;
  event=cue;notice=1.18f;++serial;
 }
};
static TeamPlay teamPlay;
static constexpr float rescueDuration=1.45f,rescueRadius=1.40f;
