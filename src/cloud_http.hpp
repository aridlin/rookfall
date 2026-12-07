#pragma once

// HTTPS is handled by the system transport on each native target.
#include <future>
#include <mutex>
#include <sstream>
#ifndef _WIN32
#ifndef __ANDROID__
#include <dlfcn.h>
#endif
#else
#include <winhttp.h>
#endif

struct ServiceReply {int status=0;std::string body;};
#ifdef __ANDROID__
static std::string androidServiceCall(const char* method,const std::string* first=nullptr,const std::string* second=nullptr){
 auto* native=activity->activity;
 JNIEnv* env=nullptr;
 bool attached=native->vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK;
 if(attached&&native->vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return {};
 std::string answer;
 if(env->PushLocalFrame(12)==0){
  const char* signature=second?"(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;":
   first?"(Ljava/lang/String;)Ljava/lang/String;":"()Ljava/lang/String;";
  auto klass=env->GetObjectClass(native->clazz);
  auto call=env->GetMethodID(klass,method,signature);
  if(call){
   jstring result;
   if(second)result=static_cast<jstring>(env->CallObjectMethod(native->clazz,call,env->NewStringUTF(first->c_str()),env->NewStringUTF(second->c_str())));
   else if(first)result=static_cast<jstring>(env->CallObjectMethod(native->clazz,call,env->NewStringUTF(first->c_str())));
   else result=static_cast<jstring>(env->CallObjectMethod(native->clazz,call));
   if(!env->ExceptionCheck()&&result){
    const char* text=env->GetStringUTFChars(result,nullptr);
    if(text){answer=text;env->ReleaseStringUTFChars(result,text);}
   }
  }
  if(env->ExceptionCheck())env->ExceptionClear();
  env->PopLocalFrame(nullptr);
 }
 if(attached)native->vm->DetachCurrentThread();
 return answer;
}
#endif
static constexpr char rookfallServiceRoot[]="https://aridlin.pl/rookfall/";
static std::string cloudEndpoint(){
#ifdef __ANDROID__
 std::string address=androidServiceCall("serviceAddress");
#else
 const char* setting=std::getenv("ROOKFALL_SERVER");
 std::string address=setting?setting:"";
#endif
 if(address.empty())address=rookfallServiceRoot;
 if(address.back()!='/')address+='/';
 if(address.find_first_of("\r\n?#@")!=std::string::npos)return {};
 if(address.rfind("https://",0)!=0&&address.rfind("http://127.0.0.1:",0)!=0&&address.rfind("http://localhost:",0)!=0)return {};
 return address;
}

#ifdef _WIN32
struct HttpHandle {
 HINTERNET value;
 ~HttpHandle(){if(value)WinHttpCloseHandle(value);}
};
static ServiceReply nativePost(const std::string& url,const std::string& data){
 std::wstring address(url.begin(),url.end());
 URL_COMPONENTS parts{};parts.dwStructSize=sizeof parts;
 parts.dwHostNameLength=parts.dwUrlPathLength=DWORD(-1);
 if(!WinHttpCrackUrl(address.c_str(),DWORD(address.size()),0,&parts))return {};
 std::wstring host(parts.lpszHostName,parts.dwHostNameLength),path(parts.lpszUrlPath,parts.dwUrlPathLength);
 static HttpHandle session{WinHttpOpen(L"Rookfall",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
 if(!session.value)return {};
 HttpHandle connection{WinHttpConnect(session.value,host.c_str(),parts.nPort,0)};
 if(!connection.value)return {};
 auto flags=parts.nScheme==INTERNET_SCHEME_HTTPS?WINHTTP_FLAG_SECURE:0;
 HttpHandle request{WinHttpOpenRequest(connection.value,L"POST",path.c_str(),nullptr,nullptr,nullptr,flags)};
 if(!request.value)return {};
 if(url.size()>=12&&url.compare(url.size()-12,12,"telemetry-v1")==0){
  DWORD disabled=WINHTTP_DISABLE_COOKIES;
  if(!WinHttpSetOption(request.value,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof disabled))return {};
 }
 WinHttpSetTimeouts(request.value,3000,3000,4000,4000);
 DWORD redirects=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
 WinHttpSetOption(request.value,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof redirects);
 DWORD size=DWORD(data.size());
 if(!WinHttpSendRequest(request.value,L"Content-Type: text/plain\r\n",DWORD(-1),const_cast<char*>(data.data()),size,size,0)||
    !WinHttpReceiveResponse(request.value,nullptr))return {};
 DWORD status=0,bytes=sizeof status;
 if(!WinHttpQueryHeaders(request.value,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&bytes,nullptr))return {};
 ServiceReply result{int(status),{}};
 char buffer[8192];
 while(result.body.size()<150000){
  DWORD count=0;if(!WinHttpReadData(request.value,buffer,sizeof buffer,&count))return {};
  if(count==0)return result;
  result.body.append(buffer,count);
 }
 return {};
}
#elif defined(__ANDROID__)
static ServiceReply nativePost(const std::string& url,const std::string& data){
 auto response=androidServiceCall("servicePost",&url,&data);
 auto end=response.find('\n');
 if(end!=3)return {};
 return {std::atoi(response.c_str()),response.substr(end+1)};
}
#else
// The libcurl ABI values keep the standalone build independent of its development
// headers. A missing runtime library only affects the optional online features.
enum CurlOption {
 CurlWriteData=10001,CurlUrl=10002,CurlWrite=20011,CurlPostFields=10015,CurlPostSize=60,
 CurlNoSignal=99,CurlTimeout=155,CurlConnectTimeout=156,CurlHeaders=10023
};
static size_t curlBody(char* bytes,size_t size,size_t count,void* context){
 auto& body=*static_cast<std::string*>(context);
 size_t received=size*count;
 if(body.size()+received>150000)return 0;
 body.append(bytes,received);return received;
}
static ServiceReply nativePost(const std::string& url,const std::string& data){
 struct Curl {
  void* library=dlopen("libcurl.so.4",RTLD_NOW|RTLD_LOCAL);
  int (*global)(long)=library?reinterpret_cast<int(*)(long)>(dlsym(library,"curl_global_init")):nullptr;
  void* (*init)()=library?reinterpret_cast<void*(*)()>(dlsym(library,"curl_easy_init")):nullptr;
  int (*set)(void*,int,...)=library?reinterpret_cast<int(*)(void*,int,...)>(dlsym(library,"curl_easy_setopt")):nullptr;
  int (*info)(void*,int,...)=library?reinterpret_cast<int(*)(void*,int,...)>(dlsym(library,"curl_easy_getinfo")):nullptr;
  int (*run)(void*)=library?reinterpret_cast<int(*)(void*)>(dlsym(library,"curl_easy_perform")):nullptr;
  void (*release)(void*)=library?reinterpret_cast<void(*)(void*)>(dlsym(library,"curl_easy_cleanup")):nullptr;
  void* (*appendHeader)(void*,const char*)=library?reinterpret_cast<void*(*)(void*,const char*)>(dlsym(library,"curl_slist_append")):nullptr;
  void (*freeHeaders)(void*)=library?reinterpret_cast<void(*)(void*)>(dlsym(library,"curl_slist_free_all")):nullptr;
  bool ready=global&&init&&set&&info&&run&&release&&global(3L)==0;
 };
 static const Curl curl;
 if(!curl.ready)return {};
 struct Connection {
  std::mutex mutex;
  void* value=nullptr;
  void (*release)(void*)=nullptr;
  ~Connection(){if(value)release(value);}
 };
 struct HeaderList {
  void* value;
  void (*release)(void*);
  ~HeaderList(){if(value&&release)release(value);}
 };
 static Connection relay,control,cloud,telemetry;
 const auto suffix=url.substr(url.find_last_of('/')+1);
 auto& handle=suffix=="room-relay"?relay:suffix=="room-input"?control:suffix=="telemetry-v1"?telemetry:cloud;
 std::lock_guard<std::mutex> guard(handle.mutex);
 if(!handle.value){handle.value=curl.init();handle.release=curl.release;}
 if(!handle.value)return {};
 if(suffix=="telemetry-v1"){
  static const HeaderList headers{curl.appendHeader&&curl.freeHeaders?curl.appendHeader(nullptr,"Content-Type: application/json"):nullptr,curl.freeHeaders};
  if(!headers.value||curl.set(handle.value,CurlHeaders,headers.value))return {};
 }
 ServiceReply response;
 if(curl.set(handle.value,CurlUrl,url.c_str())||
    curl.set(handle.value,CurlPostFields,data.c_str())||
    curl.set(handle.value,CurlPostSize,long(data.size()))||
    curl.set(handle.value,CurlWrite,curlBody)||
    curl.set(handle.value,CurlWriteData,&response.body)||
    curl.set(handle.value,CurlNoSignal,1L)||
    curl.set(handle.value,CurlTimeout,4300L)||
    curl.set(handle.value,CurlConnectTimeout,3000L)||
    curl.run(handle.value))return {};
 long status=0;
 if(curl.info(handle.value,0x200002,&status))return {};
 response.status=int(status);
 return response;
}
#endif
static std::future<ServiceReply> sendService(const char* endpoint,std::string body){
 auto url=cloudEndpoint();
 return std::async(std::launch::async,[url=std::move(url),endpoint=std::string(endpoint),body=std::move(body)]{
  return url.empty()?ServiceReply{}:nativePost(url+endpoint,body);
 });
}
static bool serviceReady(std::future<ServiceReply>& request){
 return request.valid()&&request.wait_for(std::chrono::seconds(0))==std::future_status::ready;
}
