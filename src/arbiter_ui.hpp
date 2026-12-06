#pragma once

static void chessMark(float x,float y,float size,int piece){
 const int ink=piece>0?paper:black,edge=piece>0?black:paper;
 const float scale=size/24;
 auto p=[&](vec2 v){return vec3(x+v.x*scale,y+v.y*scale,0);};
 auto contour=[&](std::initializer_list<vec2> points,vec2 origin){
  auto next=points.begin();
  for(vec2 v:points){
   if(++next==points.end())next=points.begin();
   vec2 w=*next,d=w-v;
   vec2 n=glm::normalize(vec2(-d.y,d.x))*.56f;
   quad(ui,p(v+n),p(w+n),p(w-n),p(v-n),1.f,edge);
  }
  next=points.begin();
  for(vec2 v:points){
   if(++next==points.end())next=points.begin();
   tri(ui,p(v),p(*next),p(origin),1.f,ink);
  }
 };
 auto disk=[&](float a,float b,float radius,int color){
  for(int i=0;i<12;++i){
   float t=i*Pi/6,v=t+Pi/6;
   tri(ui,p({a,b}),p({a+radius*cosf(t),b+radius*sinf(t)}),
       p({a+radius*cosf(v),b+radius*sinf(v)}),1.f,color);
  }
 };
 // Each piece has a continuous silhouette and a thin inverse outline.
 switch(std::abs(piece)){
 case chessPuzzle::Pawn:
  contour({{5,19},{7,15},{10,13},{10,9},{14,9},{14,13},{17,15},{19,19}},{12,16});
  disk(12,7,3.8f,edge);disk(12,7,3.15f,ink);
  break;
 case chessPuzzle::Knight:
  contour({{5,19},{7,15},{12,11},{8,12},{5,10},{6,8},{11,5},{12,2.8f},
           {16,5.5f},{18,10},{18,15},{19,19}},{14,10});
  disk(11.9f,7.3f,.9f,edge);
  break;
 case chessPuzzle::Bishop:
  contour({{5,19},{7,15},{10,12},{7,10},{8,6},{12,3},{16,6},{17,10},
           {14,12},{17,15},{19,19}},{12,12});
  disk(12,3.2f,1.35f,edge);disk(12,3.2f,.77f,ink);
  quad(ui,p({12.2f,7}),p({15.3f,4.7f}),p({16,5.6f}),p({12.9f,8}),1.f,edge);
  break;
 case chessPuzzle::Rook:
  contour({{4,19},{6,16},{8,14},{8,9},{5,8},{5,4},{8,4},{8,6},{10.5f,6},
           {10.5f,4},{13.5f,4},{13.5f,6},{16,6},{16,4},{19,4},{19,8},{16,9},
           {16,14},{18,16},{20,19}},{12,8});
  break;
 case chessPuzzle::Queen:
  contour({{4,19},{6,16},{9,13},{6,7},{10,9},{12,4},{14,9},{18,7},
           {15,13},{18,16},{20,19}},{12,14});
  for(auto tip:{vec2{5.5f,6.6f},{12,4},{18.5f,6.6f}}){
   disk(tip.x,tip.y,1.65f,edge);disk(tip.x,tip.y,1.f,ink);
  }
  break;
 case chessPuzzle::King:
  contour({{5,19},{7,15},{9,12},{6,9},{8,7},{12,9},{16,7},{18,9},
           {15,12},{17,15},{19,19}},{12,12});
  rect(x+10.5f*scale,y+2*scale,3*scale,7*scale,edge);
  rect(x+8.5f*scale,y+3.6f*scale,7*scale,3*scale,edge);
  rect(x+11.25f*scale,y+2.55f*scale,1.5f*scale,6.4f*scale,ink);
  rect(x+9.1f*scale,y+4.3f*scale,5.8f*scale,1.5f*scale,ink);
  break;
 }
 rect(x+4*scale,y+18*scale,16*scale,3.7f*scale,edge);
 rect(x+4.65f*scale,y+18.65f*scale,14.7f*scale,2.4f*scale,ink);
}
static void chessBorder(float x,float y,float w,float h,float stroke,int ink){
 rect(x,y,w,stroke,ink);rect(x,y+h-stroke,w,stroke,ink);
 rect(x,y,stroke,h,ink);rect(x+w-stroke,y,stroke,h,ink);
}

static void checkerThrowPreview(float x,float y,float width,float height){
 Mesh mesh;
 const vec3 camera(.6f,2.2f,6.5f);
 float half=1.30f;
 mat4 vp=glm::ortho(-half*width/height,half*width/height,-half,half,.1f,20.f)*
  glm::lookAt(camera,vec3(0,.39f,.20f),vec3(0,1,0));
 float flight=checkerThrow.flight;
 float at=std::clamp(flight/checkerThrowDuration,0.f,1.f);
 float recoil=checkerThrow.hit?smooth(checkerThrowDuration,checkerThrowDuration+.14f,flight):0.f;
 vec3 offset(-.18f*recoil,-.12f*recoil,-.25f*recoil);
 box(mesh,offset+vec3(0,.75f,-.21f),{1.7f,.91f,.86f},.69f,8);
 box(mesh,offset+vec3(0,1.21f,.09f),{1.96f,.20f,1.40f},.91f,8);
 box(mesh,offset+vec3(0,1.20f,.801f),{1.78f,.075f,.024f},1,7);
 for(float side:{-.64f,.64f}){
  box(mesh,offset+vec3(side,.65f,.235f),{.10f,.26f,.043f},.18f,8);
  box(mesh,offset+vec3(side*.61f,.22f,-.31f),{.27f,.25f,.31f},.30f,8);
 }
 vec3 socket=offset+vec3(0,.75f,.25f);
 tube(mesh,socket,socket+vec3(0,0,.33f),.43f,.39f,18,.20f,8);
 tube(mesh,socket+vec3(0,0,.32f),socket+vec3(0,0,.38f),.37f,.33f,18,1,6);
 tube(mesh,socket+vec3(0,0,.37f),socket+vec3(0,0,.47f),.28f,.22f,16,1,7);
 box(mesh,offset+vec3(-.09f,.84f,.726f),{.094f,.074f,.020f},1,5);
 const vec3 grip(1.18f,.02f,1.68f);
 vec3 target=checkerThrow.hit?offset+vec3(0,.75f,.78f):vec3(-.93f,.64f,.96f);
 vec3 checker=glm::mix(grip,target,at)+vec3(0,.62f*4.f*at*(1.f-at),0);
 if(flight>checkerThrowDuration&&!checkerThrow.hit){
  float fall=std::min(.28f,flight-checkerThrowDuration);
  checker+=vec3(-2.f*fall,-9.f*fall*fall,0);
 }
 if(flight<0){
  // The rook holds the checker in a little steel grabber below the feed.
  tube(mesh,grip+vec3(.21f,-.32f,.11f),grip+vec3(.065f,-.049f,.015f),.083f,.071f,8,.29f,8);
  for(float side:{-.13f,.13f})tube(mesh,grip+vec3(side,-.076f,0),grip+vec3(side*.82f,.02f,0),.035f,.030f,6,.68f,8);
 }
 vec3 axis=glm::normalize(vec3(.29f,sinf(at*Pi*4.f),cosf(at*Pi*4.f)));
 tube(mesh,checker-axis*.033f,checker+axis*.033f,.169f,.153f,14,1,6);
 tube(mesh,checker+axis*.033f,checker+axis*.039f,.117f,.113f,14,.2f,8);
 glViewport(int(x*fw/uw),int((uh-y-height)*fh/uh),int(width*fw/uw),int(height*fh/uh));
 glEnable(GL_DEPTH_TEST);
 useFlatInk(vp);drawMesh(1,mesh);
 glDisable(GL_DEPTH_TEST);glViewport(0,0,fw,fh);
}

static void checkerThrowScene(){
 float width=std::min(243.f,uw-27),x=(uw-width)*.5f,y=(uh-220)*.5f;
 checkerThrowPreview(x+10,y+38,width-20,94);
 chessBorder(x-2,y-2,width+4,224,1.5f,black);
 rect(x,y,width,38,paper);rect(x,y+132,width,88,paper);
 rect(x,y+38,10,94,paper);rect(x+width-10,y+38,10,94,paper);
 label(x+11,y+12,"CHESS DUMBASS",1.58f,black);
 chessBorder(x+10,y+38,width-20,94,1,black);
 float bx=x+11,by=y+151,bw=width-22;
 rect(bx,by,bw,13,black);rect(bx+1,by+1,bw-2,11,paper);
 rect(bx+(checkerAim-checkerWindow)*bw,by+1,2*checkerWindow*bw,11,red);
 if(checkerThrow.flight<0){
  rect(bx+checkerNeedle()*(bw-4),by-3,4,19,black);
 }else{
  const bool eye=checkerThrow.hit&&checkerThrow.flight>=checkerThrowDuration;
  const char* status=checkerThrow.flight<checkerThrowDuration?"CHECKER AWAY":eye?"DIRECT HIT":"MISSED / -1 HP";
  label(bx+4,by-13,status,.74f,red);
 }
 char health[20];snprintf(health,sizeof health,"HP %d",int(g.hp));
 label(x+width-30,y+138,health,.71f,black);
 float half=(width-25)*.5f;
 button(arbiterThrowButton,x+10,y+179,half,"THROW",true);
 button(arbiterThrowModeButton,x+14+half,y+179,half,"CHESS BOARD");
 if(checkerThrow.flight<0)fitLabel(x+12,y+208,width-24,touch?"TAP THROW IN THE RED":"SPACE IN THE RED",.74f,black);
}

static void arbiterScene(){
 float bottom=uh-uh*bottomInsetPx/fh;
 bool wide=uw>365.f;
 float side=std::min(wide?uw-175.f:uw-44.f,bottom-(wide?52.f:112.f));
 float x=wide?(uw-side-145.f)*.5f:(uw-side)*.5f;
 float y=wide?(bottom-side)*.5f+6.f:44.f+std::max(0.f,bottom-side-112.f)*.48f;
 float tile=side/8.f;
 rect(0,0,uw,uh,paper);
 mast();
 rect(x-2,y-2,side+4,side+4,black);
 auto& a=arbiter;
 bool whiteChecked=a.turn==ArbiterTurn::White&&chessPuzzle::inCheck(a.board,1);
 for(int row=0;row<8;row++){
  char rank[]={char('8'-row),0};
  label(x-8,y+row*tile+tile*.43f,rank,.65f,black);
  for(int file=0;file<8;file++){
   int square=row*8+file,piece=a.board[square];
   float tx=x+file*tile,ty=y+row*tile;
   if((row+file)&1)quad(ui,{tx,ty,0},{tx+tile,ty,0},{tx+tile,ty+tile,0},{tx,ty+tile,0},1.49f,15);
   else rect(tx,ty,tile,tile,paper);
   bool selected=a.selected==square;
   bool legal=a.selected>=0&&chessPuzzle::legal(a.board,{a.selected,square},1);
   bool check=(piece==-chessPuzzle::King&&a.turn==ArbiterTurn::Mate)
    ||(piece==chessPuzzle::King&&whiteChecked);
   if(check||selected||square==a.hint.from||square==a.hint.to)
    chessBorder(tx,ty,tile,tile,1.3f,red);
   else if(square==a.cursor||square==hovered)
    chessBorder(tx+.45f,ty+.45f,tile-.9f,tile-.9f,.75f,black);
   if(legal){
    if(piece)chessBorder(tx+1.3f,ty+1.3f,tile-2.6f,tile-2.6f,1.f,red);
    else rect(tx+tile*.39f,ty+tile*.39f,tile*.22f,tile*.22f,red);
   }
   if(square==a.last.from||square==a.last.to)
    rect(tx+tile*.33f,ty+tile*.87f,tile*.34f,.85f,red);
   buttons.push_back({tx,ty,tile,tile,square});
  }
 }
 for(int i=0;i<64;i++)
  if(i!=a.last.to&&a.board[i])chessMark(x+(i%8)*tile,y+(i/8)*tile,tile,a.board[i]);
 if(a.last.to>=0){
  float phase=smooth(0,.18f,a.moveAge);
  float cx=glm::mix(float(a.last.from%8),float(a.last.to%8),phase);
  float cz=glm::mix(float(a.last.from/8),float(a.last.to/8),phase);
  chessMark(x+cx*tile,y+cz*tile,tile,a.board[a.last.to]);
 }
 for(int file=0;file<8;file++){
  char name[]={char('A'+file),0};label(x+file*tile+tile*.42f,y+side+4,name,.65f,black);
 }
 float infoX=wide?x+side+19.f:x;
 float infoY=wide?y+18.f:y-16.f;
 float infoW=wide?126.f:side;
 label(infoX,infoY,"THE ARBITER",wide?1.50f:1.04f,black);
 for(int i=0;i<arbiterRounds;i++){
  float px=infoX+infoW-19+i*6;
  rect(px,infoY,4,5,i<=court.beat?red:black);
 }
 if(wide)rect(infoX,infoY+17,infoW,1,black);
 float statusY=wide?infoY+28:y+side+15;
 char text[32];snprintf(text,sizeof text,"MATE IN %d",std::max(1,a.remaining));
 const char* status=a.turn==ArbiterTurn::Mate?"CHECKMATE":
  a.turn==ArbiterTurn::Black?"ARBITER MOVES":
  a.turn==ArbiterTurn::Retry?"TRY ANOTHER LINE":
  a.hintNotice>0?"NEED 2 HP FOR A HINT":a.markAge>0?"MOVE TO A MARKED SQUARE":text;
 rect(infoX,statusY,infoW,14,black);
 label(infoX+5,statusY+4,status,.76f,paper);
 char health[16];snprintf(health,sizeof health,"HP %d",int(g.hp));
 label(infoX+infoW-24,statusY+4,health,.68f,paper);
 if(wide)label(infoX,statusY+21,touch?"TAP PIECE, THEN SQUARE":"ARROWS / ENTER TO MOVE",.79f,black);
 float buttonY=wide?statusY+37:statusY+20;
 if(wide){
  button(arbiterHintButton,infoX,buttonY,infoW,"HINT / -1 HP");
  button(arbiterThrowModeButton,infoX,buttonY+29,infoW,"DUMBASS MODE");
  button(arbiterExitButton,infoX,buttonY+58,infoW,"SAVE AND QUIT");
 }else{
  float third=(infoW-6)/3;
  button(arbiterHintButton,infoX,buttonY,third,"HINT / -1 HP");
  button(arbiterThrowModeButton,infoX+third+3,buttonY,third,"DUMBASS MODE");
  button(arbiterExitButton,infoX+2*(third+3),buttonY,third,"SAVE AND QUIT");
 }
 if(saveError)label(infoX,statusY+16,"SAVE FAILED",.63f,red);
}
