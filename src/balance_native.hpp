#pragma once
#include <atomic>
#include <cerrno>
#include <optional>
static std::filesystem::path balanceConsentFile(){
 auto slot=slotPath();
 return slot.empty()?slot:slot.parent_path()/"balance-consent-v1";
}
// A missing marker is the only state eligible for first-use initialization.
// A malformed marker, special file or read error always disables collection.
static std::optional<bool> balancePreferenceAt(const std::filesystem::path& path){
 if(path.empty())return false;
 std::error_code ec;
 const auto status=std::filesystem::symlink_status(path,ec);
 if(status.type()==std::filesystem::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))return std::nullopt;
 if(ec||!std::filesystem::is_regular_file(status))return false;
 char bytes[2]{};
#ifdef _WIN32
 // Let another running copy atomically replace the setting during this read.
 HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)return false;
 DWORD count=0;
 const bool enabled=ReadFile(file,bytes,sizeof bytes,&count,nullptr)&&count==1&&bytes[0]=='1';
 CloseHandle(file);
 return enabled;
#else
 std::ifstream in(path,std::ios::binary);
 in.read(bytes,sizeof bytes);
 return in.eof()&&in.gcount()==1&&bytes[0]=='1';
#endif
}
static bool balanceFlagAt(const std::filesystem::path& path){
 return balancePreferenceAt(path).value_or(false);
}
// All preference writers serialize first-use and explicit decisions here. The
// existing slot writer publishes the byte via an atomic same-directory rename.
class BalanceSettingsLock {
#ifdef _WIN32
 HANDLE file=INVALID_HANDLE_VALUE;
 OVERLAPPED range{};
public:
 explicit BalanceSettingsLock(const std::filesystem::path& path){
  file=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                   nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(file!=INVALID_HANDLE_VALUE&&!LockFileEx(file,LOCKFILE_EXCLUSIVE_LOCK,0,1,0,&range)){
   CloseHandle(file);file=INVALID_HANDLE_VALUE;
  }
 }
 explicit operator bool()const{return file!=INVALID_HANDLE_VALUE;}
 ~BalanceSettingsLock(){if(*this){UnlockFileEx(file,0,1,0,&range);CloseHandle(file);}}
#else
 int fd=-1;
public:
 explicit BalanceSettingsLock(const std::filesystem::path& path){
  fd=open(path.c_str(),O_WRONLY|O_CREAT|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK,0600);
  if(fd<0)return;
  int result;
  do{result=flock(fd,LOCK_EX);}while(result<0&&errno==EINTR);
  if(result<0){close(fd);fd=-1;}
 }
 explicit operator bool()const{return fd>=0;}
 ~BalanceSettingsLock(){if(fd>=0)close(fd);}
#endif
 BalanceSettingsLock(const BalanceSettingsLock&)=delete;
 BalanceSettingsLock& operator=(const BalanceSettingsLock&)=delete;
};
static constexpr char balanceSettingsLockFile[]="balance-settings-v2.lock";
static bool readBalanceConsent(){
#ifdef ROOK_BENCH
 return false;
#else
 if(balance::excludedSession)return false;
 const auto path=balanceConsentFile();
 if(const auto saved=balancePreferenceAt(path))return *saved;
 const auto directory=path.parent_path();
 BalanceSettingsLock lock(directory/balanceSettingsLockFile);
 if(!lock)return false;
 if(const auto saved=balancePreferenceAt(path))return *saved;
 // Earlier versions deleted the flag on opt-out. Any old app-data entry,
 // including a leftover save or consent lock, is evidence of a prior install.
 std::error_code ec;
 std::filesystem::directory_iterator entries(directory,ec),end;
 while(!ec&&entries!=end&&entries->path().filename()==balanceSettingsLockFile)entries.increment(ec);
 if(ec)return false;
 const bool fresh=entries==end;
 if(!writeSlotAt(path,{},Bytes{uint8_t(fresh?'1':'0')}))return balanceFlagAt(path);
 return fresh;
#endif
}
static bool storeBalanceConsent(bool enabled){
#ifdef ROOK_BENCH
 return false;
#else
 if(balance::excludedSession)return false;
 const auto path=balanceConsentFile();
 if(path.empty())return false;
 BalanceSettingsLock lock(path.parent_path()/balanceSettingsLockFile);
 if(!lock)return false;
 std::error_code ec;
 const auto status=std::filesystem::symlink_status(path,ec);
 if(ec&&ec!=std::errc::no_such_file_or_directory)return false;
 if(std::filesystem::exists(status)&&!std::filesystem::is_regular_file(status))return false;
 return writeSlotAt(path,readSlotAt(path),Bytes{uint8_t(enabled?'1':'0')});
#endif
}
static void balanceNonce(uint32_t* words){
 std::random_device random;
 for(int i=0;i<4;++i)words[i]=random();
}
static std::future<ServiceReply> balanceRequest;
static std::atomic<unsigned> balanceGeneration{0};
static bool sendBalanceBatch(const std::string& payload){
#ifdef __ANDROID__
 // Other Android apps can set the room server in their launch intent.
 // The device's balance setting authorizes uploads to Rookfall itself.
 std::string url=rookfallServiceRoot;
#else
 auto url=cloudEndpoint();
#endif
 auto flag=balanceConsentFile();
 const unsigned generation=balanceGeneration.load();
 balanceRequest=std::async(std::launch::async,[url=std::move(url),flag=std::move(flag),payload,generation]{
  // Another running copy may have withdrawn device consent while this one
  // was offline. Recheck on the worker before handing the body to the OS.
  if(!balanceFlagAt(flag)||generation!=balanceGeneration.load())return ServiceReply{-2,{}};
  return url.empty()?ServiceReply{}:nativePost(url+"telemetry-v1",payload);
 });
 return true;
}
static int pollBalancePost(){
 if(!serviceReady(balanceRequest))return -1;
 try{return balanceRequest.get().status;}catch(...){return 0;}
}
// The OS request has already been submitted. Forget its payload and result;
// no queued or retried requests survive withdrawal.
static void cancelBalancePost(){++balanceGeneration;}
