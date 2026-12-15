#pragma once

static bool lastOperator(){return night.campaign&&night.transmitted&&!inIncident();}
static bool secretEnding(){return lastOperator()||(endingEvidence!=0&&!inIncident());}
static Award endingAward(){
 if(lastOperator())return LastOperator;
 return endingEvidence==ShiftRegister?RegisterEnding:endingEvidence==ReservePower?LiftEnding:ShiftEnding;
}
static const char* endingTitle(){return secretEnding()?awards[endingAward()].name:"CROWN SECURED";}
static const char* endingCaption(){
 if(lastOperator())return "06:13 / WHITE HELD THE DOOR FOR BLACK.";
 if(endingEvidence==ShiftRegister)return "ALL ELEVEN NAMES MADE THE MORNING EDITION.";
 if(endingEvidence==ReservePower)return "THE LIFT CAME BACK WITH ELEVEN COATS.";
 return "AT 06:12 THE LAST WORKER CLOCKED OUT.";
}
static float endingDuration(){return secretEnding()&&!accessibilityMode?3.8f:0.f;}
static float victoryClock(){return screenAge-endingDuration();}
