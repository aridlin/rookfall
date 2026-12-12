#pragma once

enum Award { FirstCapture, FirstCastle, FirstMint, RoyalCapture, PuzzleMate, DeepCourt,
             WorkshopFit, FullWorkshop, GateBroken, KnightFallen, FinalCrown, Ascendant, FlawlessCourt, MasterMinter, FullArsenal, TrialVictory, NinthCrown, TenthCrown, EliteCapture, BlackStandard, Unbroken, LoneBastion, EndlessWatch, RegisterEnding, LiftEnding, ShiftEnding, AwardCount };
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
 {"SHIFT ENDED","WIN WITH BOTH SEALED FLOORS RESTORED",CrownBreaker}
};
static_assert(std::size(awards)==AwardCount&&(1u<<AwardCount)-1u<=runAwardMask);
static int awardQueue[AwardCount],awardRead=0,awardWrite=0;
static constexpr float awardDuration=3.8f;
static float awardAge=0;
static bool unlockedAward(int id){return (profile.awards&(1u<<id))!=0;}
static bool unlockAward(Award id){
 if(sandboxRun||coopActive||unlockedAward(id))return false;
 profile.awards|=1u<<id;
 if(id!=WorkshopFit&&id!=FullWorkshop)runUnlocks.awards|=1u<<id;
 awardQueue[awardWrite++]=id;
 renderRequested=true;
 return true;
}
static void tickAwards(float dt){
 if(awardRead==awardWrite)return;
 if(awardAge==0&&sound)playClip(AwardCue,.52f);
 awardAge+=dt;
 if(awardAge>=awardDuration){++awardRead;awardAge=0;}
 renderRequested=true;
}
