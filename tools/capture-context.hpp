#pragma once
#include <EGL/egl.h>
#include <EGL/eglext.h>

static bool captureContext(int width,int height){
 auto getDisplay=reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
 if(!getDisplay)return false;
 auto display=getDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
 if(!eglInitialize(display,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return false;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,
  EGL_DEPTH_SIZE,24,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig config;EGLint count=0;
 if(!eglChooseConfig(display,attr,&config,1,&count)||count!=1)return false;
 const EGLint size[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
 const EGLint version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 auto surface=eglCreatePbufferSurface(display,config,size);
 auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,version);
 return surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context);
}
