// The regular palette is evaluated while drawing the scene. The exceptional
// contact image is latched once and held through the short hit stop.
static GLuint hitProgram,hitTexture;
static GLint hitFocus,hitPhase;
static bool latched=false;
static int snapW=0,snapH=0;
static void initImpact(){
 const char* vs=R"(#version 300 es
 void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0.,1.);})";
 const char* fs=R"(#version 300 es
 precision highp float;precision highp int;
 uniform sampler2D capture;uniform vec2 focus;uniform int phase;out vec4 color;
 float lum(ivec2 p){return dot(texelFetch(capture,clamp(p,ivec2(0),textureSize(capture,0)-1),0).rgb,vec3(.21,.72,.07));}
 void main(){
  ivec2 p=ivec2(gl_FragCoord.xy);vec2 d=gl_FragCoord.xy-focus;
  float scale=float(textureSize(capture,0).y)/720.;
  float lane=(atan(d.y,d.x)+3.14159)*10.;float seed=fract(sin(floor(lane)*74.32)*2134.8);
  float ray=abs(fract(lane)-.5)<.055&&length(d)>(75.+seed*170.)*scale?1.:0.;
  ivec2 x=ivec2(max(1,int(2.*scale)),0),y=x.yx;
  float ne=lum(p+x+y),se=lum(p+x-y),nw=lum(p-x+y),sw=lum(p-x-y);
  vec2 g=vec2(ne+2.*lum(p+x)+se-nw-2.*lum(p-x)-sw,
              ne+2.*lum(p+y)+nw-se-2.*lum(p-y)-sw);
  vec3 ink=vec3(max(ray,step(.49,dot(g,g))));
  if(phase==1&&((p.x+2*p.y)&3)==0)ink=texelFetch(capture,p,0).rgb;
  color=vec4(ink,1.);
 })";
 hitProgram=glCreateProgram();glAttachShader(hitProgram,compile(GL_VERTEX_SHADER,vs));glAttachShader(hitProgram,compile(GL_FRAGMENT_SHADER,fs));
 glLinkProgram(hitProgram);glUseProgram(hitProgram);glUniform1i(glGetUniformLocation(hitProgram,"capture"),1);
 hitFocus=glGetUniformLocation(hitProgram,"focus");hitPhase=glGetUniformLocation(hitProgram,"phase");
 glGenTextures(1,&hitTexture);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,hitTexture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0);glUseProgram(prog);
}
static bool reuseImpact(){
 return flashAge<.082f&&latched&&snapW==fw&&snapH==fh;
}
static void impact(const mat4& vp){
 if(flashAge>=.082f){latched=false;return;}
 if(!reuseImpact()){
  glActiveTexture(GL_TEXTURE1);
  if(snapW!=fw||snapH!=fh){glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,fw,fh,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);snapW=fw;snapH=fh;}
  glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,fw,fh);glActiveTexture(GL_TEXTURE0);latched=true;
 }
 if(flashAge<.017f){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);return;}
 glm::vec4 at=vp*glm::vec4(g.x+g.dirX*1.6f,.68f,g.z+g.dirZ*1.6f,1);
 glUseProgram(hitProgram);glDisable(GL_DEPTH_TEST);
 glUniform2f(hitFocus,fw*(.5f+.5f*at.x/at.w),fh*(.5f+.5f*at.y/at.w));glUniform1i(hitPhase,flashAge>.053f);
 perf.calls++;perf.triangles++;glDrawArrays(GL_TRIANGLES,0,3);glUseProgram(prog);
}
