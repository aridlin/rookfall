#pragma once

// Match the royal pieces: solid accent paint, with face-dependent dither on
// the underlying shell. Printed floor marks keep their flat ink.
static int landmarkMaterial(int ink){return ink==6?6:8;}
static float landmarkTone(int ink){return ink==5?.94f:ink==7?.19f:.57f;}

// Low relief on the far side leaves a clear route through each chamber.
static void bakeLandmarks(Mesh& mesh){
 for(const auto& site:landmarks){
  const vec3 center(site.center.x,0,site.center.y);
  auto block=[&](float x,float y,float z,float w,float h,float d,int ink){
   bool printed=y+h*.5f<=.08f;
   box(mesh,center+vec3(x,y,z),{w,h,d},landmarkTone(ink),printed?ink:landmarkMaterial(ink));
  };
  auto turned=[&](float x,float y,float z,float w,float h,float d,int ink,float angle){
   auto model=glm::rotate(glm::translate(mat4(1),center+vec3(x,y,z)),angle,{0,1,0});
   bool printed=y+h*.5f<=.08f;
   b(mesh,model,{0,0,0},{w,h,d},landmarkTone(ink),printed?ink:landmarkMaterial(ink));
  };
  auto lathe=[&](float x,float z,float low,float high,float root,float tip,int ink){
   tube(mesh,center+vec3(x,low,z),center+vec3(x,high,z),root,tip,8,landmarkTone(ink),landmarkMaterial(ink));
  };
  // Each room has a distinct floor print and a black plate at its center.
  if(site.kind==FoundrySwitch){
   block(0,.17f,-1.17f,2.4f,.34f,.92f,7);
   block(0,1.04f,-1.2f,1.12f,1.56f,.71f,5);
   block(0,1.11f,-.83f,.92f,1.24f,.08f,7);
   for(float s:{-1.f,1.f}){
    lathe(s*.87f,-1.18f,.33f,1.79f,.18f,.18f,7);
    for(int i=0;i<6;i++)lathe(s*.87f,-1.18f,.6f+i*.17f,.68f+i*.17f,.29f,.29f,i%2?8:6);
    tube(mesh,center+vec3(s*.87f,1.75f,-1.18f),center+vec3(s*.39f,1.98f,-1.18f),.07f,.07f,7,.2f,8);
    block(s*.34f,1.88f,-1.18f,.2f,.25f,.2f,7);
    block(s*.23f,1.12f,-.76f,.076f,.8f,.06f,5);
    for(int i=0;i<5;i++)turned(s*(.55f+i*.18f),.023f,-.36f,.09f,.012f,.28f,7,s*.52f);
   }
   for(int i=-2;i<=2;i++)block(i*.15f,.47f,-.81f,.08f,.1f,.14f,7);
  }else if(site.kind==LostRecording){
   // A wheeled CRT with the VCR on the lower shelf.
   for(float side:{-1.f,1.f}){
    block(.69f*side,.11f,-1.23f,.22f,.19f,.32f,7);
    block(.69f*side,.46f,-1.23f,.08f,.75f,.5f,8);
   }
   block(0,.27f,-1.23f,1.58f,.09f,.64f,7);
   block(0,.46f,-1.21f,1.16f,.31f,.62f,5);
   block(-.12f,.46f,-.89f,.68f,.09f,.05f,7);
   block(.42f,.46f,-.89f,.12f,.08f,.05f,6);
   block(0,.81f,-1.23f,1.74f,.11f,.86f,7);
   block(0,1.39f,-1.25f,1.68f,1.1f,.77f,8);
   block(-.11f,1.4f,-.84f,1.36f,.93f,.08f,7);
   for(int i=0;i<6;++i)block(.69f,1.12f+i*.056f,-.837f,.16f,.023f,.06f,7);
   for(int i=0;i<2;++i)block(.69f,1.61f+i*.16f,-.83f,.1f,.1f,.08f,i?5:6);
   for(float side:{-1.f,1.f})turned(side*.6f,.027f,.15f,1.05f,.012f,.06f,6,-side*.54f);
  }else if(site.kind==ArchiveReader||site.kind==CircuitBreaker){
   bool reader=site.kind==ArchiveReader;
   block(0,.032f,-1.16f,3.38f,.06f,1.04f,8);
   block(0,.80f,-1.23f,1.16f,1.54f,.62f,7);
   block(0,1.61f,-1.23f,1.24f,.09f,.69f,5);
   block(0,1.21f,-.91f,.86f,.79f,.04f,8);
   for(float side:{-1.f,1.f}){
    float x=side*1.14f;
    if(reader){
     block(x,.92f,-1.31f,.92f,1.79f,.61f,7);
     block(x,1.85f,-1.31f,.97f,.08f,.67f,5);
     for(int row=0;row<5;++row){
      float y=.26f+row*.34f,z=-1.f-(row%2)*.06f;
      block(x,y,z,.82f,.29f,.22f,8);
      block(x,y,z+.12f,.29f,.10f,.04f,5);
      block(x,y-.07f,z+.14f,.22f,.04f,.07f,row==3?6:7);
     }
    }else{
     lathe(x,-1.22f,.06f,.36f,.42f,.31f,7);
     lathe(x,-1.22f,.36f,1.52f,.20f,.20f,5);
     for(int j=0;j<7;++j)lathe(x,-1.22f,.4f+j*.15f,.47f+j*.15f,.34f,.27f,j==5?6:7);
     lathe(x,-1.22f,1.52f,1.68f,.27f,.12f,8);
     block(side*1.52f,.026f,.30f,.065f,.036f,1.81f,7);
    }
   }
  }else if(site.kind==GreedAltar){
   // A stepped octagonal plinth and three towers of minted coins.
   for(float side:{-1.f,1.f}){
    turned(.55f*side,.019f,.05f,1.56f,.018f,.07f,6,.7854f*side);
    turned(.55f*side,.019f,-1.05f,1.56f,.018f,.07f,7,-.7854f*side);
   }
   lathe(0,-.80f,.02f,.22f,.95f,.84f,7);
   lathe(0,-.80f,.22f,.30f,.84f,.84f,6);
   lathe(0,-.80f,.30f,.89f,.68f,.44f,8);
   lathe(0,-.80f,.89f,1.f,.76f,.81f,5);
   for(int i=-1;i<=1;++i){
    float x=i*.49f;
    for(int j=0;j<(i?2:4);++j){
     float y=1.f+.11f*j;
     lathe(x,-.80f,y,y+.11f,.209f,.224f,j%2?7:6);
    }
   }
  }else if(site.kind==RepairBench){
   block(0,.01f,-.5f,3.55f,.015f,1.9f,7);
   block(0,.026f,-.5f,3.36f,.012f,1.73f,5);
   for(float x:{-1.42f,1.42f})block(x,.04f,-.5f,.10f,.014f,1.55f,6);
   block(0,.52f,-1.23f,2.85f,.17f,.68f,7);
   block(0,.63f,-1.19f,2.74f,.06f,.62f,5);
   for(float x:{-1.15f,1.15f})block(x,.27f,-1.28f,.22f,.50f,.54f,8);
   for(float x:{-.92f,-.24f,.46f}){
    lathe(x,-1.22f,.66f,.75f,.25f,.19f,7);
    lathe(x,-1.22f,.75f,1.02f,.14f,.10f,5);
    lathe(x,-1.22f,1.02f,1.08f,.18f,.18f,6);
    for(float side:{-.12f,.12f})block(x+side,1.13f,-1.22f,.08f,.11f,.24f,7);
   }
   turned(.98f,.69f,-1.17f,.38f,.06f,.16f,8,.18f);
   block(0,.135f,-.22f,.51f,.08f,.43f,7);
   block(0,.183f,-.22f,.29f,.015f,.064f,6);
   block(0,.183f,-.22f,.064f,.015f,.29f,6);
  }else if(site.kind==DeadLetters){
   for(int i=0;i<5;++i){
    float x=(i-2)*.58f;
    block(x,.48f,-1.35f,.48f,.88f,.54f,7);
    for(float y:{.33f,.60f,.84f}){
     block(x,y,-1.064f,.39f,.17f,.035f,5);
     block(x,y+.025f,-1.039f,.18f,.035f,.022f,i==3?6:7);
    }
   }
   block(0,.06f,-.34f,1.14f,.10f,.62f,7);
   for(int i=0;i<7;++i)turned((i%3-1)*.31f,.13f+.009f*i,-.37f+(i/3)*.10f,.34f,.018f,.44f,i%3?5:6,.22f*(i-3));
   for(float x:{-.83f,.78f,1.34f})turned(x,.027f,.18f,.30f,.019f,.42f,8,x*.46f);
  }else if(site.kind==ObservationCell){
   block(0,.017f,-1.35f,2.8f,.025f,1.55f,7);
   block(0,.035f,-1.37f,2.60f,.014f,1.34f,5);
   block(0,.34f,-2.05f,2.67f,.67f,.12f,7);
   block(0,.68f,-2.05f,2.61f,.06f,.15f,8);
   block(0,.91f,-1.12f,2.75f,.09f,.09f,7);
   block(0,.10f,-1.12f,2.75f,.11f,.12f,7);
   for(int i=-5;i<=5;++i)block(i*.24f,.50f,-1.12f,.058f,.81f,.08f,7);
   for(float x:{-1.33f,1.33f})block(x,.50f,-1.54f,.10f,1.f,.82f,7);
   for(int i=-4;i<=4;++i)turned(i*.29f,.044f,-.51f,.11f,.018f,.43f,6,.63f);
   block(1.34f,1.06f,-1.12f,.18f,.14f,.18f,8);
   block(1.34f,1.08f,-1.01f,.095f,.07f,.03f,6);
  }else if(site.kind==KnockBell){
   for(float x:{-1.18f,1.18f}){
    block(x,.065f,-1.15f,.46f,.10f,.66f,7);
    block(x,.55f,-1.15f,.125f,1.04f,.16f,7);
   }
   block(0,1.08f,-1.15f,2.58f,.14f,.20f,7);
   block(0,1.01f,-1.15f,.16f,.19f,.15f,6);
   lathe(0,-1.15f,.49f,.65f,.46f,.29f,8);
   lathe(0,-1.15f,.65f,.95f,.29f,.18f,8);
   lathe(0,-1.15f,.48f,.55f,.47f,.46f,6);
   lathe(0,-1.15f,.39f,.49f,.10f,.062f,7);
   block(0,.099f,-.62f,.055f,.16f,.06f,7);
   block(0,.21f,-.62f,.26f,.11f,.14f,6);
   for(float x:{-.72f,.72f})turned(x,.029f,-.46f,.10f,.018f,.65f,6,x*.92f);
  }else if(site.kind==RejectedRook){
   block(0,.106f,-1.18f,2.2f,.19f,1.43f,7);
   block(0,.216f,-1.18f,2.08f,.04f,1.32f,5);
   if(mirrorPiece())continue;
   auto frame=glm::rotate(glm::translate(mat4(1),center+vec3(-.59f,.61f,-1.42f)),.71f,{0,1,0});
   frame=glm::rotate(frame,Pi*.5f,{0,0,1});
   auto band=[&](float low,float high,float a,float c,int ink){
    limb(mesh,frame,{0,low,0},{0,high,0},a,c,landmarkTone(ink),landmarkMaterial(ink),8);
   };
   band(-.65f,-.52f,.37f,.37f,7);
   band(-.52f,-.42f,.36f,.26f,8);
   band(-.42f,.09f,.25f,.16f,8);
   band(.09f,.29f,.17f,.33f,8);
   band(.29f,.36f,.33f,.33f,6);
   for(float x:{-.20f,.20f})for(float z:{-.17f,.17f})
    b(mesh,frame,{x,.43f,z},{.17f,.16f,.16f},landmarkTone(7),landmarkMaterial(7));
   for(float x:{-.97f,.92f})turned(x,.05f,-.22f,.135f,.035f,.77f,6,x*.15f);
   block(.2f,.08f,-.29f,.32f,.11f,.10f,7);
  }
 }
}
