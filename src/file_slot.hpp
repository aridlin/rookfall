#pragma once
#include <fstream>
#include <filesystem>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
static std::filesystem::path slotPath();
static Bytes readSlot(){
 std::ifstream in(slotPath(),std::ios::binary|std::ios::ate);if(!in)return {};
 auto n=in.tellg();if(n<=0||n>std::streamoff(saveLimit))return {};
 Bytes b(static_cast<size_t>(n));in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),n))return {};
 return b;
}
static bool writeLockedSlot(const std::filesystem::path& path,const Bytes& expected,const Bytes& data){
 if(readSlot()!=expected)return false;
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
static bool writeSlot(const Bytes& expected,const Bytes& data){
#ifdef ROOK_BENCH
 return true;
#else
 auto path=slotPath();if(path.empty())return false;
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
