#pragma once

// Keep the full set of rules visible on touch screens and before selection.
static void drawRunSetup(){
 const bool local=setupParent==Screen::Multiplayer;
 const float w=std::min(287.f,uw-18),x=(uw-w)*.5f,y=(uh-240)*.5f;
 char line[256];
 rect(x+3,y+4,w,240,black);
 rect(x,y,w,240,black);
 rect(x+1,y+30,w-2,209,paper);
 inkMask(x+w*.58f,y,w*.42f,30,.30f,39);
 fitLabel(x+10,y+9,w*.52f,"DIFFICULTY",1.58f,paper);
 snprintf(line,sizeof line,"%s +%d",translated("ASCENSION"),selectedDifficulty);
 rect(x+w*.62f,y+7,w*.34f,16,black);
 fitLiteral(x+w*.64f,y+12,w*.31f,line,.86f,paper);
 upgradeIcon(weaponUpgradeIds[starting],x+9,y+33,.83f,black);
 snprintf(line,sizeof line,"%s  /  %s",translated(roleData(localRole()).name),translated(names[starting]));
 fitLiteral(x+28,y+36,w-37,line,.95f,black);
 static constexpr const char* rules[][2]={
  {"FULL WORKSHOP BONUSES","NORMAL WAVES AND HEALING"},
  {"NO PASSIVES / KEEP KIT AND COMPANION","FASTER WAVES / ELITES FROM FLOOR 2"},
  {"NO STARTING BONUSES OR FREE FLOOR HEAL","FASTEST WAVES / ELITES FROM FLOOR 1"}
 };
 for(int i=0;i<3;i++){
  const float top=y+50+i*50;
  const bool active=(hovered>=0?hovered:focused)==i;
  const auto preset=RunPreset(i);
  const bool picked=previewPreset==preset;
  buttons.push_back({x+8,top,w-16,46,i});
  rect(x+8,top,w-16,46,active?red:black);
  rect(x+9,top+1,w-18,44,picked?black:paper);
  const int text=picked?paper:black;
  const float left=x+39;
  if(picked||active)rect(x+8,top,3,46,red);
  // A file of rising bars doubles as a difficulty marker at small sizes.
  for(int j=0;j<3;j++){
   int h=9+7*j;
   rect(x+15+j*6,top+34-h,4,h,text);
   if(j>i)rect(x+15.8f+j*6,top+35-h,2.4f,h-2,picked?black:paper);
  }
  fitLabel(left,top+5,w-132,presetName(preset),1.25f,text);
  if(!local){
   snprintf(line,sizeof line,"+%d%% %s",brassBonus(selectedDifficulty)+presetBrass(preset),translated("BRASS"));
   float width=std::min(w*.37f,literalWidth(line,.85f)+10);
   rect(x+w-14-width,top+4,width,12,picked?red:black);
   fitLiteral(x+w-9-width,top+7,width-9,line,.85f,paper);
  }
  for(int row=0;row<2;row++)fitLabel(left,top+19+11*row,w-54,rules[i][row],.90f,text);
 }
 button(4,x+8,y+205,(w-20)*.30f,"BACK");
 button(3,x+12+(w-20)*.30f,y+205,(w-20)*.70f,"START NEW RUN",true);
}
