#pragma once
#include <algorithm>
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
static constexpr size_t balanceOutboxCapacity=8;
static std::filesystem::path balanceOutbox(const std::filesystem::path& preference){
 return preference.empty()?std::filesystem::path():preference.parent_path()/"balance-outbox";
}
static std::string balanceBatchName(const std::string& payload){
 constexpr char prefix[]="\"run\":\"";
 const size_t field=payload.find(prefix);
 if(field==std::string::npos)return {};
 const size_t start=field+sizeof prefix-1;
 const std::string run=payload.substr(start,32);
 if(!balance::validPlayerId(run)||payload.compare(start+32,8,"\",\"seq\":")!=0)return {};
 const size_t sequence=start+40,end=payload.find_first_not_of("0123456789",sequence);
 if(end==std::string::npos||end<=sequence||end-sequence>10||payload[end]!=',')return {};
 return run+'-'+payload.substr(sequence,end-sequence)+".json";
}
struct BalanceOutboxEntry{
 std::filesystem::path path;
 std::filesystem::file_time_type saved;
};
static std::vector<BalanceOutboxEntry> balanceOutboxFiles(const std::filesystem::path& directory,bool discard=false){
 std::vector<BalanceOutboxEntry> entries;
 std::error_code error;
 if(directory.empty()||!std::filesystem::is_directory(std::filesystem::symlink_status(directory,error)))return entries;
 const auto cutoff=std::filesystem::file_time_type::clock::now()-std::chrono::hours(24*7);
 for(std::filesystem::directory_iterator item(directory,error),end;!error&&item!=end;item.increment(error)){
  std::error_code fileError;
  if(item->path().extension()!=".json"||!std::filesystem::is_regular_file(item->symlink_status(fileError)))continue;
  const auto saved=item->last_write_time(fileError);
  if(fileError)continue;
  if(discard||saved<cutoff)std::filesystem::remove(item->path(),fileError);
  else entries.push_back({item->path(),saved});
 }
 std::sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){
  return a.saved==b.saved?a.path<b.path:a.saved<b.saved;
 });
 return entries;
}
static void discardNativeBalance(const std::filesystem::path& preference){
 const auto directory=balanceOutbox(preference);
 balanceOutboxFiles(directory,true);
 std::error_code ignored;
 if(!directory.empty()&&std::filesystem::is_directory(std::filesystem::symlink_status(directory,ignored)))
  std::filesystem::remove(directory/"pending.tmp",ignored);
}
static void retainNativeBalance(const std::string& payload){
#ifndef ROOK_BENCH
 const auto preference=balanceConsentFile(),directory=balanceOutbox(preference);
 const auto name=balanceBatchName(payload);
 if(directory.empty()||name.empty())return;
 BalanceSettingsLock lock(preference.parent_path()/balanceSettingsLockFile);
 if(!lock||!balanceFlagAt(preference))return;
 std::error_code error;
 std::filesystem::create_directory(directory,error);
 if(error||!std::filesystem::is_directory(std::filesystem::symlink_status(directory,error)))return;
 auto queue=balanceOutboxFiles(directory);
 const auto path=directory/name;
 if(std::any_of(queue.begin(),queue.end(),[&](const auto& entry){return entry.path==path;}))return;
 // Publish under the same preference lock so withdrawal cannot leave files behind.
 const auto temp=directory/"pending.tmp";
 std::ofstream out(temp,std::ios::binary|std::ios::trunc);
 if(!out)return;
 out.write(payload.data(),std::streamsize(payload.size()));out.close();
 if(!out)return;
 std::filesystem::rename(temp,path,error);
 if(error)return;
 const auto waiting=std::min(queue.size(),balanceOutboxCapacity-1);
 for(size_t i=0;i<queue.size()-waiting;++i)std::filesystem::remove(queue[i].path,error);
#else
 (void)payload;
#endif
}
static void restoreNativeBalance(){
 balance::retainBatch=retainNativeBalance;
 if(balance::excludedSession)return;
 const auto preference=balanceConsentFile();
 if(!balance::consent){
  if(preference.empty()||balancePreferenceAt(preference)!=false)return;
  BalanceSettingsLock lock(preference.parent_path()/balanceSettingsLockFile);
  if(lock&&!balanceFlagAt(preference))discardNativeBalance(preference);
  return;
 }
 const auto entries=balanceOutboxFiles(balanceOutbox(preference));
 const size_t first=entries.size()>balanceOutboxCapacity?entries.size()-balanceOutboxCapacity:0;
 for(size_t i=first;i<entries.size();++i){
  const auto& file=entries[i].path;
  const auto data=readSlotAt(file);
  if(data.empty()||data.size()>32768)continue;
  std::string payload(data.begin(),data.end());
  if(file.filename()!=balanceBatchName(payload))continue;
  if(balance::current.empty())balance::current=std::move(payload);
  else balance::pending.push_back(std::move(payload));
 }
}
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
 if(!writeSlotAt(path,{},Bytes{uint8_t('1')}))return balanceFlagAt(path);
 return true;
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
 if(!writeSlotAt(path,readSlotAt(path),Bytes{uint8_t(enabled?'1':'0')}))return false;
 if(!enabled)discardNativeBalance(path);
 return true;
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
  if(!balanceFlagAt(flag)){
   if(!flag.empty()&&balancePreferenceAt(flag)==false){
    BalanceSettingsLock lock(flag.parent_path()/balanceSettingsLockFile);
    if(lock&&!balanceFlagAt(flag))discardNativeBalance(flag);
   }
   return ServiceReply{-2,{}};
  }
  if(generation!=balanceGeneration.load())return ServiceReply{-2,{}};
  auto reply=url.empty()?ServiceReply{}:nativePost(url+"telemetry-v1",payload);
  const int status=reply.status;
  if((status>=200&&status<300)||(status>=400&&status<500&&status!=408&&status!=429)){
   const auto directory=balanceOutbox(flag);
   const auto name=balanceBatchName(payload);
   std::error_code ignored;
   if(!directory.empty()&&!name.empty()&&
      std::filesystem::is_directory(std::filesystem::symlink_status(directory,ignored)))
    std::filesystem::remove(directory/name,ignored);
  }
  return reply;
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
