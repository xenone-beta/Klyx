// Runtime allocations are collected between events, outside the evaluator.
typedef struct Mem{struct Mem *next;void *p;int mark;}Mem;
static Mem *heap[4096];static int tracking;static size_t allocated;
static int bucket(void*p){return ((uintptr_t)p>>4)&4095;}
static void track(void*p){if(!tracking||!p)return;int h=bucket(p);Mem*m=malloc(sizeof(Mem));if(!m)exit(90);*m=(Mem){heap[h],p,0};heap[h]=m;}
static int untrack(void*p){
 if(!tracking||!p)return 0;
 for(Mem**m=&heap[bucket(p)];*m;m=&(*m)->next)if((*m)->p==p){Mem*e=*m;*m=e->next;free(e);return 1;}return 0;
}
static void release(void*p){untrack(p);free(p);}
static void *resize(void*p,size_t n){int t=untrack(p)||!p;void*r=realloc(p,n);if(!r)exit(90);if(t){track(r);allocated+=n;}return r;}
static int mark(void*p){
 if(!p)return 0;for(Mem*m=heap[bucket(p)];m;m=m->next)if(m->p==p){int old=m->mark;m->mark=1;return !old;}return 0;
}
static void sweep(void){
 for(int i=0;i<4096;i++){Mem**m=&heap[i];while(*m){Mem*e=*m;if(!e->mark){*m=e->next;free(e->p);free(e);}else{e->mark=0;m=&e->next;}}}allocated=0;
}
static inline void rawFree(void*p){free(p);}
#define free release
#define realloc resize
