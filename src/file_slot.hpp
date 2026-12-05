#pragma once
#include <fstream>
#include <filesystem>
static std::filesystem::path slotPath();
static Bytes readSlot(){
 std::ifstream in(slotPath(),std::ios::binary|std::ios::ate);if(!in)return {};
 auto n=in.tellg();if(n<=0||n>std::streamoff(saveLimit))return {};
 Bytes b(static_cast<size_t>(n));in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),n))return {};
 return b;
}
static bool writeSlot(const Bytes& data){
#ifdef ROOK_BENCH
 return true;
#else
 auto path=slotPath();if(path.empty())return false;
 auto temp=path;temp+=".tmp";
 std::ofstream out(temp,std::ios::binary|std::ios::trunc);if(!out)return false;
 if(!data.empty())out.write(reinterpret_cast<const char*>(data.data()),data.size());
 out.close();if(!out)return false;
#ifdef _WIN32
 return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
 std::error_code err;std::filesystem::rename(temp,path,err);return !err;
#endif
#endif
}
