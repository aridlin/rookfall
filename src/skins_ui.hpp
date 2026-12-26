#pragma once

static void skinStage(float x,float y,float width,float height,int category,int preview,float age,int form=0){
 float aspect=width/height;
 constexpr float half=1.04f;
 vec3 eye(2.2f,2.1f,4.0f);
 mat4 vp=glm::ortho(-half*aspect,half*aspect,-half,half,.1f,20.f)*
         glm::lookAt(eye,vec3(0,.15f,0),vec3(0,1,0));
 Mesh model;
 float yaw=accessibilityMode?.72f:age*.86f;
 glViewport(int(x*fw/uw),int((uh-y-height)*fh/uh),int(width*fw/uw),int(height*fh/uh));
 glEnable(GL_DEPTH_TEST);
 if(category==0||category==kikoCategory){
  spriteRight=glm::normalize(vec3(vp[0][0],vp[1][0],vp[2][0]));
  if(category==kikoCategory&&preview==4)piece(model,{0,-.62f,0},eye,yaw,visitor::mister,PieceSize::Rook,0,kikoMaterial(preview));
  else if(category==kikoCategory)piece(model,{0,-.37f,0},eye,yaw,4,PieceSize::Rook,0,kikoMaterial(preview));
  else piece(model,{0,-.55f,0},eye,yaw,rookActor(preview),PieceSize::Rook,0,rookMaterial(preview));
  glUseProgram(prog);
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(uEye,1,glm::value_ptr(eye));
  drawMesh(4,model);
 }else{
  switch(category-1){
  case Hammer:hammerTool(model,mat4(1),preview);break;
  case Chair:chair(model,mat4(1),preview);break;
  case Cards:model=makeCardModel(false,preview);break;
  case SpoolSlot:model=makeSpoolModel(preview);break;
  case RivetSlot:drawRivetTool(model,{0,0,0},{1,0,0},preview);break;
  case BombSlot:drawBombBody(model,{0,0,0},preview);break;
  case ArcSlot:drawArcTool(model,{0,0,0},{1,0,0},preview);break;
  }
  addKit(model,mat4(1),category-1,form);
  vec3 low(1e6f),high(-1e6f);
  for(auto& vertex:model){
   low=glm::min(low,vertex.p);high=glm::max(high,vertex.p);
  }
  const vec3 center=(low+high)*.5f;
  float radiusSquared=0.f;
  for(const auto& vertex:model){
   const vec3 offset=vertex.p-center;
   radiusSquared=std::max(radiusSquared,glm::dot(offset,offset));
  }
  // Fit the full rotation inside the stage, including the tilted cards and reels.
  const float zoom=.94f/std::sqrt(radiusSquared);
  mat4 pose=glm::rotate(mat4(1),yaw,vec3(0,1,0));
  if(category-1==Cards||category-1==SpoolSlot)pose=glm::rotate(pose,.91f,vec3(1,0,0));
  // The carry pose points a chair's legs down the weapon shaft.
  if(category-1==Chair){
   pose=glm::rotate(pose,Pi,vec3(0,1,0));
   pose=glm::rotate(pose,Pi*.5f,vec3(0,0,1));
  }else if(category-1==ArcSlot&&preview==6)pose=glm::rotate(pose,.64f,vec3(1,0,0));
  else if(category-1==SpoolSlot&&preview==5)pose=glm::rotate(pose,-.83f,vec3(1,0,0));
  for(auto& vertex:model)vertex.p=worldAt(pose,(vertex.p-center)*zoom)+vec3(0,.15f,0);
  useFlatInk(vp);drawMesh(1,model);
 }
 glDisable(GL_DEPTH_TEST);
 glViewport(0,0,fw,fh);
}

static void skinsScreen(){
 float w=std::min(246.f,uw-24),x=(uw-w)*.5f,y=(uh-250)*.5f;
 constexpr float stageInset=10,stageTop=65,stageHeight=84,stageBottom=stageTop+stageHeight;
 rect(x-2,y-2,w+4,2,red);rect(x-2,y+250,w+4,2,red);
 rect(x-2,y,2,250,red);rect(x+w,y,2,250,red);
 rect(x,y,w,30,black);
 // Leave the stage open for the model that draws before the UI pass.
 rect(x,y+30,w,stageTop-30,paper);
 rect(x,y+stageTop,stageInset,stageHeight,paper);
 rect(x+w-stageInset,y+stageTop,stageInset,stageHeight,paper);
 rect(x,y+stageBottom,w,250-stageBottom,paper);
 fitLabel(x+11,y+8,w-87,"SKINS",1.82f,paper);
 const bool browsingThemes=skinCategory==themeCategory;
 button(6,x+w-70,y+3,62,browsingThemes?"GEAR":"THEMES");
 button(0,x+9,y+34,30,"<");
 button(1,x+w-39,y+34,30,">");
 const char* category=browsingThemes?"THEMES":skinCategory==0?"PLAYER ROOK":skinCategory==kikoCategory?"KIKO™":names[skinCategory-1];
 float titleWidth=std::min(w-88,labelWidth(category,1.f));
 fitLabel(x+(w-titleWidth)*.5f,y+44,titleWidth,category,1,black);
 const float stageX=x+stageInset,stageY=y+stageTop,stageWidth=w-2*stageInset;
 if(browsingThemes)rect(stageX,stageY,stageWidth,stageHeight,themeSwatch(skinPreview));
 else skinStage(stageX,stageY,stageWidth,stageHeight,skinCategory,skinPreview,screenAge);
 rect(stageX,stageY,stageWidth,1,black);rect(stageX,y+stageBottom,stageWidth,1,black);
 rect(stageX,stageY+1,1,stageHeight-1,black);rect(stageX+stageWidth-1,stageY+1,1,stageHeight-1,black);
 const auto& style=previewStyle();
 bool unlocked=skinUnlocked(style);
 fitLabel(x+12,y+156,w-68,style.name,1.12f,black);
 char count[32];snprintf(count,sizeof count,"%d / %d",skinPreview+1,previewCount());
 label(x+w-12-labelWidth(count,.78f),y+160,count,.78f,black);
 if(!unlocked)fitLabel(x+12,y+176,w-24,style.award==-2?"WORKSHOP / CODE":awards[style.award].goal,.83f,black);
 float half=(w-24)*.5f;
 button(2,x+10,y+185,half,browsingThemes?"PREV THEME":"PREV SKIN");
 button(3,x+14+half,y+185,half,browsingThemes?"NEXT THEME":"NEXT SKIN");
 const char* action=!unlocked?"LOCKED":equippedPreview()==skinPreview?"EQUIPPED":"EQUIP";
 button(4,x+10,y+216,half,action,unlocked&&equippedPreview()!=skinPreview);
 button(5,x+14+half,y+216,half,"BACK");
}
