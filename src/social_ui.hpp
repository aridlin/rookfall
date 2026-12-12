#pragma once

static void drawSocial(float x,float y,float width){
 const float content=width-20,half=(content-4)*.5f;
 const float left=x+10,right=left+half+4;
 const auto banner=[&](float at,const std::string& text){
  rect(left,at,content,17,black);
  fitLiteral(left+6,at+5,content-12,text.c_str(),.83f,paper);
 };
 const auto status=[&](float at){
  if(socialNotice)fitLabel(left+2,at,content-4,socialNotice,.77f,red);
  else if(socialBusy&&socialOperation!="beat"&&socialOperation!="list")label(left+2,at,"LOADING",.77f,red);
 };
 if(socialPage==SocialPage::Search){
  banner(y+43,socialInput.empty()?translated("USERNAME"):socialUpper(socialInput));
  status(y+66);
  constexpr const char* keys[]={"1234567890","qwertyuiop","asdfghjkl_","zxcvbnm"};
  const float keyWidth=content/10;
  for(int row=0;row<4;++row){
   int columns=int(std::strlen(keys[row]));
   const float top=y+83+row*27;
   for(int col=0;col<columns;++col){
    const char key=keys[row][col];
    const char label[]={char(key>='a'&&key<='z'?key-'a'+'A':key),0};
    button(socialFirstKey+key,left+col*keyWidth,top,keyWidth,label);
   }
   if(row==3)button(4,left+columns*keyWidth,top,(10-columns)*keyWidth,"DELETE");
  }
  button(3,left,y+214,half,"FIND PLAYER",true);
  button(0,right,y+214,half,"BACK");
  return;
 }
 if(socialPage==SocialPage::Player){
  banner(y+43,socialUpper(socialTarget));
  if(socialProfile.name==socialTarget&&socialProfile.visible){
   constexpr const char* labels[]={"SOLO PLAY TIME","RUNS STARTED","VICTORIES","DEFEATS","CAPTURES","DEEPEST FLOOR","BEST RUN CAPTURES"};
   for(size_t i=0;i<socialProfile.stats.size();++i){
    const float top=y+67+14*i;
    const auto value=socialProfile.stats[i];
    char amount[48];
    if(i==0)snprintf(amount,sizeof amount,"%llu H %02u M",value/3600,unsigned(value%3600/60));
    else snprintf(amount,sizeof amount,"%llu",value);
    fitLabel(left+2,top,content*.55f,labels[i],.77f,black);
    const float fit=std::min(labelWidth(amount,.82f),content*.42f);
    fitLabel(left+content-fit-2,top,fit,amount,.82f,black);
    rect(left,top+10,content,.45f,black);
   }
  }else if(!socialBusy&&socialProfile.name==socialTarget)fitLabel(left+2,y+71,content-4,"PUBLIC STATS UNAVAILABLE",.80f,black);
  status(y+169);
  if(socialTarget==socialUser&&!socialUser.empty())
   button(5,left,y+187,content,"PUBLIC STATS",false,socialPublic);
  else if(socialKind=='J'){
   if(socialParent!=Screen::Rooms)button(9,left,y+187,half,"JOIN ROOM",true);
   button(10,right,y+187,half,"DISMISS");
  }else if(socialKind=='I'){
   button(9,left,y+187,half,"ACCEPT",true);
   button(10,right,y+187,half,"DECLINE");
  }else if(socialKind=='O')button(10,left,y+187,content,"CANCEL REQUEST");
  else if(socialKind=='F'){
   if(socialParent==Screen::Rooms&&socialCanInviteRoom()){
    button(9,left,y+187,half,"INVITE",true);
    button(10,right,y+187,half,"REMOVE");
   }else button(10,left,y+187,content,"REMOVE FRIEND");
  }else if(!socialUser.empty()){
   const auto existing=std::find_if(socialContacts.begin(),socialContacts.end(),
    [](const auto& contact){return contact.name==socialTarget&&contact.kind!='J';});
   if(existing==socialContacts.end())button(9,left,y+187,content,"ADD FRIEND");
  }else button(2,left,y+187,content,"SIGN IN");
  button(0,left,y+214,content,"BACK");
  return;
 }
 if(socialUser.empty()){
  button(2,left,y+45,content,"SIGN IN",true);
  button(1,left,y+77,content,"FIND PLAYER");
  status(y+117);
  button(0,left,y+214,content,"BACK");
  return;
 }
 button(1,left,y+40,half,"FIND PLAYER");
 button(8,right,y+40,half,"MY STATS");
 const int pages=std::max(1,(int(socialContacts.size())+socialRows-1)/socialRows);
 socialListPage=std::clamp(socialListPage,0,pages-1);
 if(socialContacts.empty()&&!socialBusy)label(left+2,y+83,"NO FRIENDS YET",.83f,black);
 for(int i=0;i<socialRows;++i){
  const auto row=static_cast<size_t>(socialListPage*socialRows+i);
  if(row>=socialContacts.size())break;
  const auto& contact=socialContacts[row];
  const float at=y+73+i*26;
  const char* state=contact.kind=='F'?(contact.value?"ONLINE":"OFFLINE"):
                   contact.kind=='I'?"REQUEST":contact.kind=='O'?"PENDING":"ROOM INVITE";
  const int id=socialFirstRow+i;
  const bool active=id==(hovered>=0?hovered:focused),pressed=id==keyPress||(id==pointerPress&&id==hovered);
  button(id,left,at,content,"");
  constexpr float tag=59;
  fitLiteral(left+10,at+(pressed?9:8),content-tag-20,socialUpper(contact.name).c_str(),.83f,active?paper:black);
  rect(left+content-tag-7,at+7,tag,11,contact.kind=='I'||contact.kind=='J'||(contact.kind=='F'&&contact.value)?red:black);
  fitLabel(left+content-tag-4,at+10,tag-6,state,.67f,paper);
 }
 status(y+184);
 if(pages>1){
  if(socialListPage>0)button(6,left,y+214,25,"<");
  if(socialListPage+1<pages)button(7,left+27,y+214,25,">");
  char page[24];snprintf(page,sizeof page,"%d / %d",socialListPage+1,pages);
  label(left+56,y+223,page,.72f,black);
  button(0,left+content-56,y+214,56,"BACK");
 }else button(0,left,y+214,content,"BACK");
}
