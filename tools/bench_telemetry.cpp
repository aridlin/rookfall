// Pin this single-thread CPU probe to one core. No GL, audio, disk or network
// service is invoked in its timed sections.
#include "../ports/telemetry/client_fixture.hpp"
#include <ctime>

static constexpr int steps=18000,pairs=24;
static constexpr float dt=1.f/60;
struct Result {
 double usPerStep;
 int kills,level;
 Bytes checkpoint;
};

static Result combat(unsigned seed,bool share,balance::Floor* sample){
 balance::applyConsent(false); // clear the previous run's private queue
 start(Cards,seed,4);
 while(court.floor<4)advanceFloor();
 // Isolate sustained combat on the same floor. Keep the actual reinforcement,
 // shard, draft and attack systems running throughout the five simulated minutes.
 court.issued=court.quota();
 g.levels[Cards]=3;ranks[ArcLance]=2;ranks[RivetGun]=1;
 balance::applyConsent(share);balance::startRun(false);
 const auto began=std::clock();
 for(int i=0;i<steps;++i){
  const float t=i*dt;
  const vec2 destination(1.8f*std::cos(.64f*t),1.8f*std::sin(.64f*t));
  const vec2 offset=destination-vec2(g.x,g.z);
  const vec2 intent=offset/std::max(.05f,glm::length(offset));
  g.inv=1;
  balance::pump();balance::observedStep(dt);
  tick(dt,intent.x,intent.y);
  if(g.mode==2){
   balance::transition(Screen::Upgrade);
   const int slot=int(std::find_if(offers,offers+3,[](int id){return id>=0;})-offers);
   assert(slot<3);
   int chosen=offers[slot];pick(slot);
   balance::decision(0,chosen);balance::transition(Screen::Play);
  }
  assert(g.mode==1);
 }
 const double micros=1e6*double(std::clock()-began)/CLOCKS_PER_SEC;
 if(share&&sample)*sample=balance::floor;
 return {micros/steps,int(g.kills),int(g.level),captureRun()};
}

static void encoding(const char* label,const balance::Floor& sample){
 constexpr int repetitions=256;
 // Copy the fixture outside the measurement. Each real submit consumes one
 // instance, computes context, encodes JSON and evicts from its bounded queue.
 std::vector<balance::Floor> copies(repetitions,sample);
 const auto began=std::clock();
 for(auto& batch:copies){
  balance::floor=std::move(batch);balance::submit("partial");
 }
 const double us=1e6*double(std::clock()-began)/CLOCKS_PER_SEC/repetitions;
 printf("encode,%s,%zu,%zu,%zu,%.3f\n",label,sample.levels.size(),sample.hands.size(),balance::pending.back().size(),us);
}

int main(){
 constexpr unsigned seeds[]={19,74,707};
 combat(19,false,nullptr);combat(19,true,nullptr);
 balance::Floor observed;
 puts("pair,seed,first,steps,kills,level,off_cpu_us_per_step,on_cpu_us_per_step");
 for(int pair=0;pair<pairs;++pair){
  const auto seed=seeds[pair%3];
  const bool onFirst=pair%2!=0;
  auto first=combat(seed,onFirst,&observed);
  auto second=combat(seed,!onFirst,&observed);
  assert(first.checkpoint==second.checkpoint);
  const auto& off=onFirst?second:first;
  const auto& on=onFirst?first:second;
  printf("%d,%u,%s,%d,%d,%d,%.5f,%.5f\n",pair+1,seed,onFirst?"on":"off",steps,on.kills,on.level,off.usPerStep,on.usPerStep);
 }
 balance::applyConsent(true);balance::startRun(false);
 assert(!observed.hands.empty()&&!observed.levels.empty());
 puts("encode,workload,levels,hands,last_batch_bytes,cpu_us_per_batch");
 for(int i=0;i<7;++i)encoding("observed",observed);
 auto full=observed;
 full.hands.resize(64,observed.hands.front());full.levels.resize(64,observed.levels.front());
 for(int i=0;i<7;++i)encoding("synthetic-capacity",full);
 assert(posts==0); // Encoding-only probes never submit their synthetic data.
}
