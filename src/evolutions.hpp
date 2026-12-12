#pragma once
// Derive from the active fighter. Guest swaps and old checkpoints need no new state.
struct Evolution { int support; const char *name,*effect; };
static constexpr Evolution evolutions[]={
 {QuickCastle,"PILE BELL","A CASTLE CHECK RINGS OUT A HAMMER ECHO."},
 {Boots,"TURNSTILE","A SWEEP ALSO CATCHES PIECES CLOSE BEHIND YOU."},
 {Spring,"SEVEN HIGH","TWO EXTRA CARDS ON THE EDGES OF EACH FAN."},
 {FieldCoil,"DRAGNET","THE RETURN SNARES THE FIRST PIECE IT HITS."},
 {Spring,"BREACH PRESS","FIRST HIT STUNS EVEN A BRACED SENTRY."},
 {FieldCoil,"CROSSWIRE","EVERY FIFTH PULSE JUMPS TO A NEIGHBOR."},
 {QuickCastle,"EXIT CHARGE","STOP A WIND-UP TO HALVE CASTLE WAIT."}
};
static_assert(std::size(evolutions)==weaponKinds);
static bool evolved(int slot){
 return rankOf(weaponUpgradeIds[slot])>=3&&rankOf(evolutions[slot].support)>0;
}
static unsigned evolvedMask(){
 unsigned mask=0;
 for(int i=0;i<weaponKinds;i++)if(evolved(i))mask|=1u<<i;
 return mask;
}

// A single support (e.g. Quick Castle) may finish two recipes at once.
// Preview without mutating ranks or consuming any of the room's random stream.
static unsigned finishesRecipes(int id){
 unsigned result=0;
 for(int slot=0;slot<weaponKinds;++slot){
  const int weapon=weaponUpgradeIds[slot],support=evolutions[slot].support;
  if((id==weapon&&rankOf(weapon)==2&&rankOf(support)>0)||
     (id==support&&!rankOf(support)&&rankOf(weapon)>=3))result|=1u<<slot;
 }
 return result;
}
