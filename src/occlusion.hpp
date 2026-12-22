#pragma once

// The depth attachment includes the billboard relief written by the actors.
// Gather a small horizon map, then return to the game's screen-space ink grid.
struct AmbientPass {
 GLuint scene=0,field=0,color=0,depth=0,horizon=0,gather=0,resolve=0;
 GLint projection=-1,dimensions=-1,clip=-1,ink=-1;
 int width=0,height=0,sw=0,sh=0;
 bool complete=false;

 static GLuint program(const char* fs){
  const char* vs=R"(#version 300 es
  void main(){
   vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
   gl_Position=vec4(p*2.-1.,0.,1.);
  })";
  GLuint id=glCreateProgram(),v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);
  glAttachShader(id,v);glAttachShader(id,f);glLinkProgram(id);
  glDeleteShader(v);glDeleteShader(f);
  GLint linked=0;glGetProgramiv(id,GL_LINK_STATUS,&linked);
  if(!linked)return 0;
  glUseProgram(id);
  glUniform1i(glGetUniformLocation(id,"original"),12);
  glUniform1i(glGetUniformLocation(id,"geometry"),13);
  glUniform1i(glGetUniformLocation(id,"horizon"),14);
  return id;
 }

 void init(){
  gather=program(R"(#version 300 es
  precision highp float;
  uniform highp sampler2D geometry;
  uniform vec3 projection;
  uniform vec2 inverseSize;
  out vec4 result;
  float distanceAt(vec2 uv){
   float z=texture(geometry,uv).r;
   return projection.y/(2.*z-1.-projection.x);
  }
  // Opposite horizons cancel on an uninterrupted slope. A far background
  // sample must not artificially make the opposite side look occluded.
  float slope(vec2 p,float d,float radius){
   float dz=d-distanceAt(p);
   float cosine=dz*inversesqrt(dz*dz+radius*radius);
   return mix(cosine,-1.,smoothstep(.40,.90,abs(dz)));
  }
  float side(vec2 p,float d,vec2 stepUV,float stepSize){
   return max(slope(p+stepUV,d,stepSize),
          max(slope(p+stepUV*3.,d,stepSize*3.)-.035,
              slope(p+stepUV*7.,d,stepSize*7.)-.14));
  }
  float axis(vec2 p,float d,vec2 stepUV,float stepSize){
   return max(0.,side(p,d,stepUV,stepSize)+side(p,d,-stepUV,stepSize)-.10);
  }
  void main(){
   vec2 size=vec2(textureSize(geometry,0));
   vec2 p=(floor(gl_FragCoord.xy*inverseSize*size)+.5)/size;
   float d=distanceAt(p);
   if(d>18.){result=vec4(0.,1.,0.,1.);return;}
   // Keep contact shading tight enough to leave the existing floor ink visible.
   float pixels=clamp(.042*projection.z/d,1.4,12.);
   float stepSize=pixels*d/projection.z;
   vec2 s=pixels/size;
   float amount=axis(p,d,s*vec2(1.,0.),stepSize)
               +axis(p,d,s*vec2(.5,.866),stepSize)
               +axis(p,d,s*vec2(-.5,.866),stepSize);
   // At most three new dots per 4x4 ink cell, even in a deep corner.
   result=vec4(min(.18,amount*.061)*(1.-smoothstep(8.,18.,d)),d/18.,0.,1.);
  })");
  resolve=program((std::string(R"(#version 300 es
  precision highp float;precision highp int;
  uniform sampler2D original;
  uniform highp sampler2D geometry;
  uniform sampler2D horizon;
  uniform vec3 ink;
  uniform vec2 clip;
  )")+orderedInkShader+R"(
  out vec4 result;
  void main(){
   ivec2 pixel=ivec2(gl_FragCoord.xy);
   vec2 p=gl_FragCoord.xy/vec2(textureSize(original,0));
   vec3 base=texelFetch(original,pixel,0).rgb;
   vec2 field=texture(horizon,p).rg;
   // Reject interpolated shadows on the wrong side of a silhouette.
   float z=texelFetch(geometry,pixel,0).r;
   float distance=clip.y/(2.*z-1.-clip.x);
   float shade=field.x*(1.-smoothstep(.14,.55,abs(18.*field.y-distance)));
   if(ink.z>0.)base*=1.-.72*shade;
   else if(base.r==base.g&&base.g==base.b&&orderedThreshold(ivec2(gl_FragCoord.yx*ink.x)+ivec2(0,1))<shade)
    base=vec3(ink.y);
   result=vec4(base,1.);
  })").c_str());
  glUseProgram(prog);
  if(!gather||!resolve)return;
  projection=glGetUniformLocation(gather,"projection");
  dimensions=glGetUniformLocation(gather,"inverseSize");
  ink=glGetUniformLocation(resolve,"ink");
  clip=glGetUniformLocation(resolve,"clip");
  glGenTextures(1,&color);glGenTextures(1,&depth);glGenTextures(1,&horizon);
  glGenFramebuffers(1,&field);
 }

 static void attach(GLuint tex,int unit,int w,int h,GLenum format,GLenum channels,GLint filter){
  const bool z=channels==GL_DEPTH_COMPONENT;
  glActiveTexture(GL_TEXTURE0+unit);
  glBindTexture(GL_TEXTURE_2D,tex);
  glTexImage2D(GL_TEXTURE_2D,0,format,w,h,0,channels,z?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filter);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glFramebufferTexture2D(GL_FRAMEBUFFER,z?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 }

 bool begin(int w,int h,GLuint target=0){
  if(!(lightingFlags&Occlusion)||w<1||h<1)return false;
  if(!scene){glGenFramebuffers(1,&scene);init();}
  if(!field)return false;
  if(width!=w||height!=h){
   width=w;height=h;
   float scale=std::min(.5f,640.f/std::max(w,h));
   sw=std::max(1,int(w*scale));sh=std::max(1,int(h*scale));
   glBindFramebuffer(GL_FRAMEBUFFER,field);
   attach(horizon,14,sw,sh,GL_RG8,GL_RG,GL_LINEAR);
   complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
   glBindFramebuffer(GL_FRAMEBUFFER,scene);
   attach(color,12,w,h,GL_RGBA8,GL_RGBA,GL_NEAREST);
   attach(depth,13,w,h,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_NEAREST);
   glActiveTexture(GL_TEXTURE0);
   complete=complete&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
   if(!complete)glBindFramebuffer(GL_FRAMEBUFFER,target);
  }
  if(!complete)return false;
  glBindFramebuffer(GL_FRAMEBUFFER,scene);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  return true;
 }

 void finish(const mat4& vp,GLuint target=0)const{
  // Derive the lens parameters from the actual camera, including FOV changes.
  vec3 forward(vp[0].w,vp[1].w,vp[2].w),up(vp[0].y,vp[1].y,vp[2].y);
  float a=glm::dot(forward,vec3(vp[0].z,vp[1].z,vp[2].z)),b=vp[3].z-a*vp[3].w;
  glDisable(GL_DEPTH_TEST);
  glBindFramebuffer(GL_FRAMEBUFFER,field);glViewport(0,0,sw,sh);
  glUseProgram(gather);
  glUniform3f(projection,a,b,glm::length(up)*height*.5f);
  glUniform2f(dimensions,1.f/sw,1.f/sh);
  glDrawArrays(GL_TRIANGLES,0,3);
  glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,width,height);
  glUseProgram(resolve);
  glUniform2f(clip,a,b);
  glUniform3f(ink,1.f/ditherCells[ditherIndex],darkMode?.90f:0.f,equippedTheme()!=ClassicTheme);
  glDrawArrays(GL_TRIANGLES,0,3);
  glUseProgram(prog);
  perf.calls+=2;perf.triangles+=2;
 }
};
static AmbientPass ambient;
