#pragma once

static void chessMark(float x,float y,float size,int piece){
 bool white=piece>0;
 int ink=white?paper:black,tag=white?black:paper;
 float s=size/20;
 auto block=[&](float a,float b,float w,float h){rect(x+a*s,y+b*s,w*s,h*s,ink);};
 auto point=[&](float a,float b){return vec3(x+a*s,y+b*s,0);};
 auto wedge=[&](float a,float b,float c,float d,float e,float f){
  tri(ui,point(a,b),point(c,d),point(e,f),1,ink);
 };
 rect(x+2*s,y+2*s,16*s,16*s,tag);
 block(4,15,12,2);
 block(6,13,8,2);
 switch(std::abs(piece)){
 case chessPuzzle::Pawn:
  block(8,9,4,5);block(7,6,6,4);block(8,4,4,3);
  break;
 case chessPuzzle::Knight:
  wedge(5,12,13,12,12,4);block(9,8,5,6);
  wedge(4,8,11,5,13,10);block(5,8,5,2);
  break;
 case chessPuzzle::Bishop:
  block(8,9,4,5);wedge(6,9,14,9,10,3);block(7,9,6,2);
  rect(x+9*s,y+6*s,1*s,3*s,tag);
  break;
 case chessPuzzle::Rook:
  block(7,7,6,7);block(5,6,10,3);
  block(5,4,2,2);block(9,4,2,2);block(13,4,2,2);
  break;
 case chessPuzzle::Queen:
  block(7,9,6,5);wedge(5,6,10,12,15,6);
  wedge(7,8,13,8,10,4);block(4,5,2,2);block(14,5,2,2);
  break;
 case chessPuzzle::King:
  block(7,8,6,6);block(9,3,2,7);block(7,5,6,2);
  break;
 }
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
  a.markAge>0?"MOVE TO A MARKED SQUARE":text;
 rect(infoX,statusY,infoW,14,black);
 label(infoX+5,statusY+4,status,.76f,paper);
 if(wide)label(infoX,statusY+21,touch?"TAP PIECE, THEN SQUARE":"ARROWS / ENTER TO MOVE",.79f,black);
 float buttonY=wide?statusY+37:statusY+20;
 if(wide){
  button(arbiterHintButton,infoX,buttonY,infoW,"HINT");
  button(arbiterExitButton,infoX,buttonY+31,infoW,"SAVE AND QUIT");
 }else{
  float half=(infoW-4)*.5f;
  button(arbiterHintButton,infoX,buttonY,half,"HINT");
  button(arbiterExitButton,infoX+half+4,buttonY,half,"SAVE AND QUIT");
 }
 if(saveError)label(infoX,statusY+16,"SAVE FAILED",.63f,red);
}
