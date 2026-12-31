#include "base.h"
#define ABI __attribute__((ms_abi))
#define LIMIT (8*1024*1024)
static void die(S s){puts(s);fflush(0);exit(70);}
#include "heap.h"
static V string(S s){size_t n=strlen(s);V v=value(0,n,n);memcpy(v->text,s,n);return v;}
static V num(I i){V v=value(1,i,32);snprintf(v->text,32,FMT,i);return v;}
static V flag(int b){V v=string(b?"true":"false");v->kind=2;v->n=!!b;return v;}
static I integer(V v){if(!v||v->kind!=1)die("Klyx: expected int");return v->n;}
#define FN(n) static V ABI f_##n(V a,V b,V c)
#include "decimal.h"
#define A a->text
#define B b->text
#define C c->text
static void markJobs(void);
FN(sweep){
 Context*h=ctx();
 if(!h->active&&h->bytes<h->threshold)return 0;
 for(int i=0;i<256;i++)markValue(h->slots[i]);
 // Preserve the caller's evaluation stack and objects reachable from it.
 for(V v=h->boundary;v;v=v->next)markValue(v);
 traceHeap();markJobs();traceHeap();
 V*p=&h->first;while(*p){V v=*p;if(v->mark){v->mark=0;p=&v->next;}else{
 *p=v->next;releaseValue(v);}}
 h->threshold=h->bytes+262144+h->bytes/2;
 if(h->threshold>120*1024*1024)h->threshold=120*1024*1024;
 return 0;
}
FN(lit){return string((S)a);}
FN(number){return num((I)a);}
FN(boolean){return flag(a!=0);}
FN(str){return string(A);}
FN(add){
 if(numeric(a)&&numeric(b)&&(a->kind==7||b->kind==7))return real130(decimal(a)+decimal(b));
 if(a->kind&&b->kind)return num((U)integer(a)+integer(b));
 size_t n=strlen(A)+strlen(B);V v=value(0,n,n);strcpy(v->text,A);strcat(v->text,B);return v;
}
FN(sub){if(a->kind==7||b->kind==7)return real130(decimal(a)-decimal(b));return num((U)integer(a)-integer(b));}
FN(mul){if(a->kind==7||b->kind==7)return real130(decimal(a)*decimal(b));return num((U)integer(a)*integer(b));}
FN(less){if(a->kind==7||b->kind==7)return flag(decimal(a)<decimal(b));return flag(integer(a)<integer(b));}
FN(equal){if(numeric(a)&&numeric(b)&&(a->kind==7||b->kind==7))return flag(decimal(a)==decimal(b));if(a->kind==6)return flag(b->kind==6);return flag(a->kind>=3?a==b:(a->kind==b->kind&&!strcmp(A,B)));}
FN(truthy){return (V)(U)(a->n!=0);}
FN(negate){return flag(!a->n);}
FN(write){printf("%s",A);fflush(0);return 0;}
FN(len){return num(a->kind==4||a->kind==5?a->n:(I)strlen(A));}
static int continuation(char x){return (x&192)==128;}
static S advance(S s,I n){if(n<0)die("Klyx: negative substring");while(*s&&n--){s++;while(continuation(*s))s++;}return s;}
FN(chars){I n=0;for(S p=A;*p;p++)if(!continuation(*p))n++;return num(n);}
FN(substr){S p=advance(A,integer(b)),q=advance(p,integer(c));V v=value(0,q-p,q-p);memcpy(v->text,p,q-p);return v;}
FN(contains){return flag(strstr(A,B)!=0);}
FN(find){S p=strstr(A,B);if(!p)return num(-1);I n=0;for(S q=A;q<p;q++)if(!continuation(*q))n++;return num(n);}
FN(repeatText){I n=integer(b);size_t l=strlen(A);if(!l)return string("");if(n<0||n>LIMIT/l)die("Klyx: repeat count");V v=value(0,l*n,l*n);for(I i=0;i<n;i++)memcpy(v->text+i*l,A,l);return v;}
FN(replace){
 size_t x=strlen(B),y=strlen(C),n=strlen(A);if(!x)return string(A);
 for(S p=A;(p=strstr(p,B));p+=x){n=n-x+y;if(n>LIMIT)die("Klyx: replace size");}
 V v=value(0,n,n);S d=v->text,s=A,p;while((p=strstr(s,B))){memcpy(d,s,p-s);d+=p-s;memcpy(d,C,y);d+=y;s=p+x;}strcpy(d,s);return v;
}
static V casing(S s,int lower){V v=string(s);int start=lower?'A':'a';for(S p=v->text;*p;p++)if(*p>=start&&*p<start+26)*p+=lower?32:-32;return v;}
FN(upper){return casing(A,0);}
FN(lower){return casing(A,1);}
FN(trim){S s=A;while(*s&&(unsigned char)*s<=32)s++;size_t n=strlen(s);while(n&&(unsigned char)s[n-1]<=32)n--;V v=value(0,n,n);memcpy(v->text,s,n);return v;}
FN(input){f_write(a,0,0);S s=malloc(65537);if(!s)die("input");int n=0,i;while((i=getchar())>=0&&i!='\n'){if(!i||n==65536)die("input too long or NUL");if(i!='\r')s[n++]=i;}s[n]=0;V v=string(s);free(s);return v;}
#undef A
#undef B
#undef C
#include "collections.h"
typedef I(ABI *IntegerKernel)(I);
FN(kernel){return num(((IntegerKernel)a)(integer(b)));}
FN(exitCode){return (V)(U)(a&&a->kind==1?a->n:0);}
static void*api[128];
typedef V(ABI *Native)(void**,V*);
static V invoke(Native fn,V args){
 Context*h=ctx();if(++h->depth>96||args->kind!=4||args->n>32)die("Klyx: call depth or argument limit");
 V*old=h->slots,bound=h->boundary;h->boundary=h->first;
 h->slots=calloc(256,sizeof(V));if(!h->slots)die("frame allocation");
 if(args->n)memcpy(h->slots,args->items,args->n*sizeof(V));
 V result=fn(api,h->slots);free(h->slots);
 h->slots=old;h->boundary=bound;h->depth--;return result;
}
FN(invoke){return invoke((Native)a,b);}
FN(unpackSize){if(a->kind!=4||a->n!=integer(b))die("unpack: list length mismatch");return a;}
FN(optional){if(a->kind==6)return a;int i=lookup(a,b);return i<0?f_noValue(0,0,0):a->items[i];}
FN(present){return (V)(U)(a->kind!=6);}
FN(transform){
 if(a->kind!=4)die("expected list");I mode=integer(c),count=a->n;
 V args=f_listNew(0,0,0),out=f_listNew(0,0,0);f_push(args,a,0);
 for(I i=0;i<count;i++){
 V item=a->items[i];args->items[0]=item;V r=invoke((Native)b,args);
 if(!mode)f_push(out,r,0);
 else if(r->kind!=2)die("expected bool predicate");
 else if(mode==1){if(r->n)f_push(out,item,0);}
 else if((mode==2)==!!r->n)return r;
 }
 return mode>=2?flag(mode==3):out;
}
#include "gui.h"
#include "form.h"
#include "data.h"
#include "jobs.h"
#include "localnet.h"
#include "std140.h"
#include "editor140.h"
#include "web140.h"
#include "debug140.h"
static void close130(void){
 process130();drain();report140();while(ctx()->first){V v=ctx()->first;ctx()->first=v->next;releaseValue(v);}
}
static void*api[128]={
#define X(n,k) f_##n,
#include "api.def"
#undef X
};
extern int ABI kxentry(void**,V*);
__asm__(".text\n.balign 16\n.globl kxentry\nkxentry:\n.byte 49,192,195\n.ascii \"KLYX127NATIVE\"\n.zero 262128\n");
#ifdef KWIN
void start(void){tlsIndex=TlsAlloc();if(tlsIndex==~0u)ExitProcess(70);setctx(&mainContext);mainContext.slots=mainRoots;SetConsoleOutputCP(65001);SetConsoleCP(65001);int result=kxentry(api,mainRoots);close130();fflush(0);ExitProcess(result);}
#else
int main(){setctx(&mainContext);mainContext.slots=mainRoots;curl_global_init(CURL_GLOBAL_DEFAULT);int rc=kxentry(api,mainRoots);close130();curl_global_cleanup();return rc;}
#endif
