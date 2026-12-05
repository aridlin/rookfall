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
  button(arbiterExitButton,infoX,buttonY+31,infoW,"SAVE AND QUIT");
 }else{
  float half=(infoW-4)*.5f;
  button(arbiterHintButton,infoX,buttonY,half,"HINT / -1 HP");
  button(arbiterExitButton,infoX+half+4,buttonY,half,"SAVE AND QUIT");
 }
 if(saveError)label(infoX,statusY+16,"SAVE FAILED",.63f,red);
}
