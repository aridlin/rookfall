#pragma once
#include "update_key.hpp"
#include <sstream>
#ifdef _WIN32
#include <bcrypt.h>
#include <winhttp.h>
#include <shellapi.h>
#else
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace buildUpdate {
namespace fs=std::filesystem;
static constexpr char host[]="https://aridlin.pl/rookfall/";
static constexpr char manifestName[]="update-v1.bin";
static constexpr size_t signatureSize=384;
static constexpr size_t assetLimit=32*1024*1024;
static constexpr char workPrefix[]=".rookfall-update-";
#ifdef _WIN32
static constexpr char assetName[]="Rookfall-Windows-x64.exe";
#else
static constexpr char assetName[]="Rookfall-Linux-x64";
#endif
struct Release {
 std::string version,revision,hash;
 size_t size=0;
};
static bool hex(const std::string& value,size_t size){
 return value.size()==size&&value.find_first_not_of("0123456789abcdef")==std::string::npos;
}
static std::array<int,3> versionNumber(const std::string& value){
 std::array<int,3> parts{};
 std::istringstream in(value);char dot1=0,dot2=0,trailing=0;
 if(value.size()>14||value.find_first_not_of("0123456789.")!=std::string::npos||
    !(in>>parts[0]>>dot1>>parts[1]>>dot2>>parts[2])||dot1!='.'||dot2!='.'||(in>>trailing))return {};
 return parts;
}
static std::string load(const fs::path& path,size_t limit){
 std::error_code error;
 auto length=fs::file_size(path,error);
 if(error||length>limit)return {};
 std::ifstream in(path,std::ios::binary);
 std::string bytes(size_t(length),'\0');
 return in.read(bytes.data(),bytes.size())?bytes:std::string{};
}
static bool store(const fs::path& path,const std::string& bytes){
 std::ofstream out(path,std::ios::binary|std::ios::trunc);
 out.write(bytes.data(),bytes.size());out.close();return bool(out);
}
static std::string encodeHash(const unsigned char* bytes){
 static constexpr char alphabet[]="0123456789abcdef";
 std::string result;
 for(int i=0;i<32;i++){result.push_back(alphabet[bytes[i]>>4]);result.push_back(alphabet[bytes[i]&15]);}
 return result;
}
#ifdef _WIN32
struct InternetHandle {
 HINTERNET value=nullptr;
 ~InternetHandle(){if(value)WinHttpCloseHandle(value);}
};
static bool fetch(const std::string& url,const fs::path& path,size_t limit){
 const std::string prefix=host;
 if(url.compare(0,prefix.size(),prefix)!=0)return false;
 std::wstring requestPath=L"/rookfall/";
 requestPath.append(url.begin()+prefix.size(),url.end());
 InternetHandle session{WinHttpOpen(L"Rookfall",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
 if(!session.value)return false;
 WinHttpSetTimeouts(session.value,5000,5000,8000,8000);
 InternetHandle connection{WinHttpConnect(session.value,L"aridlin.pl",INTERNET_DEFAULT_HTTPS_PORT,0)};
 if(!connection.value)return false;
 InternetHandle request{WinHttpOpenRequest(connection.value,L"GET",requestPath.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
 if(!request.value)return false;
 DWORD redirects=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
 WinHttpSetOption(request.value,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof redirects);
 if(!WinHttpSendRequest(request.value,L"Cache-Control: no-cache\r\n",-1L,WINHTTP_NO_REQUEST_DATA,0,0,0)||
    !WinHttpReceiveResponse(request.value,nullptr))return false;
 DWORD code=0,size=sizeof code;
 if(!WinHttpQueryHeaders(request.value,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&code,&size,WINHTTP_NO_HEADER_INDEX)||code!=200)return false;
 std::ofstream out(path,std::ios::binary|std::ios::trunc);
 char bytes[32768];size_t total=0;DWORD received=0;
 auto until=std::chrono::steady_clock::now()+std::chrono::seconds(60);
 do{
  if(std::chrono::steady_clock::now()>until||!WinHttpReadData(request.value,bytes,sizeof bytes,&received))return false;
  total+=received;if(total>limit||!out.write(bytes,received))return false;
 }while(received);
 out.close();return bool(out);
}
static bool digest(const std::string& bytes,std::array<unsigned char,32>& hash){
 BCRYPT_ALG_HANDLE algorithm=nullptr;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
 bool ok=BCryptHash(algorithm,nullptr,0,reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())),ULONG(bytes.size()),hash.data(),hash.size())>=0;
 BCryptCloseAlgorithmProvider(algorithm,0);return ok;
}
static bool verify(const std::string& content,const std::string& signature,const fs::path&){
 std::array<unsigned char,32> hash{};
 if(signature.size()!=signatureSize||!digest(content,hash))return false;
 constexpr BCRYPT_RSAKEY_BLOB header{BCRYPT_RSAPUBLIC_MAGIC,3072,3,signatureSize,0,0};
 std::array<unsigned char,sizeof(header)+3+signatureSize> blob{};
 std::memcpy(blob.data(),&header,sizeof header);blob[sizeof header]=1;blob[sizeof header+2]=1;
 auto nibble=[](char c){return c>='A'?c-'A'+10:c-'0';};
 for(size_t i=0;i<signatureSize;i++)blob[sizeof header+3+i]=(nibble(updateModulus[2*i])<<4)|nibble(updateModulus[2*i+1]);
 BCRYPT_ALG_HANDLE algorithm=nullptr;BCRYPT_KEY_HANDLE key=nullptr;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_RSA_ALGORITHM,nullptr,0)<0)return false;
 BCRYPT_PKCS1_PADDING_INFO padding{BCRYPT_SHA256_ALGORITHM};
 bool ok=BCryptImportKeyPair(algorithm,nullptr,BCRYPT_RSAPUBLIC_BLOB,&key,blob.data(),blob.size(),0)>=0&&
  BCryptVerifySignature(key,&padding,hash.data(),hash.size(),reinterpret_cast<PUCHAR>(const_cast<char*>(signature.data())),ULONG(signature.size()),BCRYPT_PAD_PKCS1)>=0;
 if(key)BCryptDestroyKey(key);
 BCryptCloseAlgorithmProvider(algorithm,0);return ok;
}
static std::string fileHash(const fs::path& path,const fs::path&){
 std::array<unsigned char,32> hash{};
 auto bytes=load(path,assetLimit);return !bytes.empty()&&digest(bytes,hash)?encodeHash(hash.data()):"";
}
static fs::path executable(){
 std::wstring path(32768,L'\0');DWORD size=GetModuleFileNameW(nullptr,path.data(),path.size());
 if(!size||size==path.size())return {};
 path.resize(size);return path;
}
static bool start(const fs::path& path,const wchar_t* mode,DWORD parent){
 std::wstring command=L"\""+path.wstring()+L"\" "+mode+L" "+std::to_wstring(parent);
 STARTUPINFOW init{};init.cb=sizeof init;PROCESS_INFORMATION process{};
 if(!CreateProcessW(path.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,path.parent_path().c_str(),&init,&process))return false;
 CloseHandle(process.hThread);CloseHandle(process.hProcess);return true;
}
#else
static bool run(const std::vector<std::string>& arguments){
 std::vector<char*> argv;
 for(const auto& arg:arguments)argv.push_back(const_cast<char*>(arg.c_str()));
 argv.push_back(nullptr);
 posix_spawn_file_actions_t actions;
 if(posix_spawn_file_actions_init(&actions)!=0)return false;
 posix_spawn_file_actions_addopen(&actions,STDOUT_FILENO,"/dev/null",O_WRONLY,0);
 posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,"/dev/null",O_WRONLY,0);
 pid_t pid;
 int launched=posix_spawn(&pid,argv[0],&actions,nullptr,argv.data(),environ);
 posix_spawn_file_actions_destroy(&actions);
 if(launched!=0)return false;
 int status=0;pid_t done;
 do{done=waitpid(pid,&status,0);}while(done<0&&errno==EINTR);
 return done==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0;
}
static bool fetch(const std::string& url,const fs::path& path,size_t limit){
 return run({"/usr/bin/curl","-q","--fail","--silent","--proto","=https","--connect-timeout","5",
             "--max-time","60","--max-filesize",std::to_string(limit),"--header","Cache-Control: no-cache","--output",path.string(),url});
}
static bool verify(const std::string& content,const std::string& signature,const fs::path& folder){
 auto key=folder/"key.pem",payload=folder/"payload",sig=folder/"signature";
 return store(key,updatePublicKey)&&store(payload,content)&&store(sig,signature)&&
  run({"/usr/bin/openssl","dgst","-sha256","-verify",key.string(),"-signature",sig.string(),payload.string()});
}
static std::string fileHash(const fs::path& path,const fs::path& folder){
 auto output=folder/"digest";
 if(!run({"/usr/bin/openssl","dgst","-sha256","-binary","-out",output.string(),path.string()}))return {};
 auto bytes=load(output,32);
 return bytes.size()==32?encodeHash(reinterpret_cast<const unsigned char*>(bytes.data())):"";
}
static fs::path executable(){return fs::read_symlink("/proc/self/exe");}
#endif
struct Lock {
#ifdef _WIN32
 HANDLE handle=INVALID_HANDLE_VALUE;
 explicit Lock(const fs::path& path){handle=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);}
 explicit operator bool()const{return handle!=INVALID_HANDLE_VALUE;}
 ~Lock(){if(*this)CloseHandle(handle);}
#else
 int fd=-1;
 explicit Lock(const fs::path& path){
  fd=open(path.c_str(),O_NOFOLLOW|O_CREAT|O_RDWR,0600);
  if(fd>=0&&flock(fd,LOCK_EX|LOCK_NB)!=0){close(fd);fd=-1;}
 }
 explicit operator bool()const{return fd>=0;}
 ~Lock(){if(*this)close(fd);}
#endif
};
static fs::path directory(const fs::path& target){return target.parent_path()/(fs::path(workPrefix).native()+target.filename().native());}
static Release metadata(const fs::path& folder){
 auto envelope=load(folder/manifestName,4096);
 if(envelope.size()<=signatureSize)return {};
 auto content=envelope.substr(0,envelope.size()-signatureSize);
 if(!verify(content,envelope.substr(content.size()),folder))return {};
 Release release;
 std::istringstream in(content);std::string magic;
 if(!(in>>magic>>release.version>>release.revision)||magic!="ROOKFALL-UPDATE-1"||
    versionNumber(release.version)==std::array<int,3>{}||
    release.revision.size()!=19||release.revision.substr(0,7)!="native-"||!hex(release.revision.substr(7),12))return {};
 std::string name,hash;size_t size;
 while(in>>name>>size>>hash){
  if(name!=assetName)continue;
  if(size==0||size>assetLimit||!hex(hash,64))return {};
  release.size=size;release.hash=hash;return release;
 }
 return {};
}
static bool matches(const fs::path& path,const fs::path& folder,const Release& release){
 return release.size&&fs::file_size(path)==release.size&&fileHash(path,folder)==release.hash;
}
static int check(const fs::path& target,unsigned long parent){
 auto folder=directory(target);
#ifdef _WIN32
 fs::create_directory(folder);
 if(GetFileAttributesW(folder.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return 1;
#else
 if(mkdir(folder.c_str(),0700)!=0&&errno!=EEXIST)return 1;
 struct stat info{};
 if(lstat(folder.c_str(),&info)!=0||info.st_uid!=geteuid()||(info.st_mode&077))return 1;
#endif
 if(!fs::is_directory(folder)||fs::is_symlink(folder))return 1;
 Lock lock(folder/"lock");if(!lock)return 0;
#ifdef _WIN32
 auto staged=folder/"payload.exe";
#else
 auto staged=folder/"payload-app";
#endif
 std::error_code ignored;
 fs::remove(staged,ignored);
 if(ignored)return 0;
 if(!fetch(std::string(host)+manifestName,folder/manifestName,4096))return 1;
 auto release=metadata(folder);
 if(!release.size)return 1;
 if(versionNumber(release.version)<=versionNumber(ROOKFALL_VERSION))return 0;
 if(!fetch(std::string(host)+release.revision+"/"+assetName,staged,release.size)||!matches(staged,folder,release)){fs::remove(staged,ignored);return 1;}
#ifdef _WIN32
 return start(staged,L"--rookfall-install",parent)?0:1;
#else
 fs::permissions(staged,fs::status(target).permissions()&fs::perms::all);
 fs::rename(staged,target);
 return 0;
#endif
}
#ifdef _WIN32
static int install(const fs::path& staged,DWORD parent){
 auto folder=staged.parent_path();
 auto name=folder.filename().wstring();
 std::wstring prefix=L".rookfall-update-";
 if(staged.filename()!=L"payload.exe"||name.compare(0,prefix.size(),prefix)!=0)return 1;
 auto target=folder.parent_path()/name.substr(prefix.size());
 HANDLE game=OpenProcess(SYNCHRONIZE,FALSE,parent);
 if(game){DWORD result=WaitForSingleObject(game,INFINITE);CloseHandle(game);if(result!=WAIT_OBJECT_0)return 1;}
 Lock lock(folder/"lock");if(!lock)return 1;
 auto release=metadata(folder);
 if(release.version!=ROOKFALL_VERSION||!matches(staged,folder,release))return 1;
 auto next=folder/L"install.exe";
 if(!CopyFileW(staged.c_str(),next.c_str(),FALSE))return 1;
 for(int attempt=0;attempt<24;attempt++){
  if(MoveFileExW(next.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 0;
  Sleep(250);
 }
 DeleteFileW(next.c_str());return 1;
}
#endif
static int handle(int argc,char** argv){
 try{
  if(argc==3&&std::strcmp(argv[1],"--rookfall-update")==0)return check(executable(),std::stoul(argv[2]));
#ifdef _WIN32
  if(argc==3&&std::strcmp(argv[1],"--rookfall-install")==0)return install(executable(),std::stoul(argv[2]));
#endif
  if(argc!=1||std::getenv("ROOKFALL_DISABLE_UPDATES"))return -1;
  auto path=executable();if(path.empty())return -1;
#ifdef _WIN32
  start(path,L"--rookfall-update",GetCurrentProcessId());
#else
  std::string binary=path.string(),parent=std::to_string(getpid());
  char mode[]="--rookfall-update";
  char* args[]={binary.data(),mode,parent.data(),nullptr};
  pid_t helper=fork();
  if(helper==0){
   pid_t child;_exit(posix_spawn(&child,binary.c_str(),nullptr,nullptr,args,environ)==0?0:1);
  }
  if(helper>0)while(waitpid(helper,nullptr,0)<0&&errno==EINTR){}
#endif
  return -1;
 }catch(...){return argc==3?1:-1;}
}
}
