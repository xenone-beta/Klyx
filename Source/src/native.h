// Bounded x86-64 code generation for side-effect-free integer reductions.
// r8 = cursor, r9 = accumulator, rcx = exclusive end, rax = expression.
// No external calls. Any unsupported tree falls back before the first iteration.
static int nojit;
#if defined(__x86_64__) || defined(__aarch64__)
#ifdef KWIN
extern H VirtualAlloc(H,size_t,unsigned,unsigned);
extern int VirtualProtect(H,size_t,unsigned,unsigned*),VirtualFree(H,size_t,unsigned),FlushInstructionCache(H,H,size_t);
#else
#include <sys/mman.h>
#endif
typedef struct {unsigned char small[2048],*buf;int capacity,grow;int len,bad,index,total;} Kernel;
static void emitBytes(Kernel*g,const void*p,int n){
 if(!g->buf){g->buf=g->small;g->capacity=sizeof(g->small);}
 if(g->bad||n<0||n>1048576-g->len){g->bad=1;return;}
 if(g->len+n>g->capacity){
  if(!g->grow){g->bad=1;return;}
  while(g->len+n>g->capacity)g->capacity*=2;
  unsigned char *next=alloc(g->capacity);memcpy(next,g->buf,g->len);
  if(g->buf!=g->small)free(g->buf);
  g->buf=next;
 }
 memcpy(g->buf+g->len,p,n);g->len+=n;
}
#define EMIT(s) emitBytes(g,s,sizeof(s)-1)
static int kernelExpr(Kernel*g,int x,int param,int arg,int d){
 if(d>24||g->bad)return 0;
 Inst t=code[x];S op=sym[t.key];
 if(t.op==REF){
  if(param>0)return t.key==param&&kernelExpr(g,arg,0,0,d+1);
  if(t.key==g->index){EMIT("\x4c\x89\xc0");return 1;}
  if(t.key==g->total){EMIT("\x4c\x89\xc8");return 1;}
  return 0;
 }
 if(t.op==NUM){
  V v=eval(x);if(v.t!=INT)return 0;EMIT("\x48\xb8");emitBytes(g,&v.i,8);return 1;
 }
 if(t.op==UNARY&&eq(op,"-")&&kernelExpr(g,t.a,param,arg,d+1)){EMIT("\x48\xf7\xd8");return 1;}
 if(t.op==CALL&&!param&&code[t.a].op==REF&&code[t.a].key!=g->index&&t.b&&!code[t.b].next&&code[t.b].op!=DEF&&calls<170){
  Var*v=find(code[t.a].key);if(!v||v->mode==2||v->val.t!=FN)return 0;
  Inst f=code[v->val.i];if(f.c||!f.a||code[f.a].next||code[f.b].op!=RETURN)return 0;
  int key=code[f.a].key;
  if(eq(sym[key],"null")||eq(sym[key],"false")||eq(sym[key],"true"))return 0;
  // Do not drop side effects or exceptions even if the body ignores its argument.
  if(code[t.b].op!=REF||code[t.b].key!=g->index)return 0;
  return kernelExpr(g,code[f.b].a,key,t.b,d+1);
 }
 if(t.op!=BINARY||!kernelExpr(g,t.a,param,arg,d+1))return 0;
 if((eq(op,"%")||eq(op,"/"))&&code[t.b].op==NUM){
  V v=eval(t.b);if(v.t!=INT||v.i<=0)return 0;
  // Signed division by invariant positive non-powers of two.
  // ceil(2^(64+k)/d) has its high bit set. The signed multiply-high
  // therefore needs one add of the dividend before the shift.
  U d=(U)v.i;
  if(d&(d-1)){
   unsigned char k=63-__builtin_clzll(d);
   U rem=(U)1<<k,magic=0;
   for(int bit=0;bit<64;bit++){rem<<=1;magic<<=1;if(rem>=d){rem-=d;magic++;}}
   magic++;
   EMIT("\x49\x89\xc3\x49\xba");emitBytes(g,&magic,8);
   EMIT("\x49\xf7\xea\x4c\x01\xda\x48\xc1\xfa");emitBytes(g,&k,1);
   EMIT("\x4c\x89\xd8\x48\xc1\xe8\x3f\x48\x01\xd0");
   if(*op=='%'){
    EMIT("\x49\xba");emitBytes(g,&d,8);
    EMIT("\x49\x0f\xaf\xc2\x49\x29\xc3\x4c\x89\xd8");
   }
   return !g->bad;
  }
  EMIT("\x49\xba");emitBytes(g,&v.i,8);
  EMIT("\x48\x99\x49\xf7\xfa");
  if(*op=='%'){EMIT("\x48\x89\xd0");}return 1;
 }
 // Select immediate and register operands before falling back to stack temporaries.
 if(code[t.b].op==NUM){
  V rhs=eval(t.b);
  if(rhs.t==INT&&rhs.i>=INT32_MIN&&rhs.i<=INT32_MAX){
   int imm=(int)rhs.i;
   if(eq(op,"+")){EMIT("\x48\x05");emitBytes(g,&imm,4);return !g->bad;}
   if(eq(op,"-")){EMIT("\x48\x2d");emitBytes(g,&imm,4);return !g->bad;}
   if(eq(op,"*")){EMIT("\x48\x69\xc0");emitBytes(g,&imm,4);return !g->bad;}
  }
 }
 if(param<=0&&code[t.b].op==REF){
  int key=code[t.b].key;
  if(key==g->index||key==g->total){
   unsigned char src=key==g->index?0xc0:0xc8;
   if(eq(op,"+")||eq(op,"-")){
    if(*op=='+'){EMIT("\x4c\x01");}else{EMIT("\x4c\x29");}
    emitBytes(g,&src,1);return !g->bad;
   }
  }
 }
 EMIT("\x50");
 if(!kernelExpr(g,t.b,param,arg,d+1))return 0;
 EMIT("\x49\x5b");
 if(eq(op,"+")){EMIT("\x4c\x01\xd8");}
 else if(eq(op,"*")){EMIT("\x49\x0f\xaf\xc3");}
 else if(eq(op,"-")){EMIT("\x49\x29\xc3\x4c\x89\xd8");}
 else return 0;
 return !g->bad;
}
static void*publishCode(Kernel*g){
#ifndef __x86_64__
 fail("Cannot execute an x64 kernel on this CPU");
#endif
 size_t n=g->len;
#ifdef KWIN
 H p=VirtualAlloc(0,n,0x3000,4);if(!p)return 0;
 memcpy(p,g->buf,n);unsigned old;
 if(!VirtualProtect(p,n,32,&old)||!FlushInstructionCache((H)(intptr_t)-1,p,n)){VirtualFree(p,0,0x8000);return 0;}
#else
 void*p=mmap(0,n,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_PRIVATE,-1,0);
 if(p==MAP_FAILED)return 0;memcpy(p,g->buf,n);
 if(mprotect(p,n,PROT_READ|PROT_EXEC)){munmap(p,n);return 0;}
#endif
 return p;
}
static int runKernel(Kernel*g,I i,I end,I*value){
 void*p=publishCode(g);if(!p)return 0;
 *value=((I(*)(I,I,I))p)(i,end,*value);
#ifdef KWIN
 VirtualFree(p,0,0x8000);
#else
 munmap(p,g->len);
#endif
 return 1;
}
static int nativeRange(Inst t,Inst set,I i,I end,I*value){
 Kernel temp={.index=t.key,.total=code[set.a].key},*g=&temp;
 EMIT("\xf3\x0f\x1e\xfa");
#ifdef KWIN
 EMIT("\x4d\x89\xc1\x49\x89\xc8\x48\x89\xd1");
#else
 EMIT("\x49\x89\xf8\x48\x89\xf1\x49\x89\xd1");
#endif
 int start=g->len;
 if(!kernelExpr(g,set.b,0,0,0))return 0;
 switch(*sym[set.key]){
 case '+':EMIT("\x49\x01\xc1");break;
 case '-':EMIT("\x49\x29\xc1");break;
 case '*':EMIT("\x4c\x0f\xaf\xc8");break;
 case '=':EMIT("\x49\x89\xc1");break;
 default:return 0;
 }
 EMIT("\x49\xff\xc0\x49\x39\xc8\x0f\x8c");
 int rel=start-g->len-4;emitBytes(g,&rel,4);
 EMIT("\x4c\x89\xc8\xc3");
 return !g->bad&&runKernel(g,i,end,value);
}
#endif
#include "parallel.h"
static int joinParallel(Object*o){Future*f=lookupFuture(o);if(!f)return 0;finishWorker(f);return 1;}
#include "scalar.h"
#undef EMIT
static int fastLoop(Inst t,V a,I i,I end){
 if(!t.key||i>=end||(U)end-(U)i<512)return 0;
 Inst set=code[code[t.c].a];if(set.op!=SET||set.next||code[set.a].op!=REF)return 0;
 int key=code[set.a].key;if(key==t.key)return 0;
 Var*v=find(key);if(!v||v->mode!=1||v->formula||v->val.t!=INT)return 0;
 if(eq(sym[t.key],"true")||eq(sym[t.key],"false")||eq(sym[t.key],"null")||eq(sym[key],"true")||eq(sym[key],"false")||eq(sym[key],"null"))return 0;
 if(!t.b&&eq(sym[set.key],"+=")&&code[set.b].op==REF&&code[set.b].key==t.key){
  U sum=v->val.i;for(int j=0;j<a.o->n;j++){V item=a.o->v[j];if(item.t!=INT)return 0;sum+=item.i;}
  v->val.i=(I)sum;return 1;
 }
#if defined(__x86_64__)
 if(t.b&&!nojit)return nativeRange(t,set,i,end,&v->val.i);
#endif
 return 0;
}
