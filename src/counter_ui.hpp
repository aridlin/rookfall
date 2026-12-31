#pragma once

static constexpr const char* counterQuotes[]={
 "I'M NOT A CROOK.", // Richard Nixon, 1973 press conference
 "READ MY LIPS: NO NEW TAXES.", // George H. W. Bush, 1988 convention
 "NIE CHCEM, ALE MUSZEM.", // Lech Wałęsa
 "PLEASE CLAP.", // Jeb Bush, 2016 New Hampshire town hall
 "THERE YOU GO AGAIN.", // Ronald Reagan, 1980 presidential debate
 "THE BUCK STOPS HERE.", // Harry Truman's desk sign
 "THE LADY'S NOT FOR TURNING.", // Margaret Thatcher, 1980 Conservative conference
 "YOU TURN IF YOU WANT TO.", // Thatcher, same speech
 "I'M FROM THE GOVERNMENT, AND I'M HERE TO HELP.", // Reagan, 1986 press conference
 "MR. GORBACHEV, TEAR DOWN THIS WALL!", // Reagan, 1987 Berlin address
 "TRUST BUT VERIFY.", // Reagan, 1987 INF signing
 "WE CHOOSE TO GO TO THE MOON.", // John F. Kennedy, 1962 Rice University address
 "WHY DOES RICE PLAY TEXAS?", // Kennedy, same speech
 "ICH BIN EIN BERLINER.", // Kennedy, 1963 Berlin address
 "LET US NEVER NEGOTIATE OUT OF FEAR.", // Kennedy, 1961 inauguration
 "ASK NOT WHAT YOUR COUNTRY CAN DO FOR YOU.", // Kennedy, same speech
 "THIS WAS THEIR FINEST HOUR.", // Winston Churchill, June 18, 1940
 "NEVER WAS SO MUCH OWED BY SO MANY TO SO FEW.", // Churchill, August 20, 1940
 "I HAVE NOTHING TO OFFER BUT BLOOD, TOIL, TEARS AND SWEAT.", // Churchill, May 13, 1940
 "WE SHALL NEVER SURRENDER.", // Churchill, June 4, 1940
 "A HOUSE DIVIDED AGAINST ITSELF CANNOT STAND.", // Abraham Lincoln, 1858
 "WITH MALICE TOWARD NONE; WITH CHARITY FOR ALL.", // Lincoln, second inauguration
 "THE ONLY THING WE HAVE TO FEAR IS FEAR ITSELF.", // Franklin D. Roosevelt, first inauguration
 "A DATE WHICH WILL LIVE IN INFAMY.", // F. D. Roosevelt, December 8, 1941
 "SPEAK SOFTLY AND CARRY A BIG STICK.", // Theodore Roosevelt, 1901 Minnesota State Fair
 "THE CREDIT BELONGS TO THE MAN WHO IS ACTUALLY IN THE ARENA.", // T. Roosevelt, 1910 Sorbonne address
 "YES, WE CAN.", // Barack Obama, 2008 New Hampshire primary
 "PEACE FOR OUR TIME.", // Neville Chamberlain, September 30, 1938
 "JESTEM ZA, A NAWET PRZECIW.", // Lech Wałęsa
 "BALCEROWICZ MUSI ODEJŚĆ.", // Andrzej Lepper
 "WERSAL SIĘ SKOŃCZYŁ.", // Lepper
 "PRZESZŁOŚĆ ODKREŚLAMY GRUBĄ LINIĄ.", // Tadeusz Mazowiecki, 1989 exposé
 "A REPUBLIC, IF YOU CAN KEEP IT." // Benjamin Franklin, recorded by James McHenry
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
  // Use the game's own lettering, then place the triangles in the room.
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
   v.kind+=59; // Keep the theme's UI ink colors.
   mesh.push_back(v);
  }
  ui.erase(ui.begin()+firstVertex,ui.end());
  uiIndices.resize(firstIndex);
  uiIndexedThrough=firstVertex;
  // The active sign remains a world billboard, but on a narrow screen its
  // edges may project over the lift frame. Keep the whole sign readable.
  glUseProgram(prog);
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(camera.vp));
  glUniform3fv(uEye,1,glm::value_ptr(camera.eye));
  drawMesh(1,mesh);
 }
};

static constexpr float nextFloorWidth=112.f;
static CounterBillboard counterSign(const CounterRoomCamera& camera,vec3 anchor,float width,float height){
 // Keep lettering and its projected hitbox the same size as the lens changes.
 const float aspect=float(fw)/fh;
 const float aperture=tanf(CeilingRig::fieldOfView(aspect)*.5f);
 const float normal=tanf(glm::radians(float(CameraFov::standard(aspect)))*.5f);
 const float depth=glm::dot(camera.eye-anchor,camera.toward)-.24f;
 const float maxScale=(uw-14.f)*2.f*depth*aperture/(uh*width);
 const float scale=std::min((fw<fh?.0155f:.0185f)*aperture/normal,maxScale);
 CounterBillboard result{camera,anchor+camera.up*(height*scale)+camera.toward*.24f-
                        camera.right*(width*scale*.5f),scale};
 // Tuck the sign inside the lift trim. The tail still points at the stock.
 const float inset=.5f;
 const float x=std::clamp(result.origin.x,counterRoomMin.x+inset,counterRoomMax.x-inset-width*scale);
 result.origin+=camera.right*(x-result.origin.x);
 // Leave the camera plaque and Next Floor unobstructed. Move the world
 // origin before projecting Buy so a tap always lands on the visible button.
 const auto corner=result.project(0,0);
 const float right=result.project(width,0).x;
 const float worldPerUnit=width*scale/std::max(1.f,right-corner.x);
 const float shift=std::max(0.f,7.f-corner.x)+std::min(0.f,uw-7.f-right);
 const float margin=right+shift>uw-nextFloorWidth-11.f?67.f:corner.x+shift<93.f?44.f:7.f;
 result.origin+=worldPerUnit*(camera.right*shift-camera.up*std::max(0.f,margin-corner.y));
 return result;
}

static constexpr float counterQuoteScale=.79f,counterQuoteLineWidth=136.f;
static std::array<std::string,2> counterQuoteRows(std::string quote){
 if(labelWidth(quote.c_str(),counterQuoteScale)<=counterQuoteLineWidth)return {std::move(quote),{}};
 const auto middle=quote.size()/2;
 const auto before=quote.rfind(' ',middle),after=quote.find(' ',middle);
 const auto split=after==std::string::npos||(before!=std::string::npos&&middle-before<=after-middle)?before:after;
 if(split==std::string::npos)return {std::move(quote),{}};
 return {quote.substr(0,split),quote.substr(split+1)};
}

template<class Rows> static void worldQuote(const CounterRoomCamera& camera,const CounterBillboard& sign,vec3 anchor,float width,float height,const Rows& rows){
 sign.draw([&]{
  const float tail=std::clamp(glm::dot(anchor-sign.origin,camera.right)/sign.scale,8.f,width-8.f);
  tri(ui,{tail-7,height-2,0},{tail+7,height-2,0},{tail,height+6,0},1,black);
  tri(ui,{tail-4,height-2,0},{tail+4,height-2,0},{tail,height+3,0},1,paper);
  rect(0,0,width,height,black);
  rect(1,1,width-2,height-2,paper);
  fitLabel(9,5,width-18,rows[0].c_str(),counterQuoteScale,black);
  for(size_t row=1;row<rows.size();++row)if(!rows[row].empty())fitLabel(9,5+9*row,width-18,rows[row].c_str(),counterQuoteScale,black);
 });
}
static void counterTalk(const CounterRoomCamera& camera){
 const unsigned line=(court.seed+unsigned(court.floor)+counterTalkVisits-1)%std::size(counterQuotes);
 const auto rows=counterQuoteRows(counterQuotes[line]);
 const float width=18.f+std::min(counterQuoteLineWidth,std::max(labelWidth(rows[0].c_str(),counterQuoteScale),
                                                               labelWidth(rows[1].c_str(),counterQuoteScale)));
 const float height=rows[1].empty()?17.f:26.f;
 const vec3 anchor=counterClerk+vec3(0,1.08f,0);
 const auto sign=counterSign(camera,anchor,width,height);
 worldQuote(camera,sign,anchor,width,height,rows);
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

static void spillwaySign(const CounterRoomCamera& camera){
 constexpr float width=99,height=33;
 const auto sign=counterSign(camera,{surfModel.x,1.75f,surfModel.y},width,height);
 const auto a=sign.project(0,0),b=sign.project(width,height);
 buttons.push_back({a.x,a.y,b.x-a.x,b.y-a.y,surfAction});
 sign.draw([&]{
  const bool active=hovered==surfAction||pointerPress==surfAction;
  tri(ui,{43,height,0},{56,height,0},{49,height+7,0},1,black);
  rect(0,0,width,height,black);rect(4,4,2,7,red);
  fitLabel(10,4,width-14,"SPILLWAY",.96f,paper);
  rect(1,14,width-2,18,active?black:paper);
  fitLabel(6,19,width-12,touch?"SURF":"SPACE / SURF",.87f,active?paper:black);
 });
}

static void counterRoom(){
 const auto camera=counterRoomView(float(fw)/fh);
 const int selected=nearbyCounterDisplay();
 const bool shadows=ambient.begin(fw,fh);
 setThemeEye(camera.eye);
 drawCounterRoom(camera,selected);
 if(shadows)ambient.finish(camera.vp);
 if(selected>=0)counterItemSign(camera,selected);
 else if(nearSurf())spillwaySign(camera);
 else if(counterTalkNear)
  counterTalk(camera);

 char cash[24];snprintf(cash,sizeof cash,"%d ZŁ",marks);
 spiderInFrame(counterRig);
 rect(8,8,82,17,black);rect(12,13,5,5,red);label(22,13,"CAM / SHOP",.91f,paper);
 rect(8,27,66,14,black);zlotyNote(11,30,.72f);fitLabel(28,30,43,cash,.82f,paper);
 button(7,uw-86,8,78,"SAVE & QUIT");
 if(onlineSeat!=1){
  button(counterNextFloorAction,uw-nextFloorWidth-8,39,nextFloorWidth,
         touch?"NEXT FLOOR":"N / NEXT FLOOR",true);
 }else{
  rect(uw-nextFloorWidth-8,39,nextFloorWidth,18,black);
  fitLabel(uw-nextFloorWidth-3,44,nextFloorWidth-10,"HOST CHOOSES ROUTE",.88f,paper);
 }
 if(byShopExit()&&onlineSeat!=1){
  const float w=std::min(134.f,(uw-24)*.5f);
  for(int i=0;i<2;++i){
   const float x=uw*.5f+(i?4:-w-4);
   rect(x,uh-46,w,17,black);
   if(counterWalker.x<0){
    fitLabel(x+5,uh-42,w-10,i?"LIVE RAILS / CUT POWER FOR XP":"FILES GIVE SEALS / FEWER FOES",.77f,paper);
    button(counterExitAction+i,x,uh-30,w,i?(touch?"???":"SPACE / ???"):(touch?"ARCHIVE":"E / ARCHIVE"));
    continue;
   }
   fitLabel(x+5,uh-42,w-10,i?"DOUBLE ZŁ / EXTRA ENEMIES":"+1 XP PER KILL / HOT PLATES",.77f,paper);
   button(counterExitAction+i,x,uh-30,w,i?(touch?"TREASURY":"SPACE / TREASURY"):(touch?"FOUNDRY":"E / FOUNDRY"));
  }
 }
 if(saveError)label(8,25,"SAVE UNAVAILABLE",.78f,red);
}
