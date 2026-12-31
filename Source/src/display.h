#ifdef KWIN
extern int FreeLibrary(H);
extern int PeekMessageW(void*,H,unsigned,unsigned,unsigned),GetClientRect(H,int*),AdjustWindowRect(int*,unsigned,int),GetCursorPos(int*),SetCursorPos(int,int),ClientToScreen(H,int*),ScreenToClient(H,int*),ShowCursor(int),ReleaseDC(H,H),QueryPerformanceFrequency(I*),QueryPerformanceCounter(I*);
extern H GetForegroundWindow(void),GetDC(H);
extern short GetAsyncKeyState(int);
extern int StretchDIBits(H,int,int,int,int,int,int,int,int,void*,void*,unsigned,unsigned);
extern unsigned waveOutOpen(H*,unsigned,void*,U,U,unsigned),waveOutPrepareHeader(H,void*,unsigned),waveOutWrite(H,void*,unsigned),waveOutReset(H),waveOutUnprepareHeader(H,void*,unsigned),waveOutClose(H),timeBeginPeriod(unsigned),timeEndPeriod(unsigned);
static H hwnd4,soundOut;
static struct WaveBlock{short*data;unsigned length,recorded;U user;volatile unsigned flags;unsigned loops;H next;U reserved;} queue4[4];
static short pcm4[4][1024];
static int prepared;
static double seconds4(void){I n,f;QueryPerformanceCounter(&n);QueryPerformanceFrequency(&f);return (double)n/f;}
static void pumpAudio(void){
 if(!soundOut)return;
 for(int i=0;i<prepared;i++){
  struct WaveBlock*b=queue4+i;if(b->flags&16)continue;mixAudio(b->data,512);waveOutWrite(soundOut,b,sizeof *b);
 }
}
static H swap4,dev4,context4,back4,dxlib;
#define VT(obj,idx) ((*(void***)(obj))[idx])
static void drop4(H p){if(p)((unsigned(*)(H))VT(p,2))(p);}
static void endDX(void){drop4(back4);drop4(context4);drop4(swap4);drop4(dev4);back4=context4=swap4=dev4=0;}
static void openDX(void){
 // DXGI_SWAP_CHAIN_DESC, 32-bit BGRA surface scaled by the swap chain.
 struct Desc{unsigned width,height,rateN,rateD,format,scan,scaling,samples,quality,usage,count;H window;int windowed,effect,flags;};
 struct Desc d={gm.screen.w,gm.screen.h,0,1,87,0,0,1,0,32,1,hwnd4,1,0,0};
 dxlib=LoadLibraryW(L"d3d11.dll");if(!dxlib)return;
 typedef int(*Create)(H,int,H,unsigned,H,unsigned,unsigned,struct Desc*,H*,H*,int*,H*);
 Create fn=(Create)GetProcAddress(dxlib,"D3D11CreateDeviceAndSwapChain");int feature=0;
 if(!fn||fn(0,1,0,32,0,0,7,&d,&swap4,&dev4,&feature,&context4)<0){endDX();return;}
 static const unsigned char iid[16]={0xf2,0xaa,0x15,0x6f,0x08,0xd2,0x89,0x4e,0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c};
 if(((int(*)(H,unsigned,const void*,H*))VT(swap4,9))(swap4,0,iid,&back4)<0){endDX();return;}
 gm.backend="D3D11";
}
static void present4(void){
 Canvas f=gm.screen;
 if(back4){
  ((void(*)(H,H,unsigned,H,H,unsigned,unsigned))VT(context4,48))(context4,back4,0,0,f.p,4*f.w,0);
  if(((int(*)(H,unsigned,unsigned))VT(swap4,8))(swap4,0,0)>=0)return;
  endDX();gm.backend="GDI";
 }
 int r[4];GetClientRect(hwnd4,r);unsigned header[12]={40,f.w,-f.h,0x200001};
 H dc=GetDC(hwnd4);StretchDIBits(dc,0,0,r[2],r[3],0,0,f.w,f.h,f.p,header,0,0xcc0020);ReleaseDC(hwnd4,dc);
}
static I gameProc4(H h,unsigned m,U w,I l){
 if(m==16){gm.running=0;return 0;}
 if(m==20)return 1;
 return DefWindowProcW(h,m,w,l);
}
static void open4(void){
 SetProcessDPIAware();H mod=GetModuleHandleW(0);
 struct{unsigned flags;I(*proc)(H,unsigned,U,I);int cb1,cb2;H mod,icon,cursor,brush;W *menu,*name;}wc={3,gameProc4,0,0,mod,LoadIconW(mod,(W*)1),LoadCursorW(0,(W*)32512),0,0,L"KlyxGame4"};
 RegisterClassW(&wc);int r[4]={0,0,gm.screen.w*gm.zoom,gm.outputHeight};
 unsigned style=0x00ca0000;AdjustWindowRect(r,style,0);
 hwnd4=CreateWindowExW(0,wc.name,wide(gm.title),style,0x80000000,0x80000000,r[2]-r[0],r[3]-r[1],0,0,mod,0);
 if(!hwnd4)fail("Game window");ShowWindow(hwnd4,5);gm.backend="GDI";timeBeginPeriod(1);
 if(eq(env("KLYX_VIDEO"),"d3d11"))openDX();
 struct{unsigned short format,channels;unsigned rate,bytes;unsigned short align,bits,extra;}fmt={1,2,48000,192000,4,16,0};
 if(!eq(env("KLYX_MUTE"),"1")&&!waveOutOpen(&soundOut,~0u,&fmt,0,0,0))for(int i=0;i<4;i++){
  queue4[i].data=pcm4[i];queue4[i].length=2048;if(waveOutPrepareHeader(soundOut,queue4+i,sizeof(*queue4)))break;prepared++;
 }
}
static void process4(void){
 I msg[10];while(PeekMessageW(msg,0,0,0,1)){TranslateMessage(msg);DispatchMessageW(msg);}
 gm.active=GetForegroundWindow()==hwnd4;
 int want=gm.active&&gm.grab,old=gm.lock;
 if(want!=old){ShowCursor(!want);gm.lock=want;}
 if(!gm.active)return;
 for(int i=1;i<256;i++)gm.keys[i]=GetAsyncKeyState(i)<0;
 int r[4]={0},p[2]={0};GetClientRect(hwnd4,r);GetCursorPos(p);ScreenToClient(hwnd4,p);
 gm.mx=p[0]/gm.zoom;gm.my=p[1]*gm.screen.h/gm.outputHeight;
 if(want){
  int center[2]={r[2]/2,r[3]/2};if(old){gm.dx=p[0]-center[0];gm.dy=p[1]-center[1];}
  ClientToScreen(hwnd4,center);SetCursorPos(center[0],center[1]);
 }
}
static void close4(void){
 if(gm.lock)ShowCursor(1);endDX();if(dxlib)FreeLibrary(dxlib);DestroyWindow(hwnd4);timeEndPeriod(1);
 if(soundOut){waveOutReset(soundOut);for(int i=0;i<prepared;i++)waveOutUnprepareHeader(soundOut,queue4+i,sizeof *queue4);waveOutClose(soundOut);}
}
#else
#include "sdl.h"
#endif
