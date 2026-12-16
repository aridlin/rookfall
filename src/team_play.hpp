#pragma once

// A second player must connect before the first hit expires. A negative
// timer is a per-target lockout so rapid continuous hits cannot chain it.
static int teamDamage(Unit& unit,int amount){
 if(!coopActive||g.hp<=0||guestRook.hp<=0||amount<=0)return amount;
 const int seat=guestFighterActive?1:0;
 for(int i=0;i<N;++i)if(&units[i]==&unit){
  auto& tag=teamPlay.tags[i];
  if(tag.remaining<0)return amount;
  if(tag.remaining>0&&tag.seat!=seat){
   tag={-1.25f,-1};
   emitBurst(BurstKind::Fork,unit.x,.82f+unit.y,unit.z);
   teamPlay.signal(TeamPlay::FollowUp);
   return amount+2;
  }
  tag={.42f,seat};
  break;
 }
 return amount;
}
static void stepTeam(float dt){
 auto& t=teamPlay;
 t.notice=std::max(0.f,t.notice-dt);
 for(int i=0;i<N;++i){
  auto& tag=t.tags[i];
  if(units[i].hp<=0)tag={};
  else if(tag.remaining<0)tag.remaining=std::min(0.f,tag.remaining+dt);
  else tag.remaining=std::max(0.f,tag.remaining-dt);
 }
 const bool hostDown=g.hp<=0,guestDown=guestRook.hp<=0;
 if(!hostDown&&!guestDown&&t.dashWindow[0]>0&&t.dashWindow[1]>0){
  // Both abilities have already started. Apply the bonus to both seats
  // together, after leaving the guest's build scope.
  castleCooldown*=.60f;guestBuild.castleCooldown*=.60f;
  for(Run* fighter:{&g,&guestRook}){
   fighter->inv=std::max(fighter->inv,.52f);
   emitBurst(BurstKind::Check,fighter->x,.27f,fighter->z);
  }
  t.signal(TeamPlay::Tandem);
  t.dashWindow[0]=t.dashWindow[1]=0;
 }
 for(auto& window:t.dashWindow)window=hostDown||guestDown?0:std::max(0.f,window-dt);
 const unsigned bit=guestDown?2u:1u;
 if(hostDown==guestDown||(t.rescued&bit)){t.rescue=0;return;}
 const int hits=hostDown?guestBuild.hits:court.hits;
 const bool interrupted=t.rescue>0&&hits!=t.rescuerHits;
 t.rescuerHits=hits;
 if(interrupted||glm::distance(vec2(g.x,g.z),partnerPosition())>rescueRadius||
    !dungeon.clear(g.x,g.z,guestRook.x,guestRook.z,.12f)){
  t.rescue=0;return;
 }
 t.rescue+=dt;
 if(t.rescue<rescueDuration)return;
 t.rescue=0;t.rescued|=bit;
 GuestFighter fighter(guestDown);
 balance::heal(g.hp,std::min(3.f,float(court.maxHP())));
 g.inv=1.5f;g.freeze=0;
 pieceMove={};knightHop={};hammerWave={};castleTime=0;castleCanCheck=false;castleChain={};walkVelocity={};recoil=0;
 emitBurst(BurstKind::Repair,g.x,.55f,g.z);
 t.signal(TeamPlay::Revived);
}
