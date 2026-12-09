#pragma once

static void counterScreen(){
 const float w=std::min(350.f,uw-22),x=(uw-w)*.5f,y=(uh-248)*.5f;
 char text[64];
 rect(x,y+3,w,25,black);rect(x+5,y+8,3,14,red);
 label(x+13,y+11,"RELIC COUNTER",1.20f,paper);
 snprintf(text,sizeof text,"%d MARKS",marks);
 label(x+w-13-labelWidth(text,1.05f),y+11,text,1.05f,paper);
 drawCounterStage(x,y+29,w,86);
 rect(x,y+115,w,1,black);
 float part=(w-counterTabGap*(counterStockSize-1))/counterStockSize;
 for(int slot=0;slot<counterStockSize;++slot){
  int item=counterItemAt(court.floor,court.seed,slot,counterShelf);
  float at=x+(part+counterTabGap)*slot;
  // The models and their labels are both valid targets.
  buttons.push_back({at,y+29,part,86,slot});
  const bool active=slot==(hovered>=0?hovered:focused),selected=counterSelection==slot;
  buttons.push_back({at,y+119,part,26,slot});
  rect(at,y+119,part,24,black);
  int face=selected?red:active?black:paper;
  rect(at+1,y+120,part-2,22,face);
  const char* name=counterOffers[item].tab;
  float stampWidth=std::min(part-4,labelWidth(name,.82f));
  fitLabel(at+(part-stampWidth)*.5f,y+128,stampWidth,name,.82f,face==paper?black:paper);
 }
 const int item=counterItemAt(court.floor,court.seed,counterSelection,counterShelf);
 const auto& offer=counterOffers[item];
 bool owned=ownsCounterItem(item),compatible=counterItemCompatible(item);
 bool available=!owned&&compatible&&marks>=offer.price;
 const int gap=offer.price-marks;
 const bool credit=!owned&&compatible&&counterCreditAvailable(gap);
 fitLabel(x+3,y+150,w-75,offer.name,1.18f,black);
 snprintf(text,sizeof text,"%d MARKS",offer.price);
 label(x+w-3-labelWidth(text,.88f),y+152,text,.88f,black);
 readingLine(x+3,y+165,w-6,offer.detail,.86f,black);
 if(!compatible)fitLabel(x+3,y+198,w-99,item==KnuckleItem?"LOCKED BY LONGGLASS":"LOCKED BY IVORY KNUCKLE",.76f,red);
 button(8,x+w-90,y+185,90,counterShelf?"STOCK 2 / 2":"STOCK 1 / 2");
 if(credit){
  snprintf(text,sizeof text,"TAB %d / DUE FLOOR %d",gap,court.floor+3+int((court.seed>>7)&1u));
  fitLabel(x+3,y+197,w-99,text,.80f,red);
 }else if(debt.marks){
  snprintf(text,sizeof text,"OWE %d / FLOOR %d",debt.marks,debt.due);
  fitLabel(x+3,y+197,w-99,text,.80f,red);
 }
 const char* buy=owned?"OWNED":!compatible?"LOCKED":available?"BUY":credit?"PUT ON TAB":"NEED MARKS";
 button(5,x,y+214,w*.25f,buy,available||credit);
 char next[32];snprintf(next,sizeof next,"FLOOR %d",court.floor+1);
 button(6,x+w*.25f+4,y+214,w*.35f-4,next);
 button(7,x+w*.60f+4,y+214,w*.40f-4,"SAVE & QUIT");
 if(saveError)label(x,y+242,"SAVE UNAVAILABLE",.78f,red);
}
