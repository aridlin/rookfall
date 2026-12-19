#pragma once

static void drawConfetti(vec2 start,float age,int count,int seed){
 for(int i=0;i<count;++i){
  const float angle=hash(i+498+seed)*Pi*2.f;
  const float speed=35.f+hash(i+311+seed)*126.f;
  const vec2 at=start+vec2(cosf(angle)*speed*age,sinf(angle)*speed*age-38.f*age+43.f*age*age);
  if(at.x<0||at.x>uw||at.y<0||at.y>uh)continue;
  const float turn=angle+age*(3.f+hash(i+232+seed)*5.f);
  const vec2 side(cosf(turn)*4.f,sinf(turn)*4.f),end(-side.y*.34f,side.x*.34f);
  quad(ui,vec3(at-side-end,0),vec3(at+side-end,0),vec3(at+side+end,0),vec3(at-side+end,0),
       1,i%4==0?black:i%3==0?paper:red);
 }
}
static const char* unlockCategory(int category){
 if(category==0)return "ROOK SKIN";
 if(category==kikoCategory)return "KIKO™ COAT";
 if(category==themeCategory)return "THEME";
 if(category==AscensionUnlock)return "DIFFICULTY";
 if(category==SandboxUnlock)return "GAME MODE";
 if(category==PieceUnlock)return "PLAYABLE PIECE";
 if(category==HeirloomUnlock)return "HEIRLOOM";
 return names[category-1];
}
static void unlockReviewHud(){
 const auto& card=unlockCards[unlockCard];
 const float w=std::min(234.f,uw-24.f),h=218.f;
 const float x=(uw-w)*.5f,y=(uh-h)*.5f;
 const float slide=accessibilityMode?0.f:(1.f-smooth(0.f,.22f,unlockCardAge))*15.f;
 const float stageX=x+8,stageY=y+38,stageW=w-16,stageH=89;
 rect(x-2,y-2,w+4,2,red);rect(x-2,y+h,w+4,2,red);
 rect(x-2,y,2,h,red);rect(x+w,y,2,h,red);
 rect(x,y,w,35,black);
 const float reveal=accessibilityMode?1.f:smooth(0.f,unlockBurstTime,unlockCardAge);
 rect(x+w*(1.f-reveal)*.5f,y+33,w*reveal,2,red);
 rect(x,y+35,5,94,paper);rect(x+w-5,y+35,5,94,paper);
 rect(x,y+129,w,h-129,paper);
 rect(x+5,y+35,w-10,1,black);rect(x+5,y+128,w-10,1,black);
 if(card.category==themeCategory)rect(stageX,stageY+slide,stageW,stageH-slide,themeSwatch(card.style));
 else if(card.category==PieceUnlock||card.category==HeirloomUnlock){
  rect(stageX,stageY,stageW,stageH,paper);
  inkMask(stageX,stageY+58,stageW,31,.32f,39);
  coverPiece(uw*.5f,stageY+44+slide*.5f,88,PieceRole(card.style),2);
  if(card.category==HeirloomUnlock)rosterStamp(stageX+stageW-19,stageY+5,true);
 }
 else if(card.category<skinCategoryCount)skinStage(stageX,stageY+slide,stageW,stageH-slide,card.category,card.style,unlockCardAge+.58f);
 else{
  rect(stageX,stageY+slide,stageW,stageH-slide,black);
  upgradeIcon(card.category==AscensionUnlock?QuickCastle:UpgradeCount+KingBrand,
    uw*.5f-23.f,stageY+17.f+slide,2.85f,paper);
 }
 if(card.rare&&!accessibilityMode&&unlockCardAge>=unlockBurstTime&&unlockCardAge<1.6f)
  drawConfetti({uw*.5f,y+82},unlockCardAge-unlockBurstTime,46,int(unlockCard)*107);

 char count[24];
 snprintf(count,sizeof count,"%u / %u",unsigned(unlockCard+1),unsigned(unlockCards.size()));
 const float countWidth=labelWidth(count,.80f);
 fitLabel(x+11,y+10,w-30-countWidth,card.rare?"RARE UNLOCK":"UNLOCKED",1.58f,paper);
 label(x+w-11-countWidth,y+13,count,.80f,paper);
 fitLabel(x+12,y+137,w-24,unlockCategory(card.category),.84f,red);
 char tier[48];
 const char* name=card.name;
 if(card.category==AscensionUnlock){snprintf(tier,sizeof tier,"%s +%d",translated("ASCENSION"),card.style);name=tier;}
 fitLabel(x+12,y+151,w-24,name,1.66f,black);
 if(card.category==PieceUnlock)fitLabel(x+12,y+168,w-24,roleInfo[card.style].hint,.86f,black);
 if(card.category==HeirloomUnlock)fitLabel(x+12,y+168,w-24,"EQUIP IN ROSTER",.86f,black);
 const bool last=unlockCard+1==unlockCards.size();
 const float half=(w-24)*.5f;
 button(0,x+10,y+182,last?w-20:half,last?"CONTINUE":"NEXT",true);
 if(!last)button(1,x+14+half,y+182,half,"SKIP");
}
