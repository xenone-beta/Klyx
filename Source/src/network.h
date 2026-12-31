#ifdef KWIN
typedef U Sock;
extern int setsockopt(Sock,int,int,void*,int);
extern int WSAStartup(int,void*),closesocket(Sock),bindsocket(Sock,void*,int) __asm__("bind"),listen(Sock,int),recv(Sock,S,int,int),send(Sock,S,int,int);
extern Sock socket(int,int,int),accept(Sock,void*,void*);
extern H WinHttpOpen(W*,int,W*,W*,int),WinHttpConnect(H,W*,int,int),WinHttpOpenRequest(H,W*,W*,W*,W*,W**,int);
extern int WinHttpSendRequest(H,W*,int,H,int,int,U),WinHttpReceiveResponse(H,H),WinHttpReadData(H,H,int,int*),WinHttpCloseHandle(H),WinHttpQueryHeaders(H,int,W*,H,int*,int*);
static V download(S url,S path){
 int secure=!strncmp(url,"https://",8);if(!secure&&strncmp(url,"http://",7))fail("Требуется HTTP(S)");
 S host=dupstr(url+(secure?8:7)),slash=strchr(host,'/'),resource=slash?dupstr(slash):"/";if(slash)*slash=0;
 S port=strchr(host,':');if(port)*port++=0;
 H session=WinHttpOpen(L"Klyx/3",0,0,0,0),server=WinHttpConnect(session,wide(host),port?(int)strtoll(port,0,10):secure?443:80,0);
 H request=WinHttpOpenRequest(server,L"GET",wide(resource),0,0,0,secure?8388608:0);
 int status=0,size=4;Buffer b={0};S buf=alloc(65536);
 int ok=request&&WinHttpSendRequest(request,0,0,0,0,0,0)&&WinHttpReceiveResponse(request,0)&&WinHttpQueryHeaders(request,19|0x20000000,0,&status,&size,0)&&status>=200&&status<300;
 while(ok){int n=0;ok=WinHttpReadData(request,buf,65536,&n);if(!ok||!n)break;if(!strncmp(url,"https://klyx-kpm-xn16.vercel.app/",sizeof("https://klyx-kpm-xn16.vercel.app/")-1)){if(b.n+n>65536)fail("KPM size");for(int i=0;i<n;i++)if(!buf[i])fail("KPM response");}bytes(&b,buf,n);}
 WinHttpCloseHandle(request);WinHttpCloseHandle(server);WinHttpCloseHandle(session);if(!ok)fail(cat("HTTP error ",str(integer(status))));
 if(!path)return text(b.p?b.p:"");if(!writef(path,b.p,b.n))fail("Download failed");return integer(b.n);
}
#else
typedef int Sock;
#define closesocket close
#define bindsocket bind
static V download(S url,S path){fail("WinHTTP нужен Windows");return nil;}
#endif
#include "async.h"
static void sendall(Sock fd,S s,int n){while(n){int z=send(fd,s,n,0);if(z<=0)break;s+=z;n-=z;}}
static S escapehtml(S s){
 Buffer b={0};for(;*s;s++)if(*s=='<')pushstr(&b,"&lt;");else if(*s=='>')pushstr(&b,"&gt;");else if(*s=='&')pushstr(&b,"&amp;");else if(*s=='"')pushstr(&b,"&quot;");else ch(&b,*s);
 return b.p?b.p:"";
}
#include "post.h"
static V respond(V fn,V req){
 void*j[5],*save=guard;int old=nv,l=local,c=calls,d=evaldepth;guard=j;V r=nil;
 if(!__builtin_setjmp(j))r=call(fn,&req,code[fn.i].a?1:0,0,nil);
 else{nv=old;local=l;calls=c;evaldepth=d;flow=0;printf("HTTP: %s\n",errtext);}
 guard=save;return r;
}
static void serve(V app,int port){
 if(port<1||port>65535)fail("Неверный порт");
#ifdef KWIN
 if(WSAStartup(514,alloc(1024)))fail("WinSock");
#else
 signal(SIGPIPE,SIG_IGN);
#endif
 Sock srv=socket(2,1,6);
 struct{unsigned short family,port;unsigned addr;char pad[8];} addr={2,(port>>8)|(port<<8),0x0100007f,{0}};
 if(bindsocket(srv,(void*)&addr,16)||listen(srv,20))fail("Порт занят");
 S url=cat("http://127.0.0.1:",str(integer(port)));int prev=tracking;tracking=0;url=dupstr(url);tracking=prev;
 printf("%s\n",url);fflush(0);
 for(;;){
  Sock fd=accept(srv,0,0);if(fd==(Sock)-1)continue;
#ifdef KWIN
  int timeout=3000;setsockopt(fd,65535,0x1006,&timeout,4);
#else
  struct timeval timeout={3,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
#endif
  S buf=alloc(65537),end=0;int size=0;
  while(size<65536){int r=recv(fd,buf+size,65536-size,0);if(r<=0)break;size+=r;end=strstr(buf,"\r\n\r\n");if(end)break;}
  int status=400;S data="Bad request",mime="text/plain";
  if(end){
   end[2]=0;S body=end+4;
   S path=strchr(buf,' '),last=path?strchr(path+1,' '):0;
   for(S field=strstr(buf,"\r\n");field&&field<end;field=strstr(field+2,"\r\n")){
    for(S p=field+2;p<end&&*p!=':'&&*p!='\r';p++)if(*p>='A'&&*p<='Z')*p+=32;
   }
   S len=strstr(buf,"\r\ncontent-length:");I n=len?strtoll(len+17,0,10):0;
   S origin=strstr(buf,"\r\norigin: "),host=strstr(buf,"\r\nhost: ");
   if(path&&last&&n>=0&&n<=65536-(body-buf)&&host&&!strncmp(host+8,url+7,strlen(url)-7)&&host[8+strlen(url)-7]=='\r'&&(!origin||(!strncmp(origin+10,url,strlen(url))&&origin[10+strlen(url)]=='\r'))){
    while(size<body-buf+n){int r=recv(fd,buf+size,(int)(body-buf+n-size),0);if(r<=0)break;size+=r;}
    if(size<body-buf+n){closesocket(fd);collect();continue;}
    *path++=0;*last=0;body[n]=0;S q=strchr(path,'?');if(q)*q++=0;
    V req=object(OBJ);put(req,"path",text(dupstr(path)));put(req,"body",text(dupstr(body)));put(req,"query",text(dupstr(q?q:"")));put(req,"method",text(dupstr(buf)));
    V f=get(app,cat(buf,path));status=404;data="Not found";
    V auth=get(app,"token");
    if(auth.t==TEXT&&(!strstr(last+1,cat(cat("\r\nauthorization: Bearer ",auth.s),"\r\n")))){status=401;data="Unauthorized";}
    else if(f.t==FN){
     V result=respond(f,req);status=result.t==NIL?500:200;mime=result.t==TEXT?"text/html":"application/json";data=str(result);
    }
   }
  }
  S h=alloc(400);snprintf(h,399,"HTTP/1.1 %d %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %d\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n",status,status==200?"OK":"Error",mime,(int)strlen(data));
  sendall(fd,h,strlen(h));sendall(fd,data,strlen(data));closesocket(fd);collect();
 }
}
static V webmethod(V v,S k,V*a,int n){
 NEED(1);
 if(F("listen"))serve(v,num(*a));
 else if(F("get")||F("post")||F("put")||F("patch")||F("delete")){
  NEED(2);if(a[1].t!=FN)fail("route callback");
  S method=F("get")?"GET":F("post")?"POST":F("put")?"PUT":F("patch")?"PATCH":"DELETE";
  put(v,cat(method,str(a[0])),a[1]);
 }
 else if(F("bearer")){if(!*str(*a))fail("Empty token");put(v,"token",text(str(*a)));}
 else fail(cat("Web: нет метода ",k));return v;
}
