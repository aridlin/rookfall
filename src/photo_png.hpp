#pragma once
#include <cstdint>
#include <vector>

// The game draws three opaque inks. Pack four pixels per byte and store
// uncompressed DEFLATE blocks, which keeps the native encoder tiny.
namespace photo {
using Buffer=std::vector<unsigned char>;
inline void be32(Buffer& out,uint32_t x){
 for(int s:{24,16,8,0})out.push_back(static_cast<unsigned char>(x>>s));
}
inline void chunk(Buffer& out,const char* name,const Buffer& data){
 be32(out,uint32_t(data.size()));
 size_t start=out.size();
 out.insert(out.end(),name,name+4);out.insert(out.end(),data.begin(),data.end());
 static const auto crcTable=[]{
  std::array<uint32_t,256> t{};
  for(uint32_t i=0;i<t.size();i++){
   uint32_t v=i;for(int bit=0;bit<8;bit++)v=(v>>1)^((v&1)?0xedb88320u:0);
   t[i]=v;
  }
  return t;
 }();
 uint32_t crc=0xffffffff;
 for(size_t i=start;i<out.size();i++)crc=crcTable[(crc^out[i])&255]^(crc>>8);
 be32(out,~crc);
}
inline Buffer framebuffer(int w,int h,unsigned accent){
 if(w<=0||h<=0)return {};
 const size_t stride=1+(size_t(w)+3)/4;
 if(size_t(h)>0x7fffffffu/stride)return {};
 Buffer rows(stride*h,0);
 // Read in strips so a large desktop screenshot never needs another full RGBA framebuffer.
 const int strip=std::min(h,64);
 Buffer pixels(size_t(w)*strip*4);
 for(int base=0;base<h;base+=strip){
  int lines=std::min(strip,h-base);
  glReadPixels(0,base,w,lines,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  if(glGetError()!=GL_NO_ERROR)return {};
  for(int y=0;y<lines;y++){
   auto* out=rows.data()+size_t(h-1-base-y)*stride+1;
   auto* in=pixels.data()+size_t(y)*w*4;
   for(int x=0;x<w;x++,in+=4){
    unsigned ink=(in[0]==in[1]&&in[1]==in[2])?unsigned(in[0]>=128):2u;
    out[x/4]|=static_cast<unsigned char>(ink<<(6-2*(x%4)));
   }
  }
 }
 Buffer out={137,80,78,71,13,10,26,10},ihdr;
 be32(ihdr,w);be32(ihdr,h);ihdr.insert(ihdr.end(),{2,3,0,0,0});chunk(out,"IHDR",ihdr);
 chunk(out,"PLTE",{0,0,0,255,255,255,(unsigned char)(accent>>16),(unsigned char)(accent>>8),(unsigned char)accent});
 Buffer z={0x78,0x01};z.reserve(rows.size()+6+5*(rows.size()/65535+1));
 uint32_t a=1,b=0;
 for(size_t i=0;i<rows.size();){
  unsigned n=unsigned(std::min<size_t>(65535,rows.size()-i));
  z.push_back(i+n==rows.size());z.push_back(n&255);z.push_back(n>>8);
  z.push_back((~n)&255);z.push_back(((~n)>>8)&255);
  z.insert(z.end(),rows.data()+i,rows.data()+i+n);
  for(unsigned j=0;j<n;j++){a=(a+rows[i+j])%65521;b=(b+a)%65521;}
  i+=n;
 }
 be32(z,(b<<16)|a);chunk(out,"IDAT",z);chunk(out,"IEND",{});return out;
}
}
