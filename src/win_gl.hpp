#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define SDL_MAIN_HANDLED
#include <windows.h>
#include <GL/glcorearb.h>
#include <SDL2/SDL.h>
static PFNGLACTIVETEXTUREPROC glActiveTexture;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBINDTEXTUREPROC glBindTexture;
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLBLENDFUNCPROC glBlendFunc;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLBUFFERSUBDATAPROC glBufferSubData;
static PFNGLGENERATEMIPMAPPROC glGenerateMipmap;
static PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer;
static PFNGLBLITFRAMEBUFFERPROC glBlitFramebuffer;
static PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus;
static PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D;
static PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers;
static PFNGLBINDRENDERBUFFERPROC glBindRenderbuffer;
static PFNGLGENRENDERBUFFERSPROC glGenRenderbuffers;
static PFNGLRENDERBUFFERSTORAGEPROC glRenderbufferStorage;
static PFNGLFRAMEBUFFERRENDERBUFFERPROC glFramebufferRenderbuffer;
static PFNGLCLEARPROC glClear;
static PFNGLCLEARCOLORPROC glClearColor;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLCOPYTEXSUBIMAGE2DPROC glCopyTexSubImage2D;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLDEPTHFUNCPROC glDepthFunc;
static PFNGLDEPTHMASKPROC glDepthMask;
static PFNGLDISABLEPROC glDisable;
static PFNGLDRAWARRAYSPROC glDrawArrays;
static PFNGLDRAWBUFFERSPROC glDrawBuffers;
static PFNGLREADBUFFERPROC glReadBuffer;
static PFNGLDRAWARRAYSINSTANCEDPROC glDrawArraysInstanced;
static PFNGLDRAWELEMENTSPROC glDrawElements;
static PFNGLENABLEPROC glEnable;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLGENBUFFERSPROC glGenBuffers;
static PFNGLGENTEXTURESPROC glGenTextures;
static PFNGLGENVERTEXARRAYSPROC glGenVertexArrays;
static PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETSTRINGPROC glGetString;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLTEXIMAGE2DPROC glTexImage2D;
static PFNGLTEXSUBIMAGE2DPROC glTexSubImage2D;
static PFNGLTEXPARAMETERIPROC glTexParameteri;
static PFNGLUNIFORM1FPROC glUniform1f;
static PFNGLUNIFORM1IPROC glUniform1i;
static PFNGLUNIFORM2FPROC glUniform2f;
static PFNGLUNIFORM3FPROC glUniform3f;
static PFNGLUNIFORM3FVPROC glUniform3fv;
static PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
static PFNGLVERTEXATTRIBDIVISORPROC glVertexAttribDivisor;
static PFNGLVIEWPORTPROC glViewport;
static PFNGLREADPIXELSPROC glReadPixels;
static PFNGLGETERRORPROC glGetError;
static bool loadGL(){
#define LOAD(name) name=reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress(#name));if(!name)return false;
 LOAD(glReadPixels)
 LOAD(glGetError)
 LOAD(glActiveTexture)
 LOAD(glAttachShader)
 LOAD(glBindBuffer)
 LOAD(glBindTexture)
 LOAD(glBindVertexArray)
 LOAD(glBlendFunc)
 LOAD(glBufferData)
 LOAD(glBufferSubData)
 LOAD(glGenerateMipmap)
 LOAD(glBindFramebuffer)
 LOAD(glBlitFramebuffer)
 LOAD(glCheckFramebufferStatus)
 LOAD(glFramebufferTexture2D)
 LOAD(glGenFramebuffers)
 LOAD(glBindRenderbuffer)
 LOAD(glGenRenderbuffers)
 LOAD(glRenderbufferStorage)
 LOAD(glFramebufferRenderbuffer)
 LOAD(glClear)
 LOAD(glClearColor)
 LOAD(glCompileShader)
 LOAD(glCopyTexSubImage2D)
 LOAD(glCreateProgram)
 LOAD(glCreateShader)
 LOAD(glDeleteShader)
 LOAD(glDepthFunc)
 LOAD(glDepthMask)
 LOAD(glDisable)
 LOAD(glDrawArrays)
 LOAD(glDrawBuffers)
 LOAD(glReadBuffer)
 LOAD(glDrawArraysInstanced)
 LOAD(glDrawElements)
 LOAD(glEnable)
 LOAD(glEnableVertexAttribArray)
 LOAD(glGenBuffers)
 LOAD(glGenTextures)
 LOAD(glGenVertexArrays)
 LOAD(glGetProgramInfoLog)
 LOAD(glGetProgramiv)
 LOAD(glGetShaderInfoLog)
 LOAD(glGetShaderiv)
 LOAD(glGetString)
 LOAD(glGetUniformLocation)
 LOAD(glLinkProgram)
 LOAD(glShaderSource)
 LOAD(glTexImage2D)
 LOAD(glTexSubImage2D)
 LOAD(glTexParameteri)
 LOAD(glUniform1f)
 LOAD(glUniform1i)
 LOAD(glUniform2f)
 LOAD(glUniform3f)
 LOAD(glUniform3fv)
 LOAD(glUniformMatrix4fv)
 LOAD(glUseProgram)
 LOAD(glVertexAttribPointer)
 LOAD(glVertexAttribDivisor)
 LOAD(glViewport)
#undef LOAD
 return true;
}
