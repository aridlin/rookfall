#pragma once

enum Award { FirstCapture, FirstCastle, FirstMint, RoyalCapture, PuzzleMate, DeepCourt,
             WorkshopFit, FullWorkshop, GateBroken, KnightFallen, FinalCrown, Ascendant, FlawlessCourt, MasterMinter, FullArsenal, TrialVictory, NinthCrown, TenthCrown, EliteCapture, BlackStandard, Unbroken, LoneBastion, EndlessWatch, RegisterEnding, LiftEnding, ShiftEnding, ComplexFeelings, PainfulMemories, LastOperator, FirstWeaponAward, PunchingBag=FirstWeaponAward+WeaponFeatCount, AwardCount };
static_assert((1u<<(PunchingBag-FirstWeaponAward))==punchingBagBit);
struct AwardInfo { const char* name; const char* goal; int icon; };
static constexpr AwardInfo awards[]={
 {"FIRST CAPTURE","TAKE YOUR FIRST PIECE",Hammer},
 {"SAFE SQUARE","CASTLE FOR THE FIRST TIME",QuickCastle},
 {"FRESH PRESS","FINISH A BRASS MINT",MintDies},
 {"CROWN TAKEN","DEFEAT A DUNGEON BOSS",CrownBreaker},
 {"CHECKMATE","SOLVE THE ARBITER'S TRIAL",Piercing},
 {"DEEP COURT","REACH FLOOR SIX",Plating},
 {"FITTED OUT","BUY A WORKSHOP ITEM",Spring},
 {"FULL WORKSHOP","OWN EVERY WORKSHOP ITEM",SteelSpool},
 {"OPEN THE GATES","DEFEAT THE GATEKEEPER",WideSweep},
 {"GROUNDED","DEFEAT THE HOLLOW KNIGHT",Grounding},
 {"FINAL CROWN","COMPLETE THE STANDARD RUN",CrownBreaker},
 {"ASCENDANT","WIN AT DIFFICULTY +1 OR HIGHER",QuickCastle},
 {"FLAWLESS COURT","WIN WITHOUT TAKING DAMAGE",Plating},
 {"MASTER MINTER","FINISH EVERY CAMPAIGN MINT",MintDies},
 {"FULL ARSENAL","FILL ALL THREE WEAPON SLOTS",SteelSpool},
 {"PASSED THE TEST","WIN A SIDE CHAMBER TRIAL",Counterplay},
 {"NINTH CROWN","WIN THE NINE-FLOOR CAMPAIGN",CrownBreaker},
 {"TENTH CROWN","WIN THE TEN-FLOOR CAMPAIGN",Overclock},
 {"BREAK THE GUARD","CAPTURE AN ELITE PIECE",Counterplay},
 {"BLACK STANDARD","WIN AT MAXIMUM ASCENSION",CrownBreaker},
 {"UNBROKEN","WIN AT +3 OR HIGHER WITHOUT TAKING DAMAGE",Plating},
 {"LONE BASTION","WIN AT +2 OR HIGHER WITH ONE WEAPON EQUIPPED",Hammer},
 {"ENDLESS WATCH","REACH FLOOR 15 IN ENDLESS",ArcLance},
 {"PUBLIC RECORD","WIN WITH THE REGISTER ONLY",MintDies},
 {"RETURN SERVICE","WIN WITH RESERVE POWER ONLY",Grounding},
 {"SHIFT ENDED","WIN WITH BOTH SEALED FLOORS RESTORED",CrownBreaker},
 {"COMPLEX FEELINGS OF A DEMON","HEAR BUNT BLACK MENTION WHITE",LastDeal},
 {"PAINFUL MEMORIES- GET LOST!","HEAR BUNT BLACK'S OLD NAME",LoadedDice},
 {"LAST OPERATOR","LEAVE CAMERA ZERO RUNNING",Grounding},
 {"HAT TRICK","CAPTURE 3 PIECES IN ONE HAMMER SWING",Hammer},
 {"WRONG BALL","DRIVE A PIECE INTO ANOTHER WITH PILE DRIVER",PileDriver},
 {"COURT ADJOURNED","FINISH A DUNGEON BOSS WITH A HAMMER SWING",CrownBreaker},
 {"TABLE FOR FOUR","HIT 4 PIECES WITH ONE CHAIR SWING",WideSweep},
 {"BEHIND YOU","CAPTURE A PIECE BEHIND YOU WITH THE CHAIR",Chair},
 {"RESERVED SEATING","CAPTURE AN ELITE WITH THE CHAIR",Counterweight},
 {"OFF THE WALL","CAPTURE A PIECE WITH A BANK SHOT CARD",Piercing},
 {"DEAD MAN'S HAND","CAPTURE A PIECE WITH A LAST DEAL CARD",LastDeal},
 {"THREE OF A KIND","HIT 3 PIECES WITH ONE CARD",StraightFlush},
 {"TAKE IT BACK","CAPTURE A PIECE ON THE YO-YO'S RETURN",RatchetReturn},
 {"ROUND TRIP","HIT THE SAME PIECE OUT AND BACK WITH THE YO-YO",SteelSpool},
 {"GROUP DISCOUNT","HIT 3 PIECES ON ONE YO-YO RETURN",LongString},
 {"SINGLE FILE","HIT 3 PIECES WITH ONE RIVET",BoredBarrel},
 {"HANG IT UP","PIN A PIECE TO A WALL WITH PNEUMATIC BOLT",PneumaticBolt},
 {"SPECIAL DELIVERY","CAPTURE FROM 5 UNITS AWAY WITH A RIVET",RivetGun},
 {"POWER CUT","INTERRUPT AN ATTACK WITH HOT FOCUS",ArcFocus},
 {"PLUS ONE","CAPTURE THE SECOND TARGET OF AN ARC PULSE",ArcBridge},
 {"PASS IT ON","CAPTURE A PIECE WITH A LIVE WIRE CHAIN",LiveWire},
 {"SECURITY DEPOSIT","BREAK A WALL FIXTURE WITH A BOMB",Bomb},
 {"SURPRISE PARTY","CAPTURE 3 PIECES IN ONE BOMB BLAST",BellowsBomb},
 {"DO NOT DISTURB","INTERRUPT TWO WIND-UPS WITH ONE BLAST",PercussionFuse},
 {"PUNCHING BAG","DIE FOUR RUNS IN A ROW",Plating}
};
static_assert(std::size(awards)==AwardCount&&(1u<<FirstWeaponAward)-1u<=runAwardMask);
static int awardQueue[AwardCount],awardRead=0,awardWrite=0;
static constexpr float awardDuration=3.8f;
static float awardAge=0;
static constexpr Award weaponAward(WeaponFeat feat){return Award(FirstWeaponAward+feat);}
static bool hasAward(uint32_t classic,uint32_t feats,int id){
 return id>=FirstWeaponAward?(feats&(1u<<(id-FirstWeaponAward))):(classic&(1u<<id));
}
static bool unlockedAward(int id){return hasAward(profile.awards,profile.feats,id);}
static bool awardVisible(int id){
 return (id!=ComplexFeelings&&id!=PainfulMemories&&id!=LastOperator)||unlockedAward(id);
}
static int awardPages(){
 const int count=AwardCount-!unlockedAward(ComplexFeelings)-!unlockedAward(PainfulMemories)-!unlockedAward(LastOperator);
 return (count+awardsPerPage-1)/awardsPerPage;
}
static bool unlockAward(Award id){
 if(sandboxRun||coopActive||unlockedAward(id))return false;
 if(id>=FirstWeaponAward){
  const uint32_t bit=1u<<(id-FirstWeaponAward);
  profile.feats|=bit;
  runUnlocks.feats|=bit;
 }else{
  profile.awards|=1u<<id;
  if(id!=WorkshopFit&&id!=FullWorkshop)runUnlocks.awards|=1u<<id;
 }
 if(awardRead==awardWrite)awardRead=awardWrite=0;
 awardQueue[awardWrite++%AwardCount]=id;
 renderRequested=true;
 return true;
}
static void recordDefeat(){
 recordRunResult(runWon?RunResult::Endless:RunResult::Defeat);
 if(std::all_of(profile.history.begin(),profile.history.begin()+4,
     [](const RunRecord& r){return r.result==RunResult::Defeat;}))unlockAward(PunchingBag);
}
static bool collectWeaponFeats(){
 uint32_t earned=pendingFeats&~profile.feats;
 pendingFeats=0;
 bool changed=false;
 for(;earned;earned&=earned-1)changed|=unlockAward(weaponAward(WeaponFeat(__builtin_ctz(earned))));
 return changed;
}
static void tickAwards(float dt){
 if(awardRead==awardWrite)return;
 if(awardAge==0&&sound)playClip(AwardCue,.52f);
 awardAge+=dt;
 if(awardAge>=awardDuration){++awardRead;awardAge=0;}
 renderRequested=true;
}
