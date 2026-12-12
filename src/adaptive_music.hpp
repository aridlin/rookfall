#pragma once
// One lock-free snapshot for the native callback. Cutoff in Hz, gain and
// transport speed in percent. Only the regular soundtrack uses this profile.
struct ScoreMix {
 unsigned cutoff=20000,gain=100,speed=100;
 unsigned pack()const{return cutoff|(gain<<16)|(speed<<24);}
 static ScoreMix unpack(unsigned v){return {v&65535,(v>>16)&255,v>>24};}
};
static std::atomic<unsigned> scoreControl{ScoreMix{}.pack()};
#ifdef __EMSCRIPTEN__
static void webScoreMix(unsigned cutoff,unsigned gain,unsigned speed);
#endif
static void publishScore(ScoreMix mix){
 scoreControl.store(mix.pack(),std::memory_order_relaxed);
#ifdef __EMSCRIPTEN__
 webScoreMix(mix.cutoff,mix.gain,mix.speed);
#endif
}
static float scorePressure=0,scoreAge=0;
static constexpr float freezeTail=.68f;
static bool freezeMusic=false;
static void refreshSoundtrack(bool focusedWindow);
static void updateScore(float dt){
 if(screen==Screen::WhiteOffer&&freezeMusic){
  float t=std::min(1.f,screenAge/freezeTail);
  float tail=(1-t)*(1-t);
  publishScore({unsigned(210+14500*tail),unsigned(100*tail),unsigned(30+70*tail)});
  if(t>=1){freezeMusic=false;refreshSoundtrack(true);}
  return;
 }
 if(screen!=Screen::Play||!sound||!soundtrack||debt.active||lineMusicActive||
    danceTime[0]>0||danceTime[1]>0||brassPartyAge>=0){
  if(screen==Screen::Title)scorePressure=0;
  if(scoreControl.load(std::memory_order_relaxed)!=ScoreMix{}.pack())publishScore({});
  scoreAge=0;
  return;
 }
 scoreAge+=dt;
 if(scoreAge<.05f)return;
 float danger=court.summoned&&!court.defeated?.8f:0;
 for(const auto& u:units){
  if(u.hp<=0)continue;
  auto proximity=[&](const Run& p){
   float dx=u.x-p.x,dz=u.z-p.z;
   return p.hp>0?std::max(0.f,1.f-(dx*dx+dz*dz)/49.f):0.f;
  };
  float nearestProximity=proximity(g);
  if(coopActive)nearestProximity=std::max(nearestProximity,proximity(guestRook));
  danger+=nearestProximity*(u.wind>0?.31f:.125f);
 }
 if(trial.phase==TrialPhase::Running)danger+=.35f;
 if(court.defeated)danger=0;
 // Fast attack, slower release keeps individual kills from pumping the mix.
 danger=std::min(1.f,danger);
 scorePressure+=(danger-scorePressure)*(1-expf(-scoreAge*(danger>scorePressure?3.6f:.55f)));
 scoreAge=0;
 constexpr unsigned district[]={10500,6100,9100,11500,8200,7100,12400,5200,7900,13800};
 unsigned base=route==Route::Archive?4700:route==Route::Subbasement?3600:
  route==Route::Treasury?12200:route==Route::Foundry?8800:district[(std::max(1,court.floor)-1)%10];
 publishScore({unsigned(base+(19000-base)*scorePressure),unsigned(78+22*scorePressure),100});
}
