// Each worker runs an immutable integer kernel or reads private text data, never the VM.
#ifdef KWIN
extern H CreateThread(H,size_t,unsigned(*)(H),H,unsigned,unsigned*);
extern unsigned WaitForSingleObject(H,unsigned);
extern int CloseHandle(H);
typedef H ThreadID;
#else
#include <pthread.h>
typedef pthread_t ThreadID;
#endif
#include "portable150.h"
typedef struct {Work150 portable;Object *owner;I*items;ThreadID thread;void *entry;I begin,end,result;int len,done;void*path;S content;} Future;
static Future workers[64];
static Future*lookupFuture(Object*o){for(int i=0;i<64;i++)if(workers[i].owner==o)return workers+i;return 0;}
#ifdef KWIN
static unsigned
#else
static void*
#endif
computeRange(void*arg){
 Future*f=arg;
 if(f->path){
#ifdef KWIN
 FILE*file=_wfopen(f->path,L"rb");
#else
 FILE*file=fopen(f->path,"rb");
#endif
 if(file){
  I size=fseek(file,0,2)==0?ftell(file):-1;
  if(size>=0&&size<=8388608&&!fseek(file,0,0)){
   S data=malloc(size+1);
   if(data){data[size]=0;
    if(fread(data,1,size,file)==(size_t)size&&strlen(data)==(size_t)size)f->content=data;else rawFree(data);}
  }
  fclose(file);
 }
 }else if(f->portable.n){
  if(f->items){for(I i=0;i<f->end;i++)f->items[i]=compute150(&f->portable,f->items[i]);}
  else if(f->portable.mode==1)f->result=compute150(&f->portable,0);
  else {U total=0;for(I i=f->begin;i<f->end;i++)total+=compute150(&f->portable,i);f->result=(I)total;}
 }else if(f->items){
 for(I i=0;i<f->end;i++)f->items[i]=((I(*)(I))f->entry)(f->items[i]);
 }else f->result=((I(*)(I,I,I))f->entry)(f->begin,f->end,0);
 __atomic_store_n(&f->done,1,__ATOMIC_RELEASE);return 0;
}
#include "pool.h"
static void finishWorker(Future*f){
 wait15(f);
#ifdef KWIN
 if(f->entry)VirtualFree(f->entry,0,0x8000);
#else
 if(f->entry)munmap(f->entry,f->len);
#endif
 if(f->path){
  rawFree(f->path);
  if(f->content){track(f->content);f->owner->v[2]=text(f->content);f->owner->size=2;}
  else{f->owner->v[2]=text("readAsync: expected readable text up to 8 MiB without NUL");f->owner->size=3;}
  f->owner=0;return;
 }
 if(f->items){
 V out=object(LIST);
 for(I i=0;i<f->end;i++)append(out.o,0,integer(f->items[i]));
 rawFree(f->items);f->items=0;f->owner->v[2]=out;
 }else f->owner->v[2]=integer(f->result);f->owner->size=2;f->owner=0;
}
static int kernelBody(int fn,Kernel*g){
 Inst f=code[fn];if(f.op!=FUNC||!f.a||code[f.a].next||code[f.a].a||f.c)return 0;
 int r=f.b;if(code[r].op==BLOCK)r=code[r].a;
 if(code[r].op!=RETURN||code[r].next)return 0;
 g->index=code[f.a].key;g->total=-1;
 int start=g->len;
 if(!kernelExpr(g,code[r].a,-1,0,0))return 0;
 EMIT("\x49\x01\xc1\x49\xff\xc0\x49\x39\xc8\x0f\x8c");
 int rel=start-g->len-4;emitBytes(g,&rel,4);EMIT("\x4c\x89\xc8");
 return !g->bad;
}
#include "machine.h"
static Future*freeWorker14(){
 Future*f=0;
 for(int i=0;i<64;i++){
  Future*j=workers+i;if(j->owner&&__atomic_load_n(&j->done,__ATOMIC_ACQUIRE))finishWorker(j);
  if(!j->owner)f=j;
 }
 if(!f)fail("64 active workers, await a task");
 return f;
}
static V asyncRead14(S path){
 Future*f=freeWorker14();
 V t=object(OBJ);t.o->cls=-6;
 put(t,"path",text(path));put(t,"arguments",nil);put(t,"result",nil);
 queueTask(t);
#ifdef KWIN
 void*copy=wide(path);
#else
 void*copy=dupstr(path);
#endif
 untrack(copy);*f=(Future){.owner=t.o,.path=copy};
 if(!submit15(f)){
 rawFree(copy);f->owner=0;pendingCount--;fail("readAsync: cannot start thread");}
 return t;
}
static V spawnWork(V*a,int n,int direct){
 int map=direct==2;
 if(map){
 if(n!=2||a[1].t!=LIST||a[1].o->n>1048576)fail("spawnMap(fn,list), max 1048576");
 for(int i=0;i<a[1].o->n;i++)if(a[1].o->v[i].t!=INT)fail("spawnMap expects integers");
 }
 if(direct){if(n<1||a[0].t!=FN)fail("spawn(fn, int...)");}
 else
 if(n!=3||a[0].t!=FN||a[1].t!=INT||a[2].t!=INT||a[2].i<a[1].i)fail("spawnSum(fn, start, end)");
 int portable=nojit;
#ifndef __x86_64__
 portable=1;
#endif
 Work150 ir={0};
 Future*f=freeWorker14();
 Kernel temp={0},*g=&temp;if(portable)ir=portable150(a[0].i,a+1,direct==1?n-1:1,direct);else if(direct)program64(g,a[0].i,a+1,map?-1:n-1,0);else{EMIT("\xf3\x0f\x1e\xfa");
#ifdef KWIN
 EMIT("\x4d\x89\xc1\x49\x89\xc8\x48\x89\xd1");
#else
 EMIT("\x49\x89\xf8\x48\x89\xf1\x49\x89\xd1");
#endif
 if(!kernelBody(a[0].i,g))fail("spawnSum requires fn term(i) => integer expression");
 EMIT("\xc3");if(g->bad)fail("kernel too large");
 }
 V t=object(OBJ);t.o->cls=-6;put(t,"function",a[0]);put(t,"arguments",object(LIST));put(t,"result",nil);
 if(!direct&&a[1].i==a[2].i){t.o->size=2;t.o->v[2]=integer(0);return t;}
 queueTask(t);
 *f=(Future){.begin=direct?0:a[1].i,.end=direct?0:a[2].i,.len=g->len,.portable=ir,.entry=portable?0:publishCode(g)};
 if(g->buf!=g->small)free(g->buf);
 if(!portable&&!f->entry){pendingCount--;fail("kernel unavailable");}
 if(map){
 f->end=a[1].o->n;f->items=alloc((f->end+1)*sizeof(I));untrack(f->items);
 for(int i=0;i<f->end;i++)f->items[i]=a[1].o->v[i].i;
 }
 f->owner=t.o;
 if(!submit15(f)){
#ifdef KWIN
 if(f->entry)VirtualFree(f->entry,0,0x8000);
#else
 if(f->entry)munmap(f->entry,g->len);
#endif
 if(f->items)rawFree(f->items);f->owner=0;pendingCount--;fail("cannot start worker");}
 return t;
}

static V spawnRange(V*a,int n){return spawnWork(a,n,0);}
