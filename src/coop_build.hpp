#pragma once

struct GuestBuild {
 Mastery mastery{};
 std::array<Shot,P> cards{};
 RivetShot rivet{};
 SpoolState spool{};
 ScooterState scooter{};
 PomeranianState dog{};
 float cool[weaponKinds]{},recoil=0,guard=0,echoAt=-1,echoX=0,echoZ=0;
 float castleCooldown=0,castleTime=0;
 KnightHop hop;
 PieceMove skill;
 HammerWave wave;
 CastleImpact castleImpact;
 CastleChain castleChain;
 PassState passes;
 MiracleState miracles;
 vec2 travelDirection{0,-1},castleDirection{0,-1},walkVelocity{};
 unsigned castleChecks=0,spoolStrikes=0,cardStrikes=0,scooterBumps=0;
 bool castleCanCheck=false,scooterContact=false,yoyoUnlocked=false;
 int arcTarget=-1;
 float arcAge=0;
 BombState bomb;
 DrivenPiece driven;
 int ranks[UpgradeCount]{},offers[3]{-1,-1,-1},previousOffers[3]{-1,-1,-1};
 int lastMinorUpgrade=-1;
 unsigned minorGrantSerial=0;
 std::bitset<64> banished{};
 uint32_t relics=0;
 uint8_t disabled=0;
 int vitality=0,temper=0,magnet=0,hits=0,blocked=0,lastLoss=0;
 float hurt=0,block=0,bearingX=0,bearingZ=0;
};
static GuestBuild guestBuild;

// Use the same movement, weapons and upgrade rules for both rooks. Only
// fighter data changes scope. The dungeon, enemies and drops stay shared.
struct GuestFighter {
 explicit GuestFighter(bool useGuest=true):active(useGuest){if(active)exchange();}
 ~GuestFighter(){if(active)exchange();}
 GuestFighter(const GuestFighter&)=delete;
 GuestFighter& operator=(const GuestFighter&)=delete;
private:
 bool active;
 static void exchange(){
  guestFighterActive=!guestFighterActive;
  using std::swap;
  auto& player=guestBuild;
  swap(g,guestRook);swap(mastery,player.mastery);
  std::swap_ranges(std::begin(shots),std::end(shots),player.cards.begin());
  swap(rivetShot,player.rivet);swap(spool,player.spool);swap(arcTarget,player.arcTarget);swap(arcAge,player.arcAge);swap(bomb,player.bomb);swap(driven,player.driven);
  swap(scooter,player.scooter);swap(dog,player.dog);
  swap(cool,player.cool);swap(recoil,player.recoil);swap(guardTimer,player.guard);
  swap(echoAt,player.echoAt);swap(echoX,player.echoX);swap(echoZ,player.echoZ);
  swap(castleCooldown,player.castleCooldown);swap(castleTime,player.castleTime);
  swap(walkVelocity,player.walkVelocity);swap(travelDirection,player.travelDirection);swap(castleDirection,player.castleDirection);
  swap(passes,player.passes);
  swap(miracles,player.miracles);
  swap(castleChain,player.castleChain);
  swap(castleImpact,player.castleImpact);
  swap(pieceMove,player.skill);
  swap(knightHop,player.hop);swap(hammerWave,player.wave);
  swap(castleCanCheck,player.castleCanCheck);swap(castleChecks,player.castleChecks);
  swap(cardStrikes,player.cardStrikes);swap(spoolStrikes,player.spoolStrikes);
  swap(scooterContact,player.scooterContact);swap(scooterBumps,player.scooterBumps);
  swap(lastMinorUpgrade,player.lastMinorUpgrade);swap(minorGrantSerial,player.minorGrantSerial);
  swap(ranks,player.ranks);swap(offers,player.offers);swap(previousOffers,player.previousOffers);
  swap(banishedUpgrades,player.banished);swap(carriedRelics,player.relics);swap(disabledLoadout,player.disabled);swap(spoolUnlocked,player.yoyoUnlocked);
  swap(court.vitality,player.vitality);swap(court.temper,player.temper);swap(court.magnet,player.magnet);
  swap(court.hits,player.hits);swap(court.blocked,player.blocked);swap(court.lastLoss,player.lastLoss);
  swap(court.hurt,player.hurt);swap(court.block,player.block);
  swap(court.bearingX,player.bearingX);swap(court.bearingZ,player.bearingZ);
 }
};
static void hurtPartner(float x,float z,int amount,int source,int enemy){
 GuestFighter fighter;
 hurtRook(x,z,amount,source,false,enemy);
}
static void resetPartner(){
 guestBuild={};guestBuild.yoyoUnlocked=spoolUnlocked;guestRook=g;coopDraftSeat=0;
 std::copy(std::begin(ranks),std::end(ranks),guestBuild.ranks);
 // Hammer, Chair and Cards live in Run and copied with guestRook. The other
 // four starters live in the fighter's rank array and must travel as well.
 const int slot=int(g.weapon);
 if(slot>=SpoolSlot&&slot<weaponKinds)guestBuild.ranks[weaponUpgradeIds[slot]]=rankOf(weaponUpgradeIds[slot]);
 resetPartnerPosition();
}
static bool guestNeedsRepair(){return guestRook.hp<6+2*guestBuild.vitality;}
static void creditGuestSeal(){GuestFighter fighter;sealRewards();}
static void repairPartner(){GuestFighter fighter;applyRepair();}
static float guestPickupRange(Loot type){
 if(type==Loot::Crown)return .86f;
 if(type==Loot::Repair)return .58f;
 return (type==Loot::Seal?2.45f:2.f)+.7f*guestBuild.magnet+coilReach(guestBuild.ranks[FieldCoil]);
}
