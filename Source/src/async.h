// Workers own only plain buffers. All VM objects and callbacks stay on the
// main thread. The OS thread handle synchronizes result publication.
#ifdef KWIN
extern H CreateThread(H,size_t,unsigned(*)(H),H,unsigned,unsigned*);
extern unsigned WaitForSingleObject(H,unsigned);
extern int CloseHandle(H);
typedef struct {
 H thread;W *host,*resource;int port,secure,status,ok;
 V complete,progress;unsigned length,reported;S body;
} Fetch;
static Fetch requests[12];
static unsigned requestWorker(H data){
 Fetch *job=data;
 H session=WinHttpOpen(L"Klyx/1.4.0",0,0,0,0);
 H server=session?WinHttpConnect(session,job->host,job->port,0):0;
 H req=server?WinHttpOpenRequest(server,L"GET",job->resource,0,0,0,job->secure?8388608:0):0;
 int size=4;
 if(req&&WinHttpSendRequest(req,0,0,0,0,0,0)&&WinHttpReceiveResponse(req,0)&&WinHttpQueryHeaders(req,19|0x20000000,0,&job->status,&size,0)){
  unsigned cap=65536,used=0;
  S body=malloc(cap+1);
  while(body){
   if(used==cap){
    if(cap>=16777216)break;
    S next=malloc(2*cap+1);if(!next)break;
    memcpy(next,body,used);rawFree(body);body=next;cap*=2;
   }
   int got=0;if(!WinHttpReadData(req,body+used,cap-used,&got))break;
   if(!got){body[used]=0;job->body=body;job->ok=job->status>=200&&job->status<300;body=0;break;}
   used+=got;__atomic_store_n(&job->length,used,__ATOMIC_RELEASE);
  }
  rawFree(body);
 }
 if(req)WinHttpCloseHandle(req);if(server)WinHttpCloseHandle(server);if(session)WinHttpCloseHandle(session);
 return 0;
}
static V fetchAsync(V*a,int n){
 if(n<2||a[0].t!=TEXT||a[1].t!=FN||(n>2&&a[2].t!=FN))fail("http.getAsync(url, callback[, progress])");
 int i=0;while(i<12&&requests[i].thread)i++;if(i==12)fail("HTTP queue full");
 S url=a[0].s;int secure=!strncmp(url,"https://",8);if(!secure&&strncmp(url,"http://",7))fail("HTTP(S) required");
 S host=dupstr(url+(secure?8:7)),slash=strchr(host,'/'),path=slash?dupstr(slash):"/";if(slash)*slash=0;
 S port=strchr(host,':');if(port)*port++=0;
 I number=port?strtoll(port,0,10):secure?443:80;
 if(!*host||number<1||number>65535)fail("Invalid host or port");
 Fetch*j=requests+i;
 *j=(Fetch){.host=wide(host),.resource=wide(path),.port=number,.secure=secure,.complete=a[1],.progress=n>2?a[2]:nil};
 untrack(j->host);untrack(j->resource);
 j->thread=CreateThread(0,0,requestWorker,j,0,0);
 if(!j->thread){free(j->host);free(j->resource);fail("CreateThread failed");}
 return integer(i);
}
static int pollRequests(void){
 int live=0;
 for(int i=0;i<12;i++){
  Fetch*j=requests+i;if(!j->thread)continue;live=1;
  int done=WaitForSingleObject(j->thread,0)==0;
  unsigned size=__atomic_load_n(&j->length,__ATOMIC_ACQUIRE);
  if(j->progress.t==FN&&size!=j->reported){
   j->reported=size;V value=integer(size);call(j->progress,&value,1,0,nil);
  }
  if(!done)continue;
  V fn=j->complete,r=object(OBJ);
  put(r,"ok",boolean(j->ok));put(r,"status",integer(j->status));put(r,"bytes",integer(size));
  put(r,"body",j->body?text(dupstr(j->body)):nil);
  CloseHandle(j->thread);free(j->host);free(j->resource);free(j->body);*j=(Fetch){0};
  call(fn,&r,1,0,nil);
 }
 return live;
}
#else
static int pollRequests(void){return 0;}
static V fetchAsync(V*a,int n){fail("WinHTTP requires Windows");return nil;}
#endif
