// Orthographic view atlas. Coordinates follow the profile.svg construction drawing.
struct Section {float r,h;};
static Mesh pieceMesh(int type){
    Mesh m;
    std::vector<Section> profile={{0,0},{25,0},{26,3},{25,7},{21,8},{21,11},{17,13}};
    for(int j=1;j<=16;j++){float t=j/16.f,u=1-t;
        profile.push_back({17*u*u+14*u*t+8*t*t,13*u*u+60*u*t+47*t*t});}
    for(Section s: {Section{13,48},{14,51},{10,54}})profile.push_back(s);
    if(type==3){profile.resize(7);profile.push_back({16,16});profile.push_back({0,16});}
    else if(type==2){for(Section s:{Section{18,56},{18,65},{0,65}})profile.push_back(s);}
    else if(type==1){for(Section s:{Section{6,55},{11,61},{12,66},{10,72},{3,81},{0,84}})profile.push_back(s);}
    else for(int j=0;j<=20;j++){float a=-1.05f+(Pi/2+1.05f)*j/20;profile.push_back({12*cosf(a),65+12*sinf(a)});}
    for(size_t j=1;j<profile.size();j++)for(int k=0;k<48;k++){
        auto point=[](Section s,float a){return vec3(s.r*cosf(a),s.h,s.r*sinf(a));};
        float a=k*2*Pi/48,b=(k+1)*2*Pi/48;
        quad(m,point(profile[j-1],a),point(profile[j-1],b),point(profile[j],b),point(profile[j],a),1);
    }
    if(type==2)for(int j=0;j<6;j++){
        mat4 rot=glm::rotate(mat4(1),j*Pi/3,{0,1,0});
        box(m,{0,68.5,14},{9,7,6},1,0,rot);
    }
    if(type==3){
        // Extrude the neck, muzzle and ears in profile. A triangle fan from
        // inside the neck closes each face, preserving the horse silhouette.
        const vec2 outline[]={{-16,15},{16,15},{12,31},{7,43},{11,51},{21,48},
         {25,53},{21,61},{11,68},{10,80},{5,74},{0,78},{-2,70},{-11,64},{-17,52},{-20,34}};
        for(int i=0;i<16;i++){
         vec2 a=outline[i],b=outline[(i+1)%16];
         auto v=[](vec2 q,float x){return vec3(x,q.y,q.x);};
         quad(m,v(a,-6),v(b,-6),v(b,6),v(a,6),1);
         for(float x:{-6.f,6.f})tri(m,v({-2,51},x),v(a,x),v(b,x),1);
        }
    }
    return m;
}
static constexpr int tileSize=112,views=16,tiers=4;
static std::vector<unsigned char> generateChessAtlas(){
    int width=tileSize*views,height=tileSize*tiers*4;
    // Red stores the tone, with reserved values for transparency and accent. Green stores signed sprite
    // depth mapped to a byte. A zero byte denotes empty coverage.
    std::vector<unsigned char> result(width*height*2);
    std::vector<float> depth(tileSize*tileSize);
    std::vector<unsigned char> tone(tileSize*tileSize);
    for(int type=0;type<4;type++){
      Mesh mesh=pieceMesh(type);
      for(int tier=0;tier<tiers;tier++)for(int view=0;view<views;view++){
        float az=view*2*Pi/views,el=glm::radians(tier==3?74.f:10.f+20*tier);
        vec3 right(cosf(az),0,-sinf(az)),front(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el)),up=glm::cross(front,right);
        std::fill(depth.begin(),depth.end(),-1000);
        for(size_t i=0;i<mesh.size();i+=3){
          vec3 a=mesh[i].p,b=mesh[i+1].p,c=mesh[i+2].p;
          auto project=[&](vec3 p){return vec2(56+glm::dot(p,right),83-glm::dot(p,up));};
          vec2 A=project(a),B=project(b),C=project(c);
          auto cross=[](vec2 p,vec2 q){return p.x*q.y-p.y*q.x;};
          float area=cross(B-A,C-A);if(std::abs(area)<.0001f)continue;
          for(int y=std::max(0,(int)floor(std::min({A.y,B.y,C.y})));y<=std::min(tileSize-1,(int)ceil(std::max({A.y,B.y,C.y})));y++)
          for(int x=std::max(0,(int)floor(std::min({A.x,B.x,C.x})));x<=std::min(tileSize-1,(int)ceil(std::max({A.x,B.x,C.x})));x++){
            vec2 q=vec2(x+.5f,y+.5f)-A;float v=cross(q,C-A)/area,w=cross(B-A,q)/area;
            if(v<0||w<0||v+w>1)continue;
            vec3 p=a+v*(b-a)+w*(c-a);int id=y*tileSize+x;float z=dot(p,front);
            if(z<depth[id])continue;
            depth[id]=z;
            unsigned char ink=dot(p,right)<-9?178:255;
            if((p.y>7&&p.y<9)||(p.y>48&&p.y<50))ink=63;
            if(type==1 && p.y>62 && p.z>1 && std::abs(p.x-(p.y-66)*.46f)<1.5f)ink=1;
            if(type==3 && p.y>61 && p.y<65 && p.z>7 && p.z<12)ink=1;
            bool accent=type==2 && p.y>55&&p.y<61;
            tone[id]=accent?254:ink;
          }
        }
        for(int y=1;y<tileSize-1;y++)for(int x=1;x<tileSize-1;x++){
          int id=y*tileSize+x;if(depth[id]<-900)continue;
          bool line=false;for(int off:{-1,1,-tileSize,tileSize})if(depth[id]-depth[id+off]>4)line=true;
          int dest=2*((tileSize*(type*tiers+tier)+y)*width+tileSize*view+x);
          result[dest]=line?1:tone[id];
          result[dest+1]=static_cast<unsigned char>(glm::clamp((depth[id]+32.f)*255.f/128.f,0.f,255.f));
        }
      }
    }
    return result;
}
