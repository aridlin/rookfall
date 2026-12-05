#pragma once
#include "photo_png.hpp"
#include <ctime>
#ifdef _WIN32
#include <shlobj.h>
#endif

static std::filesystem::path picturesDirectory(){
#ifdef _WIN32
 wchar_t folder[MAX_PATH]={};
 if(SHGetFolderPathW(nullptr,CSIDL_MYPICTURES|CSIDL_FLAG_CREATE,nullptr,SHGFP_TYPE_CURRENT,folder)!=S_OK)return {};
 return std::filesystem::path(folder);
#else
 const char* home=std::getenv("HOME");
 if(!home||!*home)return {};
 const char* config=std::getenv("XDG_CONFIG_HOME");
 std::filesystem::path dir=config&&*config?std::filesystem::path(config):std::filesystem::path(home)/".config";
 std::ifstream in(dir/"user-dirs.dirs");std::string line;
 const std::string prefix="XDG_PICTURES_DIR=\"";
 while(std::getline(in,line)){
  if(line.compare(0,prefix.size(),prefix)!=0)continue;
  std::string path;size_t i=prefix.size();
  if(line.compare(i,5,"$HOME")==0){path=home;i+=5;}
  for(;i<line.size()&&line[i]!='"';i++){
   if(line[i]=='\\'&&i+1<line.size())++i;
   path+=line[i];
  }
  if(i<line.size()&&std::filesystem::path(path).is_absolute())return path;
 }
 return std::filesystem::path(home)/"Pictures";
#endif
}
static const char* exportPhoto(){
 auto dir=picturesDirectory();std::error_code ec;
 if(dir.empty())return "PICTURES UNAVAILABLE";
 dir/="Rookfall";std::filesystem::create_directories(dir,ec);
 if(ec)return "PICTURES UNAVAILABLE";
 auto png=photo::framebuffer(fw,fh,accents[accent].rgb);if(png.empty())return "CAPTURE FAILED";
 for(unsigned i=0;i<32;i++){
  auto file=dir/photoFilename();
#ifdef _WIN32
  HANDLE handle=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(handle==INVALID_HANDLE_VALUE){if(GetLastError()==ERROR_FILE_EXISTS)continue;return "SAVE FAILED";}
  DWORD bytes=0;
  bool ok=WriteFile(handle,png.data(),DWORD(png.size()),&bytes,nullptr)!=0&&bytes==png.size();
  if(!CloseHandle(handle))ok=false;
#else
  int fd=open(file.c_str(),O_CREAT|O_EXCL|O_WRONLY,0644);
  if(fd<0){if(errno==EEXIST)continue;return "SAVE FAILED";}
  size_t written=0;
  while(written<png.size()){
   ssize_t n=write(fd,png.data()+written,png.size()-written);
   if(n<0&&errno==EINTR)continue;
   if(n<=0)break;
   written+=size_t(n);
  }
  bool ok=close(fd)==0&&written==png.size();
#endif
  if(ok)return "SAVED TO PICTURES / ROOKFALL";
  std::filesystem::remove(file,ec);return "SAVE FAILED";
 }
 return "SAVE FAILED";
}
