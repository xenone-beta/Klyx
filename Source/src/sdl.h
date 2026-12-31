// Load SDL2 only for interactive games. Console and headless builds need no SDL.
#define SDL_API(M) \
 M(int,Init,(unsigned)) M(void,Quit,(void)) M(int,InitSubSystem,(unsigned)) \
 M(void*,CreateWindow,(S,int,int,int,int,unsigned)) M(void*,CreateRenderer,(void*,int,unsigned)) \
 M(void*,CreateTexture,(void*,unsigned,int,int,int)) M(int,UpdateTexture,(void*,void*,void*,int)) \
 M(int,RenderCopy,(void*,void*,void*,void*)) M(void,RenderPresent,(void*)) M(int,PollEvent,(void*)) \
 M(const unsigned char*,GetKeyboardState,(int*)) M(unsigned,GetMouseState,(int*,int*)) \
 M(unsigned,GetRelativeMouseState,(int*,int*)) M(int,SetRelativeMouseMode,(int)) \
 M(unsigned,OpenAudioDevice,(S,int,void*,void*,int)) M(void,PauseAudioDevice,(unsigned,int)) \
 M(int,QueueAudio,(unsigned,void*,unsigned)) M(unsigned,GetQueuedAudioSize,(unsigned)) \
 M(void,CloseAudioDevice,(unsigned)) M(void,DestroyTexture,(void*)) M(void,DestroyRenderer,(void*)) M(void,DestroyWindow,(void*))
#define SDL_DEF(t,k,args) static t (*sdl##k)args;
SDL_API(SDL_DEF)
static void *sdl4,*win4,*renderer4,*frame4;
static unsigned audio4;
static double seconds4(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static void open4(void){
 sdl4=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);if(!sdl4)fail("Install SDL2 to open the game window");
#define SDL_LINK(t,k,args) sdl##k=dlsym(sdl4,"SDL_"#k);if(!sdl##k)fail("SDL2: "#k);
 SDL_API(SDL_LINK)
 if(sdlInit(32))fail("SDL2 video unavailable");
 int w=gm.screen.w,h=gm.screen.h;
 win4=sdlCreateWindow(gm.title,0x2fff0000,0x2fff0000,w*gm.zoom,gm.outputHeight,4);
 if(!win4)fail("SDL_CreateWindow");
 renderer4=sdlCreateRenderer(win4,-1,2);if(!renderer4)renderer4=sdlCreateRenderer(win4,-1,1);
 if(!renderer4)fail("SDL renderer");
 frame4=sdlCreateTexture(renderer4,0x16362004,1,w,h);if(!frame4)fail("SDL texture");
 gm.backend="SDL2";gm.active=1;
 struct {int freq;unsigned short format;unsigned char channels,silence;unsigned short samples,pad;unsigned size;void*cb,*data;} spec={48000,0x8010,2,0,512,0,0,0,0};
 if(!sdlInitSubSystem(16)){audio4=sdlOpenAudioDevice(0,0,&spec,0,0);if(audio4)sdlPauseAudioDevice(audio4,0);}
}
static void process4(void){
 union{unsigned type;unsigned char p[64];U align;} e;
 while(sdlPollEvent(&e)){
  if(e.type==256||(e.type==512&&e.p[12]==14))gm.running=0;
  if(e.type==512&&e.p[12]==12)gm.active=1;
  if(e.type==512&&e.p[12]==13)gm.active=0;
 }
 int want=gm.active&&gm.grab;
 if(want!=gm.lock){sdlSetRelativeMouseMode(want);gm.lock=want;}
 if(!gm.active)return;
 const unsigned char*keys=sdlGetKeyboardState(0);
 for(int i=0;i<26;i++)gm.keys[65+i]=keys[4+i];
 for(int i=0;i<10;i++)gm.keys[48+i]=keys[i?29+i:39];
 gm.keys[32]=keys[44];gm.keys[13]=keys[40];gm.keys[27]=keys[41];gm.keys[16]=keys[225]||keys[229];
 gm.keys[37]=keys[80];gm.keys[38]=keys[82];gm.keys[39]=keys[79];gm.keys[40]=keys[81];
 unsigned mask=sdlGetMouseState(&gm.mx,&gm.my);gm.mx/=gm.zoom;gm.my=gm.my*gm.screen.h/gm.outputHeight;gm.keys[1]=mask&1;gm.keys[2]=!!(mask&4);
 sdlGetRelativeMouseState(&gm.dx,&gm.dy);
}
static void present4(void){
 if(sdlUpdateTexture(frame4,0,gm.screen.p,gm.screen.w*4)||sdlRenderCopy(renderer4,frame4,0,0))fail("SDL render");
 sdlRenderPresent(renderer4);
}
static void pumpAudio(void){
 if(!audio4)return;
 for(int i=0;i<4&&sdlGetQueuedAudioSize(audio4)<6144;i++){
  short buf[1024];mixAudio(buf,512);if(sdlQueueAudio(audio4,buf,sizeof buf))break;
 }
}
static void close4(void){
 if(audio4)sdlCloseAudioDevice(audio4);
 sdlDestroyTexture(frame4);sdlDestroyRenderer(renderer4);sdlDestroyWindow(win4);sdlQuit();dlclose(sdl4);
}
