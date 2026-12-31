#ifdef KWIN
extern H CreateThread(H,size_t,unsigned(*)(H),H,unsigned,unsigned*);
extern unsigned WaitForSingleObject(H,unsigned);
extern int CloseHandle(H);
typedef H Thread;
extern H WinHttpOpen(W*,int,W*,W*,int),WinHttpConnect(H,W*,int,int),WinHttpOpenRequest(H,W*,W*,W*,W*,W**,int);
extern int WinHttpSendRequest(H,W*,int,H,int,int,U),WinHttpReceiveResponse(H,H),WinHttpReadData(H,H,int,int*),WinHttpCloseHandle(H),WinHttpQueryHeaders(H,int,W*,H,int*,int*),WinHttpSetTimeouts(H,int,int,int,int),WinHttpSetOption(H,int,H,int);
#else
#include <pthread.h>
#include <curl/curl.h>
typedef pthread_t Thread;
#endif
typedef struct Job {I deadline;Native observer,callback;V argv[32],reply;int argc;Thread thread;V owner,result;S url,post,buf;int delay,status,done,joined;size_t n;} Job;
#define JOBS140 512
static Job mainJobs[JOBS140];
static I ticks(void);
static int completed(Job*j){
 if(j->deadline)return ticks()>=j->deadline;
 return __atomic_load_n(&j->done,__ATOMIC_ACQUIRE);
}
static Job*getJobs(void){return ctx()->tasks?ctx()->tasks:mainJobs;}
#define jobs (getJobs())
static void runWorker(Job*);

static int chunk(Job*j,S p,size_t n){
 if(n>LIMIT-j->n)return 0;for(size_t i=0;i<n;i++)if(!p[i])return 0;
 S s=realloc(j->buf,j->n+n+1);if(!s)return 0;j->buf=s;memcpy(s+j->n,p,n);j->n+=n;s[j->n]=0;return 1;
}
#ifndef KWIN
static size_t receiveData(char*p,size_t z,size_t n,void*q){return chunk(q,p,z*n)?z*n:0;}
static void request(Job*j){
 CURL*h=curl_easy_init();if(!h)return;
 curl_easy_setopt(h,CURLOPT_URL,j->url);curl_easy_setopt(h,CURLOPT_TIMEOUT,20L);curl_easy_setopt(h,CURLOPT_NOSIGNAL,1L);
 curl_easy_setopt(h,CURLOPT_WRITEFUNCTION,receiveData);curl_easy_setopt(h,CURLOPT_WRITEDATA,j);
 if(j->post)curl_easy_setopt(h,CURLOPT_POSTFIELDS,j->post);
 long status=0;if(!curl_easy_perform(h))curl_easy_getinfo(h,CURLINFO_RESPONSE_CODE,&status);
 j->status=status;curl_easy_cleanup(h);
}
static void*work(void*p){
 Job*j=p;if(j->callback)runWorker(j);else if(j->url)request(j);else usleep(j->delay*1000u);
#else
static void request(Job*j){
 int secure=!strncmp(j->url,"https://",8);
 S host=j->url+(secure?8:7),slash=strchr(host,'/');W*path=wstr(slash?slash:"/");if(slash)*slash=0;
 S port=strchr(host,':');if(port)*port++=0;W*name=wstr(host);
 H s=WinHttpOpen(L"Klyx/1.4.0",0,0,0,0),server=0,r=0;
 if(s){WinHttpSetTimeouts(s,5000,5000,10000,20000);server=WinHttpConnect(s,name,port?(int)strtoll(port,0,10):secure?443:80,0);}
 if(server)r=WinHttpOpenRequest(server,j->post?L"POST":L"GET",path,0,0,0,secure?8388608:0);
 int n=j->post?strlen(j->post):0,status=0,size=4,policy=0;
 if(r&&WinHttpSetOption(r,88,&policy,4)&&WinHttpSendRequest(r,j->post?L"Content-Type: application/x-www-form-urlencoded\r\n":0,j->post?-1:0,j->post,n,n,0)&&WinHttpReceiveResponse(r,0)&&WinHttpQueryHeaders(r,19|0x20000000,0,&status,&size,0)){
 S buf=malloc(16384);int got;
 while(buf&&WinHttpReadData(r,buf,16384,&got)){if(!got){j->status=status;break;}if(!chunk(j,buf,got))break;}free(buf);}
 if(r)WinHttpCloseHandle(r);if(server)WinHttpCloseHandle(server);if(s)WinHttpCloseHandle(s);free(name);free(path);
}
static unsigned work(void*p){
 Job*j=p;if(j->callback)runWorker(j);else if(j->url)request(j);else Sleep(j->delay);
#endif
 __atomic_store_n(&j->done,1,__ATOMIC_RELEASE);return 0;
}
static S copyText(S s){S r=malloc(strlen(s)+1);if(!r)die("task memory");return strcpy(r,s);}
static Job*task(V a){if(a->kind!=3||a->n<0||a->n>=JOBS140||jobs[a->n].owner!=a)die("Klyx: expected task");return jobs+a->n;}
static void finish(Job*j){
 if(j->joined)return;
#ifdef KWIN
 WaitForSingleObject(j->thread,~0u);CloseHandle(j->thread);
#else
 pthread_join(j->thread,0);
#endif
 j->joined=1;
}
static void freeCopy(V v){if(!v)return;if(v->kind==5){for(int i=0;i<v->n;i++){freeCopy(v->keys[i]);freeCopy(v->items[i]);}free(v->keys);free(v->items);}if(v->kind==4){for(int i=0;i<v->n;i++)freeCopy(v->items[i]);free(v->items);}free(v);}
static void dispose(Job*j){
 ctx()->active--;
 finish(j);free(j->url);free(j->post);free(j->buf);
 for(int i=0;i<j->argc;i++)freeCopy(j->argv[i]);
 freeCopy(j->reply);memset(j,0,sizeof *j);
}
// Snapshot scalar values and lists without sharing any VM/heap pointers.
static V snapshot(V a,int depth,size_t*left){
 if(depth>24||(a->kind>2&&a->kind!=4&&a->kind!=5&&a->kind!=6&&a->kind!=7))die("async: expected scalar or acyclic list");
 size_t n=sizeof(Value)+strlen(a->text)+1;
 size_t z=n+(a->kind==4?a->n*sizeof(V):a->kind==5?2*a->n*sizeof(V):0);if(z>*left)die("async: message limit 8 MiB");*left-=z;
 V v=calloc(1,n);if(!v)die("worker memory");
 v->real=a->real;v->n=a->n;v->kind=a->kind;strcpy(v->text,a->text);
 if(a->kind==5&&a->n){
 v->items=calloc(a->n,sizeof(V));v->keys=calloc(a->n,sizeof(V));if(!v->keys||!v->items)die("worker map");
 for(int i=0;i<a->n;i++){v->items[i]=snapshot(a->items[i],depth+1,left);v->keys[i]=snapshot(a->keys[i],depth+1,left);}}
 if(a->kind==4&&a->n){v->items=calloc(a->n,sizeof(V));if(!v->items)die("worker list");
 for(int i=0;i<a->n;i++)v->items[i]=snapshot(a->items[i],depth+1,left);}
 return v;
}
static V adopt(V v){
 if(v->kind==5){V out=f_mapNew(0,0,0);for(int i=0;i<v->n;i++)f_storeItem(out,adopt(v->keys[i]),adopt(v->items[i]));return out;}
 if(v->kind==4){V out=f_listNew(0,0,0);for(int i=0;i<v->n;i++)f_push(out,adopt(v->items[i]),0);return out;}
 V copy=string(v->text);copy->kind=v->kind;copy->n=v->n;copy->real=v->real;return copy;
}
static void idle130(void){
#ifdef KWIN
 Sleep(1);
#else
 usleep(1000);
#endif
}
static int poll130(void){
 for(int i=0;i<JOBS140;i++){
 Job*j=jobs+i;
 if(!j->observer||!completed(j))continue;
 Native fn=j->observer;j->observer=0;
 V args=f_listNew(0,0,0);f_push(args,j->owner,0);invoke(fn,args);return 1;
 }
 return 0;
}
static void process130(void){
 for(;;){
 int pending=0;for(int i=0;i<JOBS140;i++)if(jobs[i].observer)pending++;
 if(!pending)break;
 if(poll130())f_sweep(0,0,0);else idle130();
 }}
FN(poll){return flag(poll130());}
FN(observe){Job*j=task(a);if(j->observer||ctx()->worker)die("onComplete: one main-thread callback per task");j->observer=(Native)b;return a;}
static void wait130(Job*j){
 while(!completed(j)){if(!poll130())idle130();}
 finish(j);
}
static void drain(void){for(int i=0;i<JOBS140;i++)if(jobs[i].owner)dispose(jobs+i);}
static void runWorker(Job*j){
 Context worker={.worker=1};worker.tasks=calloc(JOBS140,sizeof(Job));if(!worker.tasks)die("task allocation");
 setctx(&worker);
 V args=f_listNew(0,0,0);for(int i=0;i<j->argc;i++)f_push(args,adopt(j->argv[i]),0);
 V result=invoke(j->callback,args);
 size_t left=LIMIT;j->reply=snapshot(result,0,&left);drain();
 while(worker.first){V v=worker.first;worker.first=v->next;releaseValue(v);}free(worker.tasks);
}
static void markJobs(void){
 for(int i=0;i<JOBS140;i++){Job*j=jobs+i;if(!j->owner)continue;
 if(!j->observer&&!j->owner->mark&&completed(j)){
 dispose(j);
 }else{j->owner->mark=1;markValue(j->result);}}
}
static V launchFull(S url,S post,I delay,Native callback,V args){
 if(delay<0||delay>3600000)die("Klyx: invalid delay");
 if(url&&strncmp(url,"https://",8)&&strncmp(url,"http://",7))die("Klyx: HTTP(S) URL required");
 int i=0;while(i<JOBS140&&jobs[i].owner)i++;if(i==JOBS140)die("Klyx: 512 active tasks");
 if(callback||url){int threads=0;for(int k=0;k<JOBS140;k++)if(jobs[k].owner&&!jobs[k].deadline&&!jobs[k].joined)threads++;
 if(threads>=32)die("Klyx: 32 worker limit");}
 Job*j=jobs+i;ctx()->active++;j->owner=num(i);j->owner->kind=3;j->delay=delay;
 if(!callback&&!url){j->deadline=ticks()+delay;j->joined=1;return j->owner;}
 if(callback){
 if(ctx()->worker||args->kind!=4||args->n>32)die("Klyx: nested worker or argument limit");
 size_t left=LIMIT;j->callback=callback;j->argc=args->n;for(int k=0;k<j->argc;k++)j->argv[k]=snapshot(args->items[k],0,&left);
 }
 if(url)j->url=copyText(url);if(post)j->post=copyText(post);
#ifdef KWIN
 if(!(j->thread=CreateThread(0,0,work,j,0,0)))die("thread creation");
#else
 if(pthread_create(&j->thread,0,work,j))die("thread creation");
#endif
 return j->owner;
}
static V launch(S url,S post,I delay){return launchFull(url,post,delay,0,0);}
FN(dispatch){return launchFull(0,0,0,(Native)a,b);}
FN(httpGetAsync){return launch(a->text,0,0);}
FN(httpPostAsync){return launch(a->text,b->text,0);}
FN(delay){return launch(0,0,integer(a));}
FN(ready){Job*j=task(a);return flag(completed(j));}
FN(wait){Job*j=task(a);wait130(j);if(!j->result)j->result=j->callback?adopt(j->reply):j->url?string(j->status&&j->buf?j->buf:""):flag(1);return j->result;}
FN(status){Job*j=task(a);wait130(j);return num(j->status);}
FN(httpGet){return f_wait(launch(a->text,0,0),0,0);}
FN(httpPost){return f_wait(launch(a->text,b->text,0),0,0);}
FN(awaitAll){
 if(a->kind!=4)die("awaitAll expects list");V out=f_listNew(0,0,0);
 for(int i=0;i<a->n;i++)f_push(out,f_wait(a->items[i],0,0),0);return out;
}
static I ticks(void){
#ifdef KWIN
 return GetTickCount64();
#else
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (I)t.tv_sec*1000+t.tv_nsec/1000000;
#endif
}
FN(awaitAny){
 if(a->kind!=4||!a->n)die("awaitAny expects nonempty list");I start=ticks(),limit=integer(b);
 for(;;){
 for(int i=0;i<a->n;i++){
 Job*j=task(a->items[i]);if(completed(j))return num(i);}
 if(limit>=0&&ticks()-start>=limit)return num(-1);if(poll130())continue;
#ifdef KWIN
 Sleep(1);
#else
 usleep(1000);
#endif
 }
}
