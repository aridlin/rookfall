#pragma once
#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>
static std::string photoFilename(){
 static unsigned sequence=0;
 auto now=std::chrono::system_clock::now();std::time_t t=std::chrono::system_clock::to_time_t(now);
 char stamp[24]="photo";
 if(auto* date=std::localtime(&t))std::strftime(stamp,sizeof stamp,"%Y%m%d-%H%M%S",date);
 char name[64];std::snprintf(name,sizeof name,"Rookfall-%s-%04u.png",stamp,++sequence);
 return name;
}
