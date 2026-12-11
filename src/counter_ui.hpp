#pragma once

static constexpr const char* counterQuotes[]={
 "I'M NOT A CROOK.",
 "READ MY LIPS: NO NEW TAXES.",
 "NIE CHCEM, ALE MUSZEM."
};

struct CounterBillboard {
 const CounterRoomCamera& camera;
 vec3 origin;
 float scale;

 vec2 project(float x,float y)const{
  const auto point=origin+camera.right*(x*scale)-camera.up*(y*scale);
  const auto clip=camera.vp*glm::vec4(point,1);
  return {uw*(.5f+.5f*clip.x/clip.w),uh*(.5f-.5f*clip.y/clip.w)};
 }

 template<typename Paint>
 void draw(Paint paint)const{
  // Use the game's own lettering, then place the triangles in the depth-tested room.
  indexPlainUi();
  const auto firstVertex=ui.size(),firstIndex=uiIndices.size();
  paint();
  indexPlainUi();
  Mesh mesh;
  mesh.reserve(uiIndices.size()-firstIndex);
  for(size_t i=firstIndex;i<uiIndices.size();++i){
   auto v=ui[uiIndices[i]];
   v.p=origin+camera.right*(v.p.x*scale)-camera.up*(v.p.y*scale);
   if(v.kind>=46&&v.kind<=48)v.kind=v.kind==46?paper:v.kind==47?black:red;
   v.kind+=59; // Depth-tested lettering keeps the theme's UI ink colors.
   mesh.push_back(v);
  }
  ui.erase(ui.begin()+firstVertex,ui.end());
  uiIndices.resize(firstIndex);
  uiIndexedThrough=firstVertex;
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glUseProgram(prog);
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(camera.vp));
  glUniform3fv(uEye,1,glm::value_ptr(camera.eye));
  drawMesh(1,mesh);
  glDepthMask(GL_TRUE);
  glDisable(GL_DEPTH_TEST);
 }
};

static CounterBillboard counterSign(const CounterRoomCamera& camera,vec3 anchor,float width,float height){
 const bool portrait=fw<fh;
 const float scale=portrait?.0155f:.0185f;
 CounterBillboard result{camera,anchor+camera.up*(height*scale)+camera.toward*.24f-
                        camera.right*(width*scale*.5f),scale};
 const float left=result.project(0,0).x,right=result.project(width,0).x;
 const float shift=std::max(0.f,7.f-left)+std::min(0.f,uw-7.f-right);
 result.origin+=camera.right*(shift*width*scale/std::max(1.f,right-left));
 return result;
}

static void counterTalk(const CounterRoomCamera& camera){
 const unsigned line=(court.seed+unsigned(court.floor))%std::size(counterQuotes);
 const char* quote=counterQuotes[line];
 const float width=18.f+labelWidth(quote,.79f);
 const auto sign=counterSign(camera,counterClerk+vec3(0,1.08f,0),width,17.f);
 sign.draw([&]{
  const float tail=width*.5f;
  tri(ui,{tail-7,15,0},{tail+7,15,0},{tail,23,0},1,black);
  tri(ui,{tail-4,15,0},{tail+4,15,0},{tail,20,0},1,paper);
  rect(0,0,width,17,black);
  rect(1,1,width-2,15,paper);
  fitLabel(7,5,width-14,quote,.79f,black);
 });
}

static void counterItemSign(const CounterRoomCamera& camera,int display){
 const auto at=counterDisplayPosition(display);
 const int item=counterItemAt(court.floor,court.seed,display%counterStockSize,display/counterStockSize);
 const auto& offer=counterOffers[item];
 const bool owned=ownsCounterItem(item),compatible=counterItemCompatible(item);
 const int gap=offer.price-marks;
 const bool credit=!coopActive&&gap>0&&counterCreditAvailable(gap);
 const bool canBuy=!owned&&compatible&&(gap<=0||credit);
 const int action=counterBuyAction+display;
 const char* buy=owned?"OWNED":!compatible?"LOCKED":gap<=0?(touch?"BUY":"SPACE / BUY"):credit?"PUT ON TAB":"NEED ZŁOTY";
 char price[24];
 snprintf(price,sizeof price,"%d ZŁ",offer.price);
 constexpr float width=154.f,buyX=69.f,buyWidth=79.f,buyHeight=15.f;
 const bool oneLine=labelWidth(offer.detail,.76f)<=width-12.f;
 const float buyY=oneLine?(credit?39.f:31.f):46.f;
 const float height=buyY+18.f;
 const auto sign=counterSign(camera,{at.x,1.26f,at.y},width,height);
 const auto topLeft=sign.project(buyX,buyY),bottomRight=sign.project(buyX+buyWidth,buyY+buyHeight);
 if(canBuy)buttons.push_back({topLeft.x,topLeft.y,bottomRight.x-topLeft.x,bottomRight.y-topLeft.y,action});
 sign.draw([&]{
  const vec3 anchor(at.x,1.26f,at.y);
  const float center=std::clamp(glm::dot(anchor-sign.origin,camera.right)/sign.scale,8.f,width-8.f);
  tri(ui,{center-7,height-1,0},{center+7,height-1,0},{center,height+8,0},1,black);
  tri(ui,{center-4,height-1,0},{center+4,height-1,0},{center,height+4,0},1,paper);
  rect(0,0,width,height,black);
  rect(1,1,width-2,height-2,paper);
  rect(1,1,width-2,13,black);
  rect(4,4,2,7,red);
  fitLabel(10,4,width-17,offer.name,.92f,paper);
  readingLine(6,17,width-12,offer.detail,.76f,black);
  if(credit){
   char due[32];
   snprintf(due,sizeof due,"DUE FLOOR %d",court.floor+3+int((court.seed>>7)&1u));
   fitLabel(6,buyY-7,62,due,.66f,red);
  }
  zlotyNote(6,buyY+3,.78f);
  fitLabel(24,buyY+4,40,price,.80f,black);
  rect(buyX,buyY,buyWidth,buyHeight,black);
  const bool active=canBuy&&(hovered==action||pointerPress==action);
  if(canBuy)rect(buyX+1,buyY+1,buyWidth-2,buyHeight-2,active?black:red);
  const float textWidth=labelWidth(buy,.84f);
  const bool lightPaint=displayedTheme==Theme2011||displayedTheme==StainedGlassTheme;
  const int textInk=canBuy&&!active&&lightPaint?black:paper;
  fitLabel(buyX+(buyWidth-textWidth)*.5f,buyY+4,textWidth,buy,.84f,textInk);
 });
}

static void counterRoom(){
 const auto camera=counterRoomView(float(fw)/fh);
 const int selected=nearbyCounterDisplay();
 drawCounterRoom(camera,selected);
 if(selected>=0)counterItemSign(camera,selected);
 else if(glm::distance(counterWalker,vec2(counterClerk.x,counterClerk.z))<3.1f)
  counterTalk(camera);

 char cash[24];snprintf(cash,sizeof cash,"%d ZŁ",marks);
 spiderInFrame(counterRig);
 rect(8,8,82,17,black);rect(12,13,5,5,red);label(22,13,"CAM / SHOP",.91f,paper);
 rect(8,27,66,14,black);zlotyNote(11,30,.72f);fitLabel(28,30,43,cash,.82f,paper);
 button(7,uw-86,8,78,"SAVE & QUIT");
 if(byShopExit()&&onlineSeat!=1)button(counterExitAction,uw*.5f-54,uh-30,108,touch?"NEXT FLOOR":"E / NEXT FLOOR",onlineSeat!=1);
 if(saveError)label(8,25,"SAVE UNAVAILABLE",.78f,red);
}
