// The VM invokes frame callbacks at a safe point after program initialization.
#ifdef KWIN
extern double cos(double),sin(double),atan2(double,double),tan(double),fabs(double);
#else
#include <dlfcn.h>
#endif
#define PI4 3.14159265358979323846
typedef unsigned Pixel;
typedef struct {int w,h;Pixel *p;} Canvas;
static struct {
 int outputHeight,frames,queued,running,active,fps,frame,cap,zoom,grab,headless,mx,my,dx,dy,lock;
 unsigned char keys[256],prev[256];
 double elapsed,dt;
 S title,backend,capturePath;
 V game,update,draw;
 Canvas screen;
} gm;
static double bound(double x,double lo,double hi){return x!=x?lo:x<lo?lo:x>hi?hi:x;}
static int whole(V v){return (int)bound(dec(v),-1000000,1000000);}
static int checked(V v,int lo,int hi){
 I x=num(v);if(x<lo||x>hi)fail("Argument out of range");return (int)x;
}
static double prop(V obj,S key){return dec(get(obj,key));}
static V point(double x,double y){V p=object(OBJ);put(p,"x",real(x));put(p,"y",real(y));return p;}
static V vec3(double x,double y,double z){V p=point(x,y);put(p,"z",real(z));return p;}
#include "matrix.h"
static V mathAPI(S k,V*a,int n){
 if(F("mat4")||F("mul4")||F("transform4"))return matrix4(k,a,n);
 if(F("pi"))return real(PI4);
 NEED(1);
 if(F("dot")||F("cross")||F("length")||F("normalize")||F("rotate")){
  double x=prop(*a,"x"),y=prop(*a,"y");int three=get(*a,"z").t!=NIL;
  double z=three?prop(*a,"z"):0,len=sqrt(x*x+y*y+z*z);
  if(F("length"))return real(len);
  if(F("normalize")){if(!len)len=1;return three?vec3(x/len,y/len,z/len):point(x/len,y/len);}
  NEED(2);if(F("rotate")){double t=dec(a[1]);return point(x*cos(t)-y*sin(t),y*cos(t)+x*sin(t));}
  double u=prop(a[1],"x"),v=prop(a[1],"y"),w=three?prop(a[1],"z"):0;
  if(F("dot"))return real(x*u+y*v+z*w);
  return three?vec3(y*w-z*v,z*u-x*w,x*v-y*u):real(x*v-y*u);
 }
 if(F("transform")){
  NEED(2);if(a->t!=LIST||a->o->n!=6)fail("transform([a,b,c,d,x,y], point)");
  V*m=a->o->v;double x=prop(a[1],"x"),y=prop(a[1],"y");
  return point(dec(m[0])*x+dec(m[2])*y+dec(m[4]),dec(m[1])*x+dec(m[3])*y+dec(m[5]));
 }
 double x=dec(*a);
 if(F("sin"))return real(sin(x));if(F("cos"))return real(cos(x));if(F("tan"))return real(tan(x));
 if(F("rad"))return real(x*PI4/180);if(F("deg"))return real(x*180/PI4);
 if(F("floor"))return real(floor(x));if(F("ceil"))return real(-floor(-x));if(F("abs"))return real(fabs(x));
 if(F("sqrt"))return real(sqrt(x));
 NEED(2);double y=dec(a[1]);
 if(F("vec2"))return point(x,y);
 if(F("atan2"))return real(atan2(x,y));if(F("pow"))return real(pow(x,y));if(F("hypot"))return real(sqrt(x*x+y*y));
 if(F("min")||F("max")||F("clamp"))return builtin(k,a,n);
 NEED(3);if(F("lerp"))return real(x+(y-x)*dec(a[2]));if(F("vec3"))return vec3(x,y,dec(a[2]));
 fail(cat("math.",k));return nil;
}
static V blob(size_t n){
 if(n>67108864)fail("Buffer exceeds 64 MiB");
 V b=object(OBJ);b.o->cls=-5;b.o->size=n;b.o->data=alloc(n);return b;
}
static Object*bufferOf(V b){
 if(b.t!=OBJ||b.o->cls!=-5||!b.o->data)fail("Expected a live buffer");return b.o;
}
static size_t offsetOf(Object*b,V v,size_t width){
 if(v.t!=INT)fail("Buffer index must be int");U off=num(v);if(off>b->size||width>b->size-off)fail("Buffer bounds");return off;
}
static V bufferAPI(S k,V*a,int n,V self){
 if(self.t==LIB){
  NEED(1);
  if(F("alloc"))return blob(checked(*a,0,67108864));
  if(F("read")){
   FILE*f=openf(str(*a),"rb");if(!f)fail("binary.read failed");
   fseek(f,0,2);I size=ftell(f);if(size<0||size>67108864){fclose(f);fail("binary file size");}
   fseek(f,0,0);V b=blob(size);size_t got=fread(b.o->data,1,size,f);if(fclose(f)||got!=(size_t)size)fail("short read");return b;
  }
  if(F("write")){NEED(2);Object*b=bufferOf(a[1]);return boolean(writef(str(*a),(S)b->data,b->size));}
  self=*a++;n--;
 }
 Object*b=bufferOf(self);
 if(F("size"))return integer(b->size);
 if(b->frozen&&(F("free")||F("fill")||F("copy")||n>1))fail("Frozen buffer");
 if(F("free")){free(b->data);b->data=0;b->size=0;return nil;}
 NEED(1);
 if(F("fill")){memset(b->data,checked(*a,0,255),b->size);return self;}
 if(F("copy")){
  NEED(4);Object*src=bufferOf(a[1]);size_t count=checked(a[3],0,67108864);
  size_t dest=offsetOf(b,*a,count),from=offsetOf(src,a[2],count);
  memmove(b->data+dest,src->data+from,count);return self;
 }
 int w=F("u8")?1:F("u16")?2:(F("u32")||F("f32")||F("i32"))?4:0;
 if(!w)fail(cat("buffer.",k));
 unsigned char*p=b->data+offsetOf(b,*a,w);uint32_t bits=0;
 if(n>1){
  if(F("f32")){float f=dec(a[1]);memcpy(&bits,&f,4);}
  else {I val=num(a[1]);if(F("i32")?(val<INT32_MIN||val>INT32_MAX):(val<0||(U)val>=(1ULL<<(8*w))))fail("integer outside buffer type");bits=val;}
  memcpy(p,&bits,w);return self;
 }
 memcpy(&bits,p,w);if(F("f32")){float f;memcpy(&f,&bits,4);return real(f);}
 return integer(F("i32")?(I)(int32_t)bits:(I)bits);
}
#include "raster.h"
#include "world.h"
#include "sound.h"
#include "display.h"
#include "loop.h"
