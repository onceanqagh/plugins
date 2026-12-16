// ===================== ULTRASYMPL BRICK — application native TrimUI Brick Pro =====================
// MIT. Même moteur que le plugin MPC/Force (ULTRASYMPL.cpp). SDL2 est chargé dynamiquement (dlopen).
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <dlfcn.h>
#include <unistd.h>
#include <atomic>
#include <algorithm>
#include <random>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "font_data.h"

#define SDL_LIST(X) X(SDL_Init) X(SDL_Quit) X(SDL_GetError) X(SDL_CreateWindow) X(SDL_DestroyWindow) \
 X(SDL_CreateRenderer) X(SDL_CreateTexture) X(SDL_UpdateTexture) X(SDL_RenderCopy) X(SDL_RenderPresent) X(SDL_RenderClear) \
 X(SDL_PollEvent) X(SDL_OpenAudioDevice) X(SDL_PauseAudioDevice) X(SDL_CloseAudioDevice) X(SDL_NumJoysticks) \
 X(SDL_JoystickOpen) X(SDL_JoystickNameForIndex) X(SDL_JoystickNumButtons) X(SDL_JoystickNumAxes) X(SDL_JoystickNumHats) \
 X(SDL_JoystickGetButton) X(SDL_JoystickGetAxis) X(SDL_JoystickGetHat) X(SDL_JoystickUpdate) X(SDL_GetKeyboardState) \
 X(SDL_GetTicks) X(SDL_Delay) X(SDL_ShowCursor) X(SDL_SetHint)
#define X(n) static decltype(&::n) fp_##n=nullptr;
SDL_LIST(X)
#undef X
static bool loadSDL(){
  const char* names[]={getenv("ULTRA_SDL"),"libSDL2-2.0.so.0","libSDL2.so","/usr/trimui/lib/libSDL2-2.0.so.0",nullptr};
  void* h=nullptr;for(int i=0;i<4&&!h;i++)if(names[i])h=dlopen(names[i],RTLD_NOW|RTLD_GLOBAL);
  if(!h){fprintf(stderr,"SDL2 introuvable: %s\n",dlerror());return false;}
#define X(n) fp_##n=(decltype(fp_##n))dlsym(h,#n); if(!fp_##n){fprintf(stderr,"symbole SDL manquant: %s\n",#n);return false;}
  SDL_LIST(X)
#undef X
  return true;}
#define SDL_Init fp_SDL_Init
#define SDL_Quit fp_SDL_Quit
#define SDL_GetError fp_SDL_GetError
#define SDL_CreateWindow fp_SDL_CreateWindow
#define SDL_DestroyWindow fp_SDL_DestroyWindow
#define SDL_CreateRenderer fp_SDL_CreateRenderer
#define SDL_CreateTexture fp_SDL_CreateTexture
#define SDL_UpdateTexture fp_SDL_UpdateTexture
#define SDL_RenderCopy fp_SDL_RenderCopy
#define SDL_RenderPresent fp_SDL_RenderPresent
#define SDL_RenderClear fp_SDL_RenderClear
#define SDL_PollEvent fp_SDL_PollEvent
#define SDL_OpenAudioDevice fp_SDL_OpenAudioDevice
#define SDL_PauseAudioDevice fp_SDL_PauseAudioDevice
#define SDL_CloseAudioDevice fp_SDL_CloseAudioDevice
#define SDL_NumJoysticks fp_SDL_NumJoysticks
#define SDL_JoystickOpen fp_SDL_JoystickOpen
#define SDL_JoystickNameForIndex fp_SDL_JoystickNameForIndex
#define SDL_JoystickNumButtons fp_SDL_JoystickNumButtons
#define SDL_JoystickNumAxes fp_SDL_JoystickNumAxes
#define SDL_JoystickNumHats fp_SDL_JoystickNumHats
#define SDL_JoystickGetButton fp_SDL_JoystickGetButton
#define SDL_JoystickGetAxis fp_SDL_JoystickGetAxis
#define SDL_JoystickGetHat fp_SDL_JoystickGetHat
#define SDL_JoystickUpdate fp_SDL_JoystickUpdate
#define SDL_GetKeyboardState fp_SDL_GetKeyboardState
#define SDL_GetTicks fp_SDL_GetTicks
#define SDL_Delay fp_SDL_Delay
#define SDL_ShowCursor fp_SDL_ShowCursor
#define SDL_SetHint fp_SDL_SetHint

#include "ULTRASYMPL.cpp"   // le moteur (même fichier que le plugin MPC)

static const int W=1024,H=768;
typedef uint32_t u32;
static inline u32 RGB(int r,int g,int b){return 0xFF000000u|(r<<16)|(g<<8)|b;}
static const u32 C_BG=RGB(14,15,18),C_PN=RGB(24,26,31),C_PN2=RGB(32,35,42),C_LN=RGB(45,49,58),C_TX=RGB(228,232,239),
  C_DIM=RGB(124,132,147),C_AC=RGB(255,122,26),C_AC2=RGB(39,197,176),C_AC3=RGB(138,123,255),C_BLK=RGB(8,9,11);
static inline int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}

// ---------------- framebuffer + dessin ----------------
struct FB{
  u32 px[W*H];
  void clear(u32 c){for(int i=0;i<W*H;i++)px[i]=c;}
  inline void put(int x,int y,u32 c){if((unsigned)x<(unsigned)W&&(unsigned)y<(unsigned)H)px[y*W+x]=c;}
  inline void blend(int x,int y,u32 c,int a){ if((unsigned)x>=(unsigned)W||(unsigned)y>=(unsigned)H||a<=0)return; u32& d=px[y*W+x];
    int dr=(d>>16)&255,dg=(d>>8)&255,db=d&255,sr=(c>>16)&255,sg=(c>>8)&255,sb=c&255;
    d=RGB(dr+((sr-dr)*a>>8),dg+((sg-dg)*a>>8),db+((sb-db)*a>>8));}
  void rect(int x,int y,int w,int h,u32 c){int x0=clampi(x,0,W),y0=clampi(y,0,H),x1=clampi(x+w,0,W),y1=clampi(y+h,0,H);
    for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)px[j*W+i]=c;}
  void rectA(int x,int y,int w,int h,u32 c,int a){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)blend(i,j,c,a);}
  void frame(int x,int y,int w,int h,int t,u32 c){rect(x,y,w,t,c);rect(x,y+h-t,w,t,c);rect(x,y,t,h,c);rect(x+w-t,y,t,h,c);}
  // rectangle arrondi (rayon r)
  void rrect(int x,int y,int w,int h,int r,u32 c){ for(int j=0;j<h;j++){int ins=0;
      if(j<r){int dy=r-j;ins=r-(int)sqrtf((float)(r*r-dy*dy));}else if(j>=h-r){int dy=j-(h-r-1);ins=r-(int)sqrtf((float)(r*r-dy*dy));}
      int x0=x+ins,x1=x+w-ins;if(j+y<0||j+y>=H)continue;for(int i=std::max(x0,0);i<std::min(x1,W);i++)px[(y+j)*W+i]=c;}}
  void rframe(int x,int y,int w,int h,int r,int t,u32 col,u32 inner){rrect(x,y,w,h,r,col);rrect(x+t,y+t,w-2*t,h-2*t,std::max(r-t,0),inner);}
  void line(float x0,float y0,float x1,float y1,float th,u32 c){
    float dx=x1-x0,dy=y1-y0;int n=(int)(std::max(fabsf(dx),fabsf(dy)))+1;float r=th*.5f;
    for(int k=0;k<=n;k++){float x=x0+dx*k/n,y=y0+dy*k/n;int ir=(int)ceilf(r);
      for(int j=-ir;j<=ir;j++)for(int i=-ir;i<=ir;i++){float d=sqrtf((float)(i*i+j*j));if(d<=r)put((int)(x+i+.5f),(int)(y+j+.5f),c);}}}
  void poly(const std::vector<std::pair<float,float>>& p,float th,u32 c){for(size_t i=1;i<p.size();i++)line(p[i-1].first,p[i-1].second,p[i].first,p[i].second,th,c);}
  // remplit sous la courbe (semi-transparent) jusqu'à baseY
  void fillUnder(const std::vector<std::pair<float,float>>& p,float baseY,u32 c,int a){
    for(size_t i=1;i<p.size();i++){int xa=(int)p[i-1].first,xb=(int)p[i].first;if(xb<=xa)continue;
      for(int x=xa;x<xb;x++){float t=(float)(x-xa)/(xb-xa);float y=p[i-1].second+(p[i].second-p[i-1].second)*t;
        for(int j=(int)y;j<(int)baseY;j++)blend(x,j,c,a);}}}
  // texte UTF-8
  static const FGlyph* glyph(int fs,uint32_t cp){const FGlyph* g=FGS[fs];int n=FNS[fs];for(int i=0;i<n;i++)if(g[i].cp==cp)return &g[i];return nullptr;}
  static uint32_t next(const char*& s){unsigned char c=*s++;if(c<0x80)return c;
    if((c&0xE0)==0xC0){uint32_t r=(c&0x1F)<<6;r|=(*s++&0x3F);return r;}
    if((c&0xF0)==0xE0){uint32_t r=(c&0x0F)<<12;r|=(*s++&0x3F)<<6;r|=(*s++&0x3F);return r;}
    if((c&0xF8)==0xF0){s+=3;return '?';}return '?';}
  int width(int fs,const char* s){int w=0;while(*s){uint32_t cp=next(s);const FGlyph* g=glyph(fs,cp);if(!g)g=glyph(fs,'?');if(g)w+=g->adv;}return w;}
  // y = haut de la ligne
  int text(int fs,int x,int y,const char* s,u32 col,int align=0){ // 0 gauche, 1 centre, 2 droite
    int w=width(fs,s);if(align==1)x-=w/2;else if(align==2)x-=w;int bx=x,base=y+FASCS[fs];
    while(*s){uint32_t cp=next(s);const FGlyph* g=glyph(fs,cp);if(!g)g=glyph(fs,'?');if(!g)continue;
      for(int j=0;j<g->h;j++)for(int i=0;i<g->w;i++){int a=FBLOB[g->off+j*g->w+i];if(a)blend(bx+g->bx+i,base+g->by+j,col,a);}
      bx+=g->adv;}
    return w;}
  void bmp(const char* path){FILE* f=fopen(path,"wb");if(!f)return;int rs=W*3;uint8_t hd[54]={'B','M'};uint32_t sz=54+rs*H;
    memcpy(hd+2,&sz,4);hd[10]=54;hd[14]=40;int w=W,h=H;memcpy(hd+18,&w,4);memcpy(hd+22,&h,4);hd[26]=1;hd[28]=24;fwrite(hd,1,54,f);
    std::vector<uint8_t> row(rs);for(int y=H-1;y>=0;y--){for(int x=0;x<W;x++){u32 c=px[y*W+x];row[x*3]=c&255;row[x*3+1]=(c>>8)&255;row[x*3+2]=(c>>16)&255;}fwrite(row.data(),1,rs,f);}fclose(f);}
};
static FB* fb;

// ---------------- audio : plugin <-> SDL ----------------
static ULTRASYMPL* g_plug=nullptr;static double g_sr=44100.0;
static const int QN=1024;
static mpc::MidiEvent g_q[QN];static std::atomic<unsigned> g_qh{0},g_qt{0};
static float g_scope[2048];static std::atomic<unsigned> g_sp{0};
static std::atomic<int> g_voices{0};
static void pushMidi(const mpc::MidiEvent& e){unsigned h=g_qh.load();if(h-g_qt.load()>=(unsigned)QN)return;g_q[h%QN]=e;g_qh.store(h+1);}
static void audioCb(void*,Uint8* stream,int len){
  float* out=(float*)stream;int frames=len/(int)(2*sizeof(float));static float L[2048],R[2048];
  int done=0;
  while(done<frames){int n=std::min(frames-done,1024);
    mpc::MidiEvent ev[64];int ne=0;unsigned t=g_qt.load(),h=g_qh.load();
    while(t!=h&&ne<64){ev[ne++]=g_q[t%QN];t++;}g_qt.store(t);
    mpc::ProcessContext c;float* outs[2]={L,R};c.outputs=outs;c.numOutputs=2;c.numFrames=n;c.midi=ev;c.numMidiEvents=ne;c.sampleRate=g_sr;
    for(int i=0;i<n;i++){L[i]=R[i]=0;}
    if(g_plug)g_plug->process(c);
    unsigned sp=g_sp.load();
    for(int i=0;i<n;i++){float l=L[i],r=R[i];if(l!=l)l=0;if(r!=r)r=0;out[2*(done+i)]=l;out[2*(done+i)+1]=r;g_scope[(sp+i)&2047]=0.5f*(l+r);}
    g_sp.store(sp+n);done+=n;}
}
