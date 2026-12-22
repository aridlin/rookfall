// Download-only checks. Run with two signed release directories in ascending
// order, or with --live and an expected release directory. Never launch either
// the game or the installer. Use a fresh scratch directory for every invocation.
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
#include <SDL.h>
#undef main
#define ROOKFALL_VERSION "0.0.0"
#include "../src/update.hpp"
using namespace buildUpdate;
static void require(bool test,const char* message){
 if(!test)throw std::runtime_error(message);
}
int main(int argc,char** argv){
 if(argc!=4)return 2;
 const fs::path folder=argv[3],newer=argv[2],staged=folder/"test.download";
 require(fs::create_directory(folder),"use an empty new scratch directory");
 const auto data=load(newer/manifestName,4096);
 const auto expected=metadata(folder,data);
 require(expected.size>0&&matches(newer/assetName,folder,expected),"invalid signed reference");
 Release chosen;
 if(std::string(argv[1])=="--live"){
  auto live=[](const std::string& url,const fs::path& out,size_t limit){
   bool ok=fetch(url,out,limit);
   std::cout<<url<<" "<<(ok?"OK":"unavailable")<<std::endl;
   return ok;
  };
  require(download(folder,staged,"0.20.0",chosen,live)==UpdateResult::Ready,"live release not ready");
  require(load(folder/manifestName,4096)==data&&matches(staged,folder,expected),"different live release");
  std::cout<<"Verified live signed download "<<chosen.version<<std::endl;
  return 0;
 }
 const fs::path older=argv[1];
 auto old=load(older/manifestName,4096);
 require(versionNumber(metadata(folder,old).version)<versionNumber(expected.version)&&metadata(folder,old).size,"invalid older fixture");
 enum Mode {Good,Missing,Stale,Corrupt};
 auto test=[&](Mode one,Mode two,Mode binary1,Mode binary2,const std::string& installed,UpdateResult wanted){
  int transfers=0;
  auto fixture=[&](const std::string& url,const fs::path& out,size_t limit){
   bool gh=url.rfind(mirror,0)==0;
   if(limit==4096){
    require(url==(gh?std::string(mirror)+"latest/download/":std::string(host))+manifestName,"wrong feed URL");
    auto mode=gh?two:one;
    if(mode==Missing)return false;
    auto response=mode==Stale?old:data;
    if(mode==Corrupt)response[0]^=1;
    return store(out,response);
   }
   transfers++;
   require(limit==expected.size,"incorrect download bound");
   const auto base=gh?std::string(mirror)+"download/v"+expected.version:std::string(host)+expected.revision;
   require(url==base+"/"+assetName,"asset version mismatch");
   auto mode=gh?binary2:binary1;
   if(mode==Missing){store(out,"partial");return false;}
   auto bytes=load(newer/assetName,assetLimit);
   if(mode==Corrupt)bytes.back()^=1;
   return store(out,bytes);
  };
  fs::remove(staged);
  auto result=download(folder,staged,installed,chosen,fixture);
  require(result==wanted,"unexpected update result");
  if(result==UpdateResult::Ready){
   require(matches(staged,folder,expected)&&load(folder/manifestName,4096)==data,"wrong signed artifact");
  }else{
   require(!fs::exists(staged),"unverified bytes left for install");
   if(result==UpdateResult::Current)require(!transfers,"re-downloaded installed version");
  }
 };
 for(auto broken:{Missing,Corrupt,Stale}){
  test(broken,Good,Missing,Good,"0.0.0",UpdateResult::Ready);
  test(Good,broken,Good,Missing,"0.0.0",UpdateResult::Ready);
 }
 test(Good,Good,Corrupt,Good,"0.0.0",UpdateResult::Ready);
 test(Missing,Good,Good,Corrupt,"0.0.0",UpdateResult::Ready);
 test(Good,Missing,Missing,Good,"0.0.0",UpdateResult::Ready);
 test(Corrupt,Missing,Good,Good,"0.0.0",UpdateResult::Unavailable);
 test(Good,Good,Corrupt,Corrupt,"0.0.0",UpdateResult::Unavailable);
 test(Missing,Missing,Missing,Missing,"0.0.0",UpdateResult::Unavailable);
 test(Good,Stale,Good,Good,expected.version,UpdateResult::Current);
 test(Stale,Missing,Good,Good,expected.version,UpdateResult::Current);
 std::cout<<"14 signed feed, failover, digest and downgrade cases passed for "<<assetName<<std::endl;
}
