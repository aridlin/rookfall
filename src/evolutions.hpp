#pragma once
// The original forms are also the presets for the fixed-loadout incidents.
// The support is retained only for those presets and pre-v37 save migration.
struct Evolution { int support; const char *name,*effect; int quota; const char *alternative,*detail; };
static constexpr Evolution evolutions[]={
 {QuickCastle,"PILE BELL","A CASTLE CHECK RINGS OUT A HAMMER ECHO.",36,"AFTERBURN","KILLS SEND A SHOCKWAVE THROUGH NEARBY ENEMIES."},
 {Boots,"TURNSTILE","A SWEEP ALSO CATCHES PIECES CLOSE BEHIND YOU.",28,"EJECTOR","SWEEPS LAUNCH FOES. HIT THEM IN THE AIR FOR +3."},
 {Spring,"SEVEN HIGH","THROW A FAN OF SEVEN CARDS.",36,"RECALL","CARDS FLY BACK TO YOU ON THEIR FIRST WALL HIT."},
 {FieldCoil,"DRAGNET","THE RETURN SNARES THE FIRST PIECE IT HITS.",26,"DOUBLE TAKE","HIT THE SAME PIECE BOTH WAYS FOR +3 DAMAGE."},
 {Spring,"BREACH PRESS","FIRST HIT STUNS EVEN A BRACED SENTRY.",26,"RAIL MAIL","PIERCE THREE TARGETS. GAIN DAMAGE ON EACH HIT."},
 {FieldCoil,"CROSSWIRE","EVERY FIFTH PULSE JUMPS TO A NEIGHBOR.",40,"FURNACE","HOLD THE BEAM ON ONE TARGET FOR EXTRA DAMAGE."},
 {QuickCastle,"EXIT CHARGE","STOP A WIND-UP TO HALVE CASTLE WAIT.",16,"IMPLOSION","PULL THE BLAST TOWARD THE CENTER. +2 IN THE CORE."}
};
static_assert(std::size(evolutions)==weaponKinds);
struct Mastery {
 uint16_t kills[weaponKinds]{};
 uint8_t form[weaponKinds]{};
 bool ready(int slot)const{return !form[slot]&&kills[slot]>=evolutions[slot].quota;}
 bool valid()const{
  for(int i=0;i<weaponKinds;i++)if(form[i]>2||(form[i]&&kills[i]<evolutions[i].quota))return false;
  return true;
 }
 void preset(int slot){kills[slot]=evolutions[slot].quota;form[slot]=1;}
};
static Mastery mastery;
static bool evolved(int slot){return mastery.form[slot]!=0&&rankOf(weaponUpgradeIds[slot])>0;}
static bool classicForm(int slot){return mastery.form[slot]==1&&evolved(slot);}
static bool alternateForm(int slot){return mastery.form[slot]==2&&evolved(slot);}
static unsigned evolvedMask(){
 unsigned mask=0;
 for(int i=0;i<weaponKinds;i++)if(evolved(i))mask|=1u<<i;
 return mask;
}
static const char* formName(int slot,int path){
 return path==2?evolutions[slot].alternative:evolutions[slot].name;
}
static const char* formDetail(int slot,int path){
 return path==2?evolutions[slot].detail:evolutions[slot].effect;
}
static void creditWeaponKill(int slot){
 if(slot>=0&&slot<weaponKinds&&rankOf(weaponUpgradeIds[slot])&&mastery.kills[slot]<65535)++mastery.kills[slot];
}
