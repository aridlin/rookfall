#pragma once
#include "photo_png.hpp"
static const char* exportPhoto(){
 auto png=photo::framebuffer(fw,fh,accents[accent].rgb);if(png.empty())return "CAPTURE FAILED";
 JavaVM* vm=activity->activity->vm;JNIEnv* env=nullptr;
 bool attached=vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK;
 if(attached&&vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return "SAVE FAILED";
 int status=0;
 if(env->PushLocalFrame(5)==0){
  jobject target=activity->activity->clazz;
  jclass klass=env->GetObjectClass(target);
  jmethodID save=klass?env->GetMethodID(klass,"savePhoto","(Ljava/lang/String;[B)I"):nullptr;
  jbyteArray image=save?env->NewByteArray(jsize(png.size())):nullptr;
  if(image){
   env->SetByteArrayRegion(image,0,jsize(png.size()),reinterpret_cast<const jbyte*>(png.data()));
   jstring name=env->ExceptionCheck()?nullptr:env->NewStringUTF(photoFilename().c_str());
   if(name)status=env->CallIntMethod(target,save,name,image);
  }
  env->PopLocalFrame(nullptr);
 }
 if(env->ExceptionCheck()){env->ExceptionClear();status=0;}
 if(attached)vm->DetachCurrentThread();
 if(status==1)return "SAVED TO PICTURES / ROOKFALL";
 return status==2?"CHOOSE SAVE LOCATION":"SAVE FAILED";
}
