#pragma once

static void counterScreen(){
 constexpr const char* names[]={"COG","LOCKET","KNUCKLE","GLASS","SPINE","CHANGE","KUKIRIN","KIKO"};
 const float w=std::min(350.f,uw-22),x=(uw-w)*.5f,y=(uh-248)*.5f;
 char text[64];
 rect(x,y+3,w,25,black);rect(x+5,y+8,3,14,red);
 label(x+13,y+11,"RELIC COUNTER",1.20f,paper);
 snprintf(text,sizeof text,"%d MARKS",marks);
 label(x+w-13-labelWidth(text,1.05f),y+11,text,1.05f,paper);
 drawCounterStage(x,y+31,w,100);
 rect(x,y+130,w,1,black);
 float part=(w-8)/counterStockSize;
 for(int slot=0;slot<counterStockSize;++slot){
  int item=counterItemAt(court.floor,court.seed,slot);
  float at=x+part*slot+2*slot;
  // The models and their labels are both valid targets.
  buttons.push_back({at,y+33,part,98,slot});
  const bool active=slot==(hovered>=0?hovered:focused),selected=counterSelection==slot;
  buttons.push_back({at,y+134,part,26,slot});
  rect(at,y+134,part,24,black);
  int face=selected?red:active?black:paper;
  rect(at+1,y+135,part-2,22,face);
  float stampWidth=labelWidth(names[item],.82f);
  label(at+(part-stampWidth)*.5f,y+143,names[item],.82f,face==paper?black:paper);
 }
 const int item=counterItemAt(court.floor,court.seed,counterSelection);
 const auto& offer=counterOffers[item];
 bool owned=ownsCounterItem(item),compatible=counterItemCompatible(item);
 bool available=!owned&&compatible&&marks>=offer.price;
 label(x+3,y+166,offer.name,1.18f,black);
 snprintf(text,sizeof text,"%d MARKS",offer.price);
 label(x+w-3-labelWidth(text,.88f),y+168,text,.88f,black);
 readingLine(x+3,y+182,w-6,offer.detail,.86f,black);
 if(!compatible)label(x+3,y+199,item==KnuckleItem?"LOCKED BY LONGGLASS":"LOCKED BY IVORY KNUCKLE",.76f,red);
 const char* buy=owned?"OWNED":!compatible?"LOCKED":available?"BUY":"NEED MARKS";
 button(5,x,y+214,w*.25f,buy,available);
 char next[32];snprintf(next,sizeof next,"FLOOR %d",court.floor+1);
 button(6,x+w*.25f+4,y+214,w*.35f-4,next);
 button(7,x+w*.60f+4,y+214,w*.40f-4,"SAVE & QUIT");
 if(saveError)label(x,y+242,"SAVE UNAVAILABLE",.78f,red);
}
