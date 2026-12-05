#pragma once
static void composeGraph(){
 float w=std::min(161.f,uw-18),x=uw-w-7,y=32,h=34;
 rect(x-1,y-1,w+2,83,black);rect(x,y,w,81,paper);
 char s[120];snprintf(s,sizeof s,"%.0f FPS   P95 %.1f   P99 %.1f MS",1000.f/perf.average,perf.p95,perf.p99);
 label(x+4,y+3,s,.88f,black);
 float left=x+4,top=y+15,plotW=w-28;
 float ceilMs=std::max(40.f,std::ceil(perf.worst/20.f)*20.f);
 auto ordinate=[&](float v){return top+h-h*std::min(1.f,v/ceilMs);};
 for(float budget:{16.67f,33.33f}){
  float py=ordinate(budget);for(float u=0;u<plotW;u+=4)rect(left+u,py,2,.48f,black);
  label(left+plotW+2,py-2,budget<20?"16.7":"33.3",.55f,black);
 }
 auto line=[&](vec2 a,vec2 b,float thick,int ink){
  vec2 d=b-a;float n=glm::length(d);if(n<.001f)return;vec2 side(-d.y/n*thick,d.x/n*thick);
  quad(ui,vec3(a-side,0),vec3(a+side,0),vec3(b+side,0),vec3(b-side,0),1,ink);
 };
 for(int i=1;i<perf.count;i++){
  int index=(perf.next-perf.count+Performance::capacity+i)%Performance::capacity;
  auto &a=perf.data[(index+Performance::capacity-1)%Performance::capacity],&b=perf.data[index];
  float u=left+plotW*(Performance::capacity-perf.count+i)/float(Performance::capacity-1),step=plotW/(Performance::capacity-1);
  line({u-step,ordinate(a.interval)},{u,ordinate(b.interval)},.52f,black);
  line({u-step,ordinate(a.submit+a.update)},{u,ordinate(b.submit+b.update)},.5f,red);
 }
 auto &last=perf.data[(perf.next+Performance::capacity-1)%Performance::capacity];
 label(left,top+h+2,"FRAME",.66f,black);label(left+24,top+h+2,"CPU",.66f,red);
 snprintf(s,sizeof s,"%d FRAMES   PEAK %.1f MS",perf.count,perf.worst);label(left+42,top+h+2,s,.66f,black);
 snprintf(s,sizeof s,"SIM %.2f   DRAW CPU %.2f MS",last.update,last.submit);label(left,y+61,s,.79f,black);
 snprintf(s,sizeof s,"%d X %d   %d DRAWS   %d TRI",fw,fh,last.calls,last.triangles);label(left,y+71,s,.75f,black);
}

// The ring receives every frame. Reuse the printed graph in GPU memory
// between its 15 Hz updates, while the rest of the HUD is free to animate.
static void drawGraph(){
 if(!perf.enabled||!perf.count)return;
 static Mesh graph;
 static float nextRefresh=-1;
 static int width=0,height=0;
 if(graphUploadNeeded||menuTime>=nextRefresh||width!=fw||height!=fh){
  float period=1.f/15.f;
  nextRefresh=menuTime+period;width=fw;height=fh;
  ui.swap(graph);
  ui.clear();composeGraph();
  ui.swap(graph);
  glBindBuffer(GL_ARRAY_BUFFER,buffers[3]);
  glBufferData(GL_ARRAY_BUFFER,graph.size()*sizeof(Vertex),graph.data(),GL_STREAM_DRAW);
  graphUploadNeeded=false;
 }
 glBindVertexArray(vertexArrays[3]);
 perf.calls++;perf.triangles+=int(graph.size()/3);
 glDrawArrays(GL_TRIANGLES,0,graph.size());
}
