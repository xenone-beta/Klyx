// Deliberately loopback-only, for desktop companions and local services.
#ifdef KWIN
typedef U Socket130;
extern int WSAStartup(int,void*),closesocket(Socket130),bindsocket(Socket130,void*,int) __asm__("bind"),listen(Socket130,int),recv(Socket130,S,int,int),send(Socket130,S,int,int),connect(Socket130,void*,int),setsockopt(Socket130,int,int,void*,int);
extern Socket130 socket(int,int,int),accept(Socket130,void*,void*);
#else
#include <sys/time.h>
typedef int Socket130;
#define closesocket close
#define bindsocket bind
#endif
typedef struct {unsigned short family,port;unsigned addr;char pad[8];} Address;
static Socket130 open130(V port,int udp,int server){
 I n=integer(port);if(n<1||n>65535)die("Port must be 1..65535");
#ifdef KWIN
 unsigned char info[1024];if(WSAStartup(514,info))die("WinSock start");
#else
 signal(SIGPIPE,SIG_IGN);
#endif
 Socket130 fd=socket(2,udp?2:1,udp?17:6);if(fd==(Socket130)-1)die("socket");
 Address addr={2,(n>>8)|(n<<8),0x0100007f,{0}};
 if(server?(bindsocket(fd,(void*)&addr,16)||listen(fd,16)):connect(fd,(void*)&addr,16)){
 closesocket(fd);die("Klyx: cannot bind or connect to localhost");}
 return fd;
}
static void timeout130(Socket130 fd){
#ifdef KWIN
 int t=4000;setsockopt(fd,65535,0x1006,&t,4);setsockopt(fd,65535,0x1005,&t,4);
#else
 struct timeval t={4,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
#endif
}
static int send130(Socket130 fd,S s){
 size_t size=strlen(s);
 while(size){int z=send(fd,s,size,0);if(z<=0)return 0;s+=z;size-=z;}return 1;
}
static void end130(Socket130 fd){
 closesocket(fd);
#ifdef KWIN
 extern int WSACleanup(void);WSACleanup();
#endif
}
static V exchange130(V a,V b,int udp){
 if(b->kind||!b->n||b->n>60000)die("Expected 1..60000 text bytes");
 Socket130 fd=open130(a,udp,0);timeout130(fd);
 S text=calloc(65537,1);if(!text)die("socket memory");
 int n=send130(fd,b->text)?recv(fd,text,65536,0):-1;end130(fd);
 if(n<0||strlen(text)!=n)die("network: timeout, I/O error or binary input");
 V v=string(text);free(text);return v;
}
FN(tcpLocal){return exchange130(a,b,0);}
FN(udpLocal){return exchange130(a,b,1);}
static int validGet(S data,S host,S*path){
 if(strncmp(data,"GET /",5))return 0;
 S end=strstr(data,"\r\n\r\n"),space=strchr(data+4,' ');
 if(!end||!space||space>end||strncmp(space," HTTP/1.",8))return 0;
 *space=0;*path=data+4;
 S row=strstr(space+1,"\r\n");int seen=0;
 while(row&&row<end){
 row+=2;S next=strstr(row,"\r\n");if(!next)return 0;
 *next=0;for(S p=row;*p&&*p!=':';p++)if(*p>='A'&&*p<='Z')*p+=32;
 if(!strncmp(row,"host:",5)){S s=row+5;while(*s==' ')s++;if(strcmp(s,host)||seen)return 0;seen=1;}
 if(!strncmp(row,"origin:",7)){S s=row+7;while(*s==' ')s++;if(strncmp(s,"http://",7)||strcmp(s+7,host))return 0;}
 row=next;}
 return seen;
}
FN(serve){
 I count=integer(c);if(count<0||count>1000000||ctx()->worker)die("serveLocal: invalid count or thread");
 Socket130 server=open130(a,0,1);char host[64];snprintf(host,64,"127.0.0.1:%d",(int)a->n);
 printf("http://%s\n",host);fflush(0);
 S buf=malloc(16385);if(!buf)die("server memory");
 V boundary=ctx()->boundary;ctx()->boundary=ctx()->first;
 for(I i=0;!count||i<count;i++){
 Socket130 fd=accept(server,0,0);if(fd==(Socket130)-1)break;
 timeout130(fd);int n=0;buf[0]=0;
 while(n<16384){int got=recv(fd,buf+n,16384-n,0);if(got<=0)break;n+=got;buf[n]=0;if(strstr(buf,"\r\n\r\n"))break;}
 S path=0,body="Bad request",status="400 Bad Request",mime="text/plain";
 if(strlen(buf)==n&&validGet(buf,host,&path)){
 V args=f_listNew(0,0,0);f_push(args,string(path),0);V r=invoke((Native)b,args);
 if(r->kind==6){status="404 Not Found";body="Not found";}
 else{status="200 OK";if(r->kind==5||r->kind==4){mime="application/json";r=f_json(r,0,0);}body=r->text;}
 }
 char headers[384];snprintf(headers,384,"HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n",status,mime,(int)strlen(body));
 if(send130(fd,headers))send130(fd,body);closesocket(fd);
 f_sweep(0,0,0);
 }
 ctx()->boundary=boundary;free(buf);end130(server);return flag(1);
}
