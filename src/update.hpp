#pragma once
#include "update_key.hpp"
#include <sstream>
#include <thread>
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
static constexpr char mirror[]="https://github.com/aridlin/rookfall/releases/";
static constexpr char manifestName[]="update-v1.bin";
static constexpr size_t signatureSize=384;
static constexpr size_t assetLimit=32*1024*1024;
#ifdef _WIN32
static constexpr char legacyPrefix[]=".rookfall-update-";
#endif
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
 const bool github=url.rfind(mirror,0)==0;
 const std::string prefix=github?mirror:host;
 if(url.compare(0,prefix.size(),prefix)!=0)return false;
 std::wstring requestPath=github?L"/aridlin/rookfall/releases/":L"/rookfall/";
 requestPath.append(url.begin()+prefix.size(),url.end());
 InternetHandle session{WinHttpOpen(L"Rookfall",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
 if(!session.value)return false;
 WinHttpSetTimeouts(session.value,5000,5000,8000,8000);
 InternetHandle connection{WinHttpConnect(session.value,github?L"github.com":L"aridlin.pl",INTERNET_DEFAULT_HTTPS_PORT,0)};
 if(!connection.value)return false;
 InternetHandle request{WinHttpOpenRequest(connection.value,L"GET",requestPath.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
 if(!request.value)return false;
 DWORD redirects=github?WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP:WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
 if(!WinHttpSetOption(request.value,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof redirects))return false;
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
 std::vector<std::string> args={"/usr/bin/curl","-q","--fail","--silent","--proto","=https","--connect-timeout","5",
   "--max-time",limit==4096?"12":"60","--max-filesize",std::to_string(limit),"--header","Cache-Control: no-cache","--output",path.string()};
 if(url.rfind(mirror,0)==0)args.insert(args.end(),{"--location","--max-redirs","4","--proto-redir","=https"});
 else if(url.rfind(host,0)!=0)return false;
 args.push_back(url);
 return run(args);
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
 explicit Lock(const fs::path& path,int attempts=1){
  for(int attempt=0;attempt<attempts;++attempt){
   handle=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(handle!=INVALID_HANDLE_VALUE||GetLastError()!=ERROR_SHARING_VIOLATION)return;
   if(attempt+1<attempts)Sleep(100);
  }
 }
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
static fs::path directory(const fs::path& target){
 char* data=SDL_GetPrefPath("aridlin","rookfall");
 if(!data)return {};
 const auto root=fs::u8path(data)/"updates";
 SDL_free(data);
 // Keep independent copies of the game from sharing a download or a lock.
 uint64_t id=14695981039346656037ull;
 for(unsigned char byte:target.u8string())id=(id^byte)*1099511628211ull;
 return root/std::to_string(id);
}
static void receipt(const fs::path& folder,const std::string& version){
 const auto temporary=folder/"notice.tmp",notice=folder/"notice";
 if(!store(temporary,version))return;
#ifdef _WIN32
 MoveFileExW(temporary.c_str(),notice.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
#else
 std::error_code error;
 fs::rename(temporary,notice,error);
#endif
}
static std::string statusNotice(const fs::path& folder){
 if(folder.empty())return {};
 const auto version=load(folder/"notice",16);
 const auto available=versionNumber(version);
 if(available==std::array<int,3>{})return {};
 const auto current=versionNumber(ROOKFALL_VERSION);
 if(available>current)return "UPDATE "+version+" READY / REOPEN THE GAME";
 if(available==current){
  std::error_code error;
  fs::remove(folder/"notice",error);
  return "UPDATED TO "+version;
 }
 return {};
}
static bool privateDirectory(const fs::path& path){
#ifdef _WIN32
 fs::create_directory(path);
 const DWORD attributes=GetFileAttributesW(path.c_str());
 return attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY)&&
        !(attributes&FILE_ATTRIBUTE_REPARSE_POINT);
#else
 if(mkdir(path.c_str(),0700)!=0&&errno!=EEXIST)return false;
 struct stat info{};
 return lstat(path.c_str(),&info)==0&&S_ISDIR(info.st_mode)&&
        info.st_uid==geteuid()&&!(info.st_mode&077);
#endif
}
static Release metadata(const fs::path& folder,const std::string& envelope){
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
 std::error_code error;
 return release.size&&fs::file_size(path,error)==release.size&&!error&&fileHash(path,folder)==release.hash;
}
// A stale but valid response must not hide a newer release on the other host.
// Keep the original signed envelope for the Windows handoff. A failed transfer
// is never allowed to change which size or digest the other download must match.
enum class UpdateResult { Unavailable, Current, Ready };
template<class Fetch>
static UpdateResult download(const fs::path& folder,const fs::path& staged,const std::string& installed,
                             Release& release,Fetch get){
 const auto candidate=folder/"candidate.bin";
 std::error_code error;
 std::string selected;
 bool fromMirror=false;
 release={};
 for(bool github:{false,true}){
  const auto url=(github?std::string(mirror)+"latest/download/":std::string(host))+manifestName;
  fs::remove(candidate,error);
  if(error||!get(url,candidate,4096))continue;
  auto bytes=load(candidate,4096);
  auto info=metadata(folder,bytes);
  if(!info.size||versionNumber(info.version)<=versionNumber(release.version))continue;
  selected=std::move(bytes);release=std::move(info);fromMirror=github;
 }
 fs::remove(candidate,error);
 if(!release.size)return UpdateResult::Unavailable;
 if(versionNumber(release.version)<=versionNumber(installed))return UpdateResult::Current;
 for(bool github:{fromMirror,!fromMirror}){
  const auto url=(github?std::string(mirror)+"download/v"+release.version:std::string(host)+release.revision)+"/"+assetName;
  fs::remove(staged,error);
  if(error||!get(url,staged,release.size)||!matches(staged,folder,release))continue;
  if(store(folder/manifestName,selected))return UpdateResult::Ready;
  break;
 }
 fs::remove(staged,error);
 return UpdateResult::Unavailable;
}
static bool replaceExecutable(const fs::path& prepared,const fs::path& target){
 // A rename across volumes is not atomic. Only in that case, create a
 // temporary file on the destination volume for the final atomic swap.
#ifdef _WIN32
 auto move=[&](const fs::path& source){
  for(int attempt=0;attempt<24;++attempt){
   if(MoveFileExW(source.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
    return DWORD(ERROR_SUCCESS);
   const DWORD error=GetLastError();
   if(error!=ERROR_SHARING_VIOLATION&&error!=ERROR_ACCESS_DENIED&&error!=ERROR_LOCK_VIOLATION)
    return error;
   if(attempt==23)return error;
   Sleep(250);
  }
  return DWORD(ERROR_GEN_FAILURE);
 };
 const DWORD result=move(prepared);
 if(result!=ERROR_NOT_SAME_DEVICE)return result==ERROR_SUCCESS;
 auto temp=target.parent_path()/(L".rookfall-replace-"+std::to_wstring(GetCurrentProcessId())+L".tmp");
 if(!CopyFileW(prepared.c_str(),temp.c_str(),TRUE))return false;
 const bool installed=move(temp)==ERROR_SUCCESS;
 if(!installed)DeleteFileW(temp.c_str());
 return installed;
#else
 std::error_code error;
 fs::rename(prepared,target,error);
 if(error!=std::errc::cross_device_link)return !error;
 auto pattern=(target.parent_path()/".rookfall-replace-XXXXXX").string();
 int output=mkstemp(pattern.data());
 if(output<0)return false;
 const auto temp=fs::path(pattern);
 int input=open(prepared.c_str(),O_RDONLY|O_NOFOLLOW);
 struct stat mode{};
 bool copied=input>=0&&fstat(input,&mode)==0;
 char buffer[32768];
 while(copied){
  ssize_t count=read(input,buffer,sizeof buffer);
  if(count<0&&errno==EINTR)continue;
  if(count<=0){copied=count==0;break;}
  ssize_t offset=0;
  while(offset<count){
   ssize_t length=write(output,buffer+offset,count-offset);
   if(length<0&&errno==EINTR)continue;
   if(length<=0){copied=false;break;}
   offset+=length;
  }
 }
 if(input>=0)close(input);
 if(copied)copied=fchmod(output,mode.st_mode&0777)==0&&fsync(output)==0;
 if(close(output)!=0)copied=false;
 if(copied)fs::rename(temp,target,error);
 if(!copied||error){std::error_code ignored;fs::remove(temp,ignored);return false;}
 return true;
#endif
}
static int check(const fs::path& target,unsigned long parent){
 auto folder=directory(target);
 if(folder.empty()||!privateDirectory(folder.parent_path())||!privateDirectory(folder))return 1;
 Lock lock(folder/"lock");if(!lock)return 0;
#ifdef _WIN32
 auto staged=folder/"payload.exe";
 auto installer=folder/"installer.exe";
#else
 auto staged=folder/"payload-app";
#endif
 std::error_code ignored;
#ifdef _WIN32
 // A pending installer owns its loaded image until the original game exits.
 fs::remove(installer,ignored);
 if(ignored)return 0;
#endif
 fs::remove(staged,ignored);
 if(ignored)return 0;
 Release release;
 auto result=download(folder,staged,ROOKFALL_VERSION,release,fetch);
 if(result==UpdateResult::Unavailable){
  // The helper runs outside the game loop. Allow Wi-Fi to come up after login.
  std::this_thread::sleep_for(std::chrono::seconds(15));
  result=download(folder,staged,ROOKFALL_VERSION,release,fetch);
 }
 if(result==UpdateResult::Current)return 0;
 if(result!=UpdateResult::Ready)return 1;
#ifdef _WIN32
 if(!store(folder/"target",target.u8string())||!CopyFileW(target.c_str(),installer.c_str(),TRUE))return 1;
 if(!start(installer,L"--rookfall-install-cached",parent))return 1;
 receipt(folder,release.version);
 return 0;
#else
 fs::permissions(staged,fs::status(target).permissions()&fs::perms::all);
 const bool installed=replaceExecutable(staged,target);
 if(installed)receipt(folder,release.version);
 fs::remove(staged,ignored);
 return installed?0:1;
#endif
}
#ifdef _WIN32
static bool waitForGame(DWORD parent){
 HANDLE game=OpenProcess(SYNCHRONIZE,FALSE,parent);
 if(!game)return GetLastError()==ERROR_INVALID_PARAMETER;
 const DWORD result=WaitForSingleObject(game,INFINITE);
 CloseHandle(game);
 return result==WAIT_OBJECT_0;
}
static int applyWindowsUpdate(const fs::path& staged,const fs::path& target,const fs::path& folder){
 auto next=folder/L"install.exe";
 if(!CopyFileW(staged.c_str(),next.c_str(),FALSE))return 1;
 const bool installed=replaceExecutable(next,target);
 DeleteFileW(next.c_str());
 return installed?0:1;
}
static int installCached(const fs::path& installer,DWORD parent){
 if(installer.filename()!=L"installer.exe")return 1;
 const auto folder=installer.parent_path();
 const auto target=fs::u8path(load(folder/"target",32768*4));
 if(!target.is_absolute()||folder!=directory(target)||!waitForGame(parent))return 1;
 Lock lock(folder/"lock",24);if(!lock)return 1;
 const auto original=fileHash(installer,folder);
 const auto staged=folder/L"payload.exe";
 const auto release=metadata(folder,load(folder/manifestName,4096));
 if(original.empty()||original!=fileHash(target,folder)||
    versionNumber(release.version)<=versionNumber(ROOKFALL_VERSION)||!matches(staged,folder,release))return 1;
 const int result=applyWindowsUpdate(staged,target,folder);
 if(result!=0){std::error_code error;fs::remove(folder/"notice",error);}
 DeleteFileW(staged.c_str());
 return result;
}
static int installLegacy(const fs::path& staged,DWORD parent){
 // A pre-AppData Windows build launches the new binary from its old folder
 // when upgrading. Accept that handoff so those builds can migrate.
 const auto legacy=staged.parent_path();
 const auto name=legacy.filename().wstring();
 const auto prefix=fs::path(legacyPrefix).wstring();
 if(staged.filename()!=L"payload.exe"||name.compare(0,prefix.size(),prefix)!=0||name.size()==prefix.size())return 1;
 const auto target=legacy.parent_path()/fs::path(name.substr(prefix.size()));
 const auto folder=directory(target);
 if(folder.empty()||!privateDirectory(folder.parent_path())||!privateDirectory(folder)||!waitForGame(parent))return 1;
 Lock oldLock(legacy/"lock",24);if(!oldLock)return 1;
 Lock lock(folder/"lock");if(!lock)return 1;
 const auto release=metadata(legacy,load(legacy/manifestName,4096));
 if(release.version!=ROOKFALL_VERSION||!matches(staged,folder,release))return 1;
 const int result=applyWindowsUpdate(staged,target,folder);
 if(result==0)receipt(folder,release.version);
 return result;
}
#endif
static int handle(int argc,char** argv){
 try{
  if(argc==3&&std::strcmp(argv[1],"--rookfall-update")==0)return check(executable(),std::stoul(argv[2]));
#ifdef _WIN32
  if(argc==3&&std::strcmp(argv[1],"--rookfall-install")==0)return installLegacy(executable(),std::stoul(argv[2]));
  if(argc==3&&std::strcmp(argv[1],"--rookfall-install-cached")==0)return installCached(executable(),std::stoul(argv[2]));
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
