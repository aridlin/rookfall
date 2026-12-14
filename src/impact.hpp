// The regular palette is evaluated while drawing the scene. The exceptional
// contact image is latched once and held through the short hit stop.
static GLuint hitProgram,hitTexture,edgeTexture,edgeFramebuffer,captureFramebuffer,captureDepth;
static bool captureSupported=false,writingCapture=false;
static bool edgeReady=false,edgeSupported=false;
static GLint hitFocus,hitPhase,hitAccent,hitLuminance,hitDark;
static bool latched=false;
static unsigned latchedContact=0;
static int snapW=0,snapH=0;
static void resetHit(){latched=false;}
static void initImpact(){
 snapW=snapH=0;
 latched=edgeReady=edgeSupported=captureSupported=writingCapture=false;
 const char* vs=R"(#version 300 es
 void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0.,1.);})";
 const char* fs=R"(#version 300 es
 precision highp float;precision highp int;
 uniform sampler2D capture;uniform sampler2D edges;uniform vec2 focus;uniform vec3 ink;uniform float inkLuminance;uniform int phase;uniform bool darkImpact;out vec4 color;
 vec3 palette(float value){
  if(darkImpact){if(abs(value-.075)<.006||abs(value-.90)<.006)return vec3(value);return ink;}
  if(value==0.)return vec3(0.);
  if(value==1.)return vec3(1.);
  return ink;
 }
 float lum(ivec2 p){
  float red=texelFetch(capture,clamp(p,ivec2(0),textureSize(capture,0)-1),0).r;
  return darkImpact?(abs(red-.075)<.006||abs(red-.90)<.006?red:inkLuminance):(red>0.&&red<1.?inkLuminance:red);
 }
 float edgeAt(ivec2 p,float scale){
  ivec2 x=ivec2(max(1,int(2.*scale)),0),y=x.yx;
  float ne=lum(p+x+y),se=lum(p+x-y),nw=lum(p-x+y),sw=lum(p-x-y);
  vec2 g=vec2(ne+2.*lum(p+x)+se-nw-2.*lum(p-x)-sw,
              ne+2.*lum(p+y)+nw-se-2.*lum(p-y)-sw);
  return step(.49,dot(g,g));
 }
 void main(){
  ivec2 p=ivec2(gl_FragCoord.xy);
  float scale=float(textureSize(capture,0).y)/720.;
  if(phase<0){color=vec4(edgeAt(p,scale),0.,0.,1.);return;}
  if((phase&1)==1&&((p.x+2*p.y)&3)==0){
    color=vec4(palette(texelFetch(capture,p,0).r),1.);
    return;
  }
  vec2 d=gl_FragCoord.xy-focus;
  float lane=(atan(d.y,d.x)+3.14159)*10.;float seed=fract(sin(floor(lane)*74.32)*2134.8);
  float ray=abs(fract(lane)-.5)<.055&&length(d)>(75.+seed*170.)*scale?1.:0.;
  float edge=phase>=2?texelFetch(edges,p,0).r:edgeAt(p,scale);
  float silhouette=max(ray,edge);
  color=vec4(vec3(darkImpact?1.-silhouette:silhouette),1.);
 })";
 hitProgram=glCreateProgram();glAttachShader(hitProgram,compile(GL_VERTEX_SHADER,vs));glAttachShader(hitProgram,compile(GL_FRAGMENT_SHADER,fs));
 glLinkProgram(hitProgram);glUseProgram(hitProgram);glUniform1i(glGetUniformLocation(hitProgram,"capture"),1);
 glUniform1i(glGetUniformLocation(hitProgram,"edges"),2);
 hitAccent=glGetUniformLocation(hitProgram,"ink");
 hitLuminance=glGetUniformLocation(hitProgram,"inkLuminance");
 hitDark=glGetUniformLocation(hitProgram,"darkImpact");
 hitFocus=glGetUniformLocation(hitProgram,"focus");hitPhase=glGetUniformLocation(hitProgram,"phase");
 glGenTextures(1,&hitTexture);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,hitTexture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glGenFramebuffers(1,&edgeFramebuffer);
 glGenFramebuffers(1,&captureFramebuffer);glGenRenderbuffers(1,&captureDepth);
 glGenTextures(1,&edgeTexture);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,edgeTexture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0);glUseProgram(prog);
}
static bool contactVisible(const HammerContact& contact,float length){
 return contact.pending||contact.age<length;
}
static int impactSeat(){
 if(!coopActive)return 0;
 if(onlineSeat>=0)return onlineSeat;
 // An exceptional capture takes priority over an ordinary contact in couch play.
 for(int seat:{0,1})if(hammerContact[seat].cinematic&&contactVisible(hammerContact[seat],hammerStop))return seat;
 const bool capture0=hammerContact[0].lethal&&contactVisible(hammerContact[0],hammerStop);
 const bool capture1=hammerContact[1].lethal&&contactVisible(hammerContact[1],hammerStop);
 if(capture0!=capture1)return capture1?1:0;
 if(contactVisible(hammerContact[0],hammerStop)!=contactVisible(hammerContact[1],hammerStop))
  return contactVisible(hammerContact[1],hammerStop)?1:0;
 return hammerContact[1].age<hammerContact[0].age?1:0;
}
static bool hasHammerImpact(){
 const auto& hit=hammerContact[impactSeat()];
 return !accessibilityMode&&hit.cinematic&&contactVisible(hit,hammerStop);
}
static bool reuseImpact(int width,int height){
 return hasHammerImpact()&&latched&&latchedContact==hammerContact[impactSeat()].sequence&&snapW==width&&snapH==height;
}
static void resizeImpactBuffers(int width,int height,GLuint target){
 // White, black and the one accent already have distinct red values.
 // A single channel can store the impact capture without changing its ink.
 glTexImage2D(GL_TEXTURE_2D,0,GL_R8,width,height,0,GL_RED,GL_UNSIGNED_BYTE,nullptr);
 glBindFramebuffer(GL_FRAMEBUFFER,captureFramebuffer);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,hitTexture,0);
 glBindRenderbuffer(GL_RENDERBUFFER,captureDepth);
 glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,captureDepth);
 captureSupported=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 if(!captureSupported)glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,width,height,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
 glActiveTexture(GL_TEXTURE2);
 glTexImage2D(GL_TEXTURE_2D,0,GL_R8,width,height,0,GL_RED,GL_UNSIGNED_BYTE,nullptr);
 glBindFramebuffer(GL_FRAMEBUFFER,edgeFramebuffer);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,edgeTexture,0);
 edgeSupported=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 glBindFramebuffer(GL_FRAMEBUFFER,target);
 glActiveTexture(GL_TEXTURE1);snapW=width;snapH=height;
}
static void beginImpactCapture(int width,int height,GLuint target){
 if(!hasHammerImpact())return;
 if(snapW!=width||snapH!=height){
  glActiveTexture(GL_TEXTURE1);resizeImpactBuffers(width,height,target);glActiveTexture(GL_TEXTURE0);
 }
 writingCapture=captureSupported;
 if(writingCapture)glBindFramebuffer(GL_FRAMEBUFFER,captureFramebuffer);
}
static void renderImpactEdges(GLuint target){
 glActiveTexture(GL_TEXTURE2);
 glBindTexture(GL_TEXTURE_2D,0);
 glBindFramebuffer(GL_FRAMEBUFFER,edgeFramebuffer);
 glUniform1i(hitPhase,-1);
 glDrawArrays(GL_TRIANGLES,0,3);
 glBindFramebuffer(GL_FRAMEBUFFER,target);
 glBindTexture(GL_TEXTURE_2D,edgeTexture);
 glActiveTexture(GL_TEXTURE0);
 edgeReady=true;perf.calls++;perf.triangles++;
}
static void impact(const mat4& vp,int width,int height,GLuint target){
 if(!hasHammerImpact()){latched=false;return;}
 auto& contact=hammerContact[impactSeat()];
 if(!reuseImpact(width,height)){
  glActiveTexture(GL_TEXTURE1);
  if(snapW!=width||snapH!=height)resizeImpactBuffers(width,height,target);
  edgeReady=false;
  if(writingCapture){glBindFramebuffer(GL_FRAMEBUFFER,target);writingCapture=false;}
  else glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);
  glActiveTexture(GL_TEXTURE0);latched=true;latchedContact=contact.sequence;
 }
 // The first presented image is the inked pose even after a long frame.
 glm::vec4 at=vp*glm::vec4(contact.point,1.f);
 glUseProgram(hitProgram);glDisable(GL_DEPTH_TEST);
 unsigned color=accents[accent].rgb;
 vec3 palette(((color>>16)&255)/255.f,((color>>8)&255)/255.f,(color&255)/255.f);
 glUniform3fv(hitAccent,1,glm::value_ptr(palette));
 glUniform1i(hitDark,darkMode);
 glUniform1f(hitLuminance,glm::dot(palette,vec3(.21f,.72f,.07f)));
 if(edgeSupported&&!edgeReady)renderImpactEdges(target);
 glUniform2f(hitFocus,width*(.5f+.5f*at.x/at.w),height*(.5f+.5f*at.y/at.w));glUniform1i(hitPhase,(edgeReady?2:0)+(!contact.pending&&contact.age>.053f));
 perf.calls++;perf.triangles++;glDrawArrays(GL_TRIANGLES,0,3);glUseProgram(prog);
 contact.pending=false;
}
