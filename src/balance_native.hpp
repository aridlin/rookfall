#pragma once
#include <atomic>
static std::filesystem::path balanceConsentFile(){
 auto slot=slotPath();
 return slot.empty()?slot:slot.parent_path()/"balance-consent-v1";
}
static bool balanceFlagAt(const std::filesystem::path& path){
 char flag=0;std::ifstream in(path);return in.get(flag)&&flag=='1';
}
static bool readBalanceConsent(){
#ifdef ROOK_BENCH
 return false;
#else
 return balanceFlagAt(balanceConsentFile());
#endif
}
static bool storeBalanceConsent(bool enabled){
 auto path=balanceConsentFile();
 if(path.empty())return false;
 std::error_code ec;
 if(!enabled){
  std::filesystem::remove(path,ec);
  return !ec;
 }
 std::filesystem::create_directories(path.parent_path(),ec);
 return !ec&&writeSlotAt(path,readSlotAt(path),Bytes{'1'});
}
static void balanceNonce(uint32_t* words){
 std::random_device random;
 for(int i=0;i<4;++i)words[i]=random();
}
static std::future<ServiceReply> balanceRequest;
static std::atomic<unsigned> balanceGeneration{0};
static bool sendBalanceBatch(const std::string& payload){
 auto url=cloudEndpoint();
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
