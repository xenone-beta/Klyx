// Linux VM: optional libcurl. Initialize the library before creating threads.
// The workers only own C buffers. VM values never leave the event thread.
typedef struct {
 void *lib,*(*init)(void);
 int (*global)(long),(*set)(void*,int,...),(*perform)(void*),(*info)(void*,int,...);
 void (*cleanup)(void*);
} HttpAPI150;
static HttpAPI150 http150;
static void ensureHttp150(S url){
 if(strncmp(url,"https://",8)&&strncmp(url,"http://",7))fail("HTTP(S) URL required");
 if(http150.lib)return;
 void*h=dlopen("libcurl.so.4",RTLD_NOW|RTLD_LOCAL);
 if(!h)fail("HTTP requires libcurl.so.4");
 HttpAPI150 api={h,dlsym(h,"curl_easy_init"),dlsym(h,"curl_global_init"),dlsym(h,"curl_easy_setopt"),dlsym(h,"curl_easy_perform"),dlsym(h,"curl_easy_getinfo"),dlsym(h,"curl_easy_cleanup")};
 if(!api.init||!api.global||!api.set||!api.perform||!api.info||!api.cleanup||api.global(3L)){
  dlclose(h);fail("Cannot initialize libcurl");
 }
 http150=api;
}
typedef struct {
 pthread_t worker;
 int active,done,ok;
 long status;
 size_t capacity,length,reported;
 S url,body;
 V complete,progress;
} Request150;
static Request150 httpQueue150[12];
static size_t receive150(char*data,size_t size,size_t count,void*context){
 Request150*j=context;
 size_t used=__atomic_load_n(&j->length,__ATOMIC_RELAXED);
 if(!size||count>(16777216-used)/size)return 0;
 size_t n=size*count;
 if(used+n>j->capacity){
  size_t cap=j->capacity?j->capacity:4096;
  while(cap<used+n)cap*=2;
  S next=malloc(cap+1);if(!next)return 0;
  if(used)memcpy(next,j->body,used);
  rawFree(j->body);j->body=next;j->capacity=cap;
 }
 if(n){memcpy(j->body+used,data,n);j->body[used+n]=0;}
 __atomic_store_n(&j->length,used+n,__ATOMIC_RELEASE);return n;
}
static void*request150(void*context){
 Request150*j=context;void*c=http150.init();
 if(c){
  // CURLOPT_URL, WRITEFUNCTION, WRITEDATA, NOSIGNAL, TIMEOUT, FAILONERROR off.
  int bad=http150.set(c,10002,j->url)||http150.set(c,20011,receive150)||
   http150.set(c,10001,j)||http150.set(c,99,1L)||http150.set(c,13,20L)||
   http150.perform(c)||http150.info(c,0x200002,&j->status);
  http150.cleanup(c);j->ok=!bad&&j->status>=200&&j->status<300;
  if(bad){rawFree(j->body);j->body=0;}
 }
 __atomic_store_n(&j->done,1,__ATOMIC_RELEASE);return 0;
}
static V download(S url,S path){
 ensureHttp150(url);Request150 req={.url=url};request150(&req);
 if(!req.ok){rawFree(req.body);fail(cat("HTTP error ",str(integer(req.status))));}
 S data=req.body?req.body:"";
 if(path){
  int ok=writef(path,data,req.length);rawFree(req.body);
  if(!ok)fail("Download failed");return integer(req.length);
 }
 if(strlen(data)!=req.length){rawFree(req.body);fail("Binary response: use download");}
 if(req.body)track(req.body);return text(data);
}
static V fetchAsync(V*a,int n){
 if(n<2||n>3||a[0].t!=TEXT||a[1].t!=FN||(n==3&&a[2].t!=FN))fail("http.getAsync(url, callback[, progress])");
 ensureHttp150(a[0].s);
 int i=0;while(i<12&&httpQueue150[i].active)i++;if(i==12)fail("HTTP queue full");
 Request150*j=httpQueue150+i;
 *j=(Request150){.active=1,.url=dupstr(a[0].s),.complete=a[1],.progress=n==3?a[2]:nil};
 untrack(j->url);
 if(pthread_create(&j->worker,0,request150,j)){
  rawFree(j->url);j->active=0;fail("Cannot create HTTP thread");
 }
 return integer(i);
}
static int pollRequests(void){
 int live=0;
 for(int i=0;i<12;i++){
  Request150*j=httpQueue150+i;if(!j->active)continue;
  live=1;int done=__atomic_load_n(&j->done,__ATOMIC_ACQUIRE);
  size_t size=__atomic_load_n(&j->length,__ATOMIC_ACQUIRE);
  if(j->progress.t==FN&&size!=j->reported){
   j->reported=size;V amount=integer(size);call(j->progress,&amount,1,0,nil);
  }
  if(!done)continue;
  pthread_join(j->worker,0);
  V cb=j->complete,r=object(OBJ);
  int binary=j->body&&strlen(j->body)!=size;
  put(r,"ok",boolean(j->ok&&!binary));put(r,"status",integer(j->status));put(r,"bytes",integer(size));
  put(r,"body",binary||(!j->body&&!j->ok)?nil:text(j->body?dupstr(j->body):""));
  rawFree(j->url);rawFree(j->body);*j=(Request150){0};
  call(cb,&r,1,0,nil);
 }
 return live;
}
