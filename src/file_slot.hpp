#pragma once
#include <fstream>
#include <filesystem>
#ifdef _WIN32
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
static std::filesystem::path slotPath();
static std::string saveProfileFilename(const char* name){
 if(saveProfile==0)return name;
 auto path=std::filesystem::path(name);
 return path.stem().string()+"-"+std::to_string(saveProfile+1)+path.extension().string();
}
static Bytes readSlotAt(const std::filesystem::path& path){
 std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return {};
 auto n=in.tellg();if(n<=0||n>std::streamoff(saveLimit))return {};
 Bytes b(static_cast<size_t>(n));in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),n))return {};
 return b;
}
static Bytes readSlot(){return readSlotAt(slotPath());}
static bool writeLockedSlot(const std::filesystem::path& path,const Bytes& expected,const Bytes& data){
 if(readSlotAt(path)!=expected)return false;
 auto temp=path;temp+=".tmp";
 std::ofstream out(temp,std::ios::binary|std::ios::trunc);if(!out)return false;
 if(!data.empty())out.write(reinterpret_cast<const char*>(data.data()),data.size());
 out.close();if(!out)return false;
#ifdef _WIN32
 return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
 std::error_code err;std::filesystem::rename(temp,path,err);return !err;
#endif
}
static bool writeSlotAt(const std::filesystem::path& path,const Bytes& expected,const Bytes& data){
#ifdef ROOK_BENCH
 return true;
#else
 if(path.empty())return false;
 auto lock=path;lock+=".lock";
#ifdef _WIN32
 HANDLE h=CreateFileW(lock.c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 bool ok=writeLockedSlot(path,expected,data);CloseHandle(h);return ok;
#else
 int fd=open(lock.c_str(),O_CREAT|O_RDWR,0600);if(fd<0)return false;
 bool ok=flock(fd,LOCK_EX|LOCK_NB)==0&&writeLockedSlot(path,expected,data);
 close(fd);return ok;
#endif
#endif
}
#ifdef _WIN32
class SaveQueue {
 std::filesystem::path path;
 Bytes committed;
 std::optional<Bytes> queued;
 std::optional<bool> result;
 bool writing=false,closing=false;
 std::mutex mutex;
 std::condition_variable changed;
 std::thread worker;

 bool commit(const Bytes& data){
  if(!writeSlotAt(path,committed,data))return false;
  committed=data;
  return true;
 }
 void run(){
  std::unique_lock<std::mutex> state(mutex);
  for(;;){
   changed.wait(state,[&]{return queued||closing;});
   if(!queued)return;
   auto next=std::move(*queued);queued.reset();
   writing=true;
   state.unlock();
   bool ok=commit(next);
   state.lock();
   result=ok;writing=false;
   changed.notify_all();
   state.unlock();
   SDL_Event event{};event.type=SDL_USEREVENT;SDL_PushEvent(&event);
   state.lock();
  }
 }
public:
 SaveQueue(std::filesystem::path file,const Bytes& expected)
  :path(std::move(file)),committed(expected),worker([this]{run();}){}
 ~SaveQueue(){
  {std::lock_guard<std::mutex> state(mutex);closing=true;changed.notify_all();}
  worker.join();
 }
 void submit(Bytes data){
  std::lock_guard<std::mutex> state(mutex);
  queued=std::move(data);
  changed.notify_all();
 }
 void drain(){
  std::unique_lock<std::mutex> state(mutex);
  changed.wait(state,[&]{return !queued&&!writing;});
 }
 bool sync(const Bytes& data){
  std::unique_lock<std::mutex> state(mutex);
  changed.wait(state,[&]{return !queued&&!writing;});
  result.reset();
  return commit(data);
 }
 std::optional<bool> takeResult(){
  std::lock_guard<std::mutex> state(mutex);
  auto completion=result;
  result.reset();
  return completion;
 }
};
static std::unique_ptr<SaveQueue> saveQueue;
static bool submitSave(const Bytes& expected,Bytes data){
 if(!saveQueue){
  auto path=slotPath();
  if(path.empty())return false;
  try{saveQueue=std::make_unique<SaveQueue>(std::move(path),expected);}
  catch(const std::system_error&){return false;}
 }
 saveQueue->submit(std::move(data));
 return true;
}
static void pollSaveResult(){
 if(!saveQueue)return;
 auto result=saveQueue->takeResult();
 if(result&&*result)nativeCloudChanged();
 if(result&&saveError!=!*result){saveError=!*result;renderRequested=true;}
}
#endif
static bool writeSlot(const Bytes& expected,const Bytes& data){
#ifdef ROOK_BENCH
 return true;
#elif defined(_WIN32)
 if(saveQueue)return saveQueue->sync(data);
#endif
 return writeSlotAt(slotPath(),expected,data);
}
