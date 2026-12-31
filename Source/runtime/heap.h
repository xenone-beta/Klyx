// A context owns a heap and 32 task handles. Workers never share mutable values.
typedef struct Value *V;
typedef struct Value {
 V next,gray; V *items,*keys; size_t bytes; I n;
 double real;
 int kind,mark,capacity,frozen; char text[];
} Value;
typedef struct Context {
 V first,*slots,boundary,gray; size_t bytes,threshold;
 int depth,worker,active; void *tasks;
} Context;
static Context mainContext;static V mainRoots[256];
#ifdef KWIN
extern unsigned TlsAlloc(void);
extern H TlsGetValue(unsigned);
extern int TlsSetValue(unsigned,H);
static unsigned tlsIndex;
static Context*ctx(void){return TlsGetValue(tlsIndex);}
static void setctx(Context*h){if(!TlsSetValue(tlsIndex,h))die("Klyx TLS");}
#else
static _Thread_local Context*localHeap;
static Context*ctx(void){return localHeap;}
static void setctx(Context*h){localHeap=h;}
#endif
static void budget(size_t n){
 if(n>128u*1024*1024-ctx()->bytes)die("Klyx: heap limit 128 MiB");
 ctx()->bytes+=n;
}
static V value(int kind,I n,size_t len){
 if(len>LIMIT)die("Klyx: text allocation limit");
 size_t z=sizeof(Value)+len+1;budget(z);
 V v=calloc(1,z);if(!v)die("Klyx: allocation failed");
 v->bytes=z;v->kind=kind;v->n=n;v->next=ctx()->first;ctx()->first=v;return v;
}
static void markValue(V v){
 if(!v||v->mark)return;
 v->mark=1;v->gray=ctx()->gray;ctx()->gray=v;
}
static void traceHeap(void){
 Context*h=ctx();
 while(h->gray){
 V v=h->gray;h->gray=v->gray;
 if(v->kind==4||v->kind==5)for(I i=0;i<v->n;i++){
 markValue(v->items[i]);if(v->keys)markValue(v->keys[i]);
 }}
}
static void releaseValue(V v){ctx()->bytes-=v->bytes;free(v->items);free(v->keys);free(v);}
