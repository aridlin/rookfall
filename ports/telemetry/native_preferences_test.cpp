// Exercise the actual native preference files and async uploader. The only
// network dependency is replaced with an in-process counter.
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>
using Bytes=std::vector<uint8_t>;
static constexpr size_t saveLimit=1u<<20;
static int saveProfile=0;
#include "../../src/file_slot.hpp"

namespace fs=std::filesystem;
namespace balance {
static bool excludedSession=false,consent=false;
static void (*retainBatch)(const std::string&)=nullptr;
static std::string current;
static std::deque<std::string> pending;
static bool validPlayerId(const std::string& id){
 return id.size()==32&&id.find_first_not_of("0123456789abcdef")==std::string::npos;
}
}
static fs::path directory;
static fs::path slotPath(){return directory.empty()?fs::path{}:directory/"run.rf";}
struct ServiceReply {int status=0;std::string body;};
static std::atomic<int> posts{0};
static std::string cloudEndpoint(){return "offline/";}
static int transportStatus=200;
static ServiceReply nativePost(const std::string&,const std::string&){++posts;return {transportStatus,{}};}
static bool serviceReady(std::future<ServiceReply>& reply){
 return reply.valid()&&reply.wait_for(std::chrono::seconds(0))==std::future_status::ready;
}
#include "../../src/balance_native.hpp"

static void selectDirectory(const fs::path& root,const std::string& name){
 directory=root/name;
 assert(fs::create_directory(directory));
}
static void writeFile(const fs::path& path,const std::string& data){
 std::ofstream file(path,std::ios::binary);
 file<<data;
 file.close();
 assert(file);
}
static void assertMarker(char value){assert(readSlotAt(balanceConsentFile())==Bytes{uint8_t(value)});}
static int upload(){
 assert(sendBalanceBatch("offline-test"));
 balanceRequest.wait();
 return pollBalancePost();
}

static void freshAndLegacy(const fs::path& root){
 selectDirectory(root,"fresh");
 assert(readBalanceConsent());
 assertMarker('1');
 assert(upload()==200&&posts==1);
 assert(storeBalanceConsent(false));
 assert(!readBalanceConsent());
 assertMarker('0');
 assert(upload()==-2&&posts==1);
 assert(storeBalanceConsent(true));
 assertMarker('1');
 // A legacy copy can still withdraw by removing the marker. In-flight clients
 // must suppress the next request without running first-use migration.
 fs::remove(balanceConsentFile());
 assert(upload()==-2&&posts==1&&!fs::exists(balanceConsentFile()));
 assert(readBalanceConsent());
 assertMarker('1');
 for(const auto name:{"settings","run.rf","cloud-link","balance-consent-v1.lock"}){
  selectDirectory(root,std::string("legacy-")+name);
  writeFile(directory/name,"");
  assert(readBalanceConsent());
  assertMarker('1');
 }
 selectDirectory(root,"legacy-enabled");
 writeFile(directory/"settings","existing");
 writeFile(balanceConsentFile(),"1");
 assert(readBalanceConsent());
 assertMarker('1');
}

static void unavailableAndInvalid(const fs::path& root){
 directory.clear();
 assert(!readBalanceConsent()&&!storeBalanceConsent(true));
 directory=root/"missing";
 assert(!readBalanceConsent()&&!storeBalanceConsent(true)&&!fs::exists(directory));
 directory=root/"file-as-directory";
 writeFile(directory,"occupied");
 assert(!readBalanceConsent()&&!storeBalanceConsent(true));
 selectDirectory(root,"invalid");
 for(const auto value:{"","yes","1x","1\n"}){
  writeFile(balanceConsentFile(),value);
  assert(!readBalanceConsent()&&upload()==-2);
  assert(fs::file_size(balanceConsentFile())==std::string(value).size());
 }
 fs::remove(balanceConsentFile());
 fs::create_directory(balanceConsentFile());
 assert(!readBalanceConsent()&&!storeBalanceConsent(true));
#ifndef _WIN32
 if(geteuid()!=0){
  selectDirectory(root,"denied");
  fs::permissions(directory,fs::perms::none);
  assert(!readBalanceConsent()&&!storeBalanceConsent(true));
  fs::permissions(directory,fs::perms::owner_all);
  assert(fs::is_empty(directory));
  writeFile(balanceConsentFile(),"1");
  fs::permissions(balanceConsentFile(),fs::perms::none);
  assert(!readBalanceConsent()&&upload()==-2);
  fs::permissions(balanceConsentFile(),fs::perms::owner_all);
 }
#endif
 selectDirectory(root,"capture");
 balance::excludedSession=true;
 assert(!readBalanceConsent()&&!storeBalanceConsent(true)&&fs::is_empty(directory));
 balance::excludedSession=false;
}

static void concurrentFirstUse(const fs::path& root){
 for(int attempt=0;attempt<24;++attempt){
  selectDirectory(root,"race-"+std::to_string(attempt));
  std::atomic<int> ready{0};
  std::vector<std::thread> starters;
  for(int copy=0;copy<6;++copy)starters.emplace_back([&,copy]{
   ++ready;
   while(ready!=6)std::this_thread::yield();
   if(attempt%2&&copy==0)assert(storeBalanceConsent(false));
   else if(attempt%2)readBalanceConsent();
   else assert(readBalanceConsent());
  });
  for(auto& thread:starters)thread.join();
  assert(readBalanceConsent()==(attempt%2==0));
  assertMarker(attempt%2?'0':'1');
 }
}

static void durableRetry(const fs::path& root){
 selectDirectory(root,"outbox");
 assert(readBalanceConsent());
 const std::string run(32,'a');
 const auto batch=[&](int sequence){
  return "{\"run\":\""+run+"\",\"seq\":"+std::to_string(sequence)+",\"outcome\":\"suspend\"}";
 };
 for(int sequence=0;sequence<12;++sequence)retainNativeBalance(batch(sequence));
 const auto queue=balanceOutbox(balanceConsentFile());
 assert(balanceBatchName(batch(11))==run+"-11.json");
 assert(balanceOutboxFiles(queue).size()==8);
 balance::consent=true;
 restoreNativeBalance();
 assert(balance::retainBatch&&balance::pending.size()==7&&!balance::current.empty());
 const auto saved=queue/balanceBatchName(balance::current);
 transportStatus=503;
 assert(sendBalanceBatch(balance::current));
 balanceRequest.wait();
 assert(pollBalancePost()==503&&fs::exists(saved));
 transportStatus=200;
 assert(sendBalanceBatch(balance::current));
 balanceRequest.wait();
 assert(pollBalancePost()==200&&!fs::exists(saved));
 assert(storeBalanceConsent(false));
 assert(balanceOutboxFiles(queue).empty());
 retainNativeBalance(batch(12));
 assert(balanceOutboxFiles(queue).empty());
 balance::current.clear();balance::pending.clear();balance::consent=false;
}

int main(){
 std::random_device random;
 auto root=fs::temp_directory_path()/("rookfall-native-preferences-"+std::to_string(random())+"-"+std::to_string(random()));
 assert(fs::create_directory(root));
#ifdef ROOK_BENCH
 selectDirectory(root,"benchmark");
 assert(!readBalanceConsent()&&!storeBalanceConsent(true)&&fs::is_empty(directory));
 writeFile(balanceConsentFile(),"1");
 assert(!readBalanceConsent()&&!storeBalanceConsent(false));
 assertMarker('1');
#else
 freshAndLegacy(root);
 unavailableAndInvalid(root);
 concurrentFirstUse(root);
 durableRetry(root);
#endif
 fs::remove_all(root);
 std::cout<<"Native balance preference checks passed.\n";
}
