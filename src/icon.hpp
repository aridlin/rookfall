static void setWindowIcon(SDL_Window* win){
 auto icon=SDL_CreateRGBSurfaceWithFormat(0,64,64,32,SDL_PIXELFORMAT_RGBA32);if(!icon)return;
 auto px=(Uint32*)icon->pixels;
 for(int y=0;y<64;y++)for(int x=0;x<64;x++){
  bool crown=(x>=12&&x<52&&y>=11&&y<26)&&!(y<19&&((x>=21&&x<28)||(x>=36&&x<43)));
  float edge=y<32?12+(y-26)*1.3f:20-(y-32)*.2f;
  bool base=(y>=26&&y<47&&x>=edge&&x<64-edge)||(y>=49&&y<55&&x>=12&&x<52);
  bool band=y>=29&&y<34&&x>=18&&x<46;
  int v=crown||base?255:19;
  px[y*icon->pitch/4+x]=SDL_MapRGBA(icon->format,band?193:v,band?62:v,band?80:v,255);
 }
 SDL_SetWindowIcon(win,icon);SDL_FreeSurface(icon);
}
