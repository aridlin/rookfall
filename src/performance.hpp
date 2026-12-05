#pragma once
struct FrameCost{float interval,update,submit;int calls,triangles;float present=0;};
struct Performance {
 static constexpr int capacity=240;
 std::array<FrameCost,capacity> data{};
 bool enabled=false;int count=0,next=0,calls=0,triangles=0;
 float average=0,p95=0,p99=0,worst=0,refresh=0;
 void add(FrameCost sample){
  if(sample.interval<=0)return;
  data[next]=sample;next=(next+1)%capacity;count=std::min(count+1,capacity);
  refresh-=sample.interval;if(refresh>0&&count>1)return;
  refresh=250;std::array<float,capacity> sorted{};float sum=0;
  for(int j=0;j<count;j++){sum+=data[j].interval;sorted[j]=data[j].interval;}
  std::sort(sorted.begin(),sorted.begin()+count);
  average=sum/count;p95=sorted[(count*95+99)/100-1];p99=sorted[(count*99+99)/100-1];worst=sorted[count-1];
 }
};
static Performance perf;
