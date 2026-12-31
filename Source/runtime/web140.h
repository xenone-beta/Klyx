// Loopback HTTP and one-message WebSocket exchanges. One connection at a time.
static int blockSend140(Socket130 fd,S p,int size){
 while(size){int n=send(fd,p,size,0);if(n<1)return 0;p+=n;size-=n;}return 1;
}
static int exact140(Socket130 fd,unsigned char*p,int size){
 I until=ticks()+5000;
 while(size){if(ticks()>until)return 0;int n=recv(fd,(S)p,size,0);if(n<=0)return 0;p+=n;size-=n;}return 1;
}
static int handshake140(Socket130 fd,S key){
 if(strlen(key)!=24||strcmp(key+22,"=="))return 0;
 char source[64];strcpy(source,key);strcat(source,"258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
 unsigned char hash[21]={0};
#ifdef KWIN
 H h=LoadLibraryExW(L"bcrypt.dll",0,2048);if(!h)return 0;
 int(*open)(H*,W*,W*,int)=(void*)GetProcAddress(h,"BCryptOpenAlgorithmProvider");
 int(*digest)(H,H,int,H,int,H,int)=(void*)GetProcAddress(h,"BCryptHash");
 int(*close)(H,int)=(void*)GetProcAddress(h,"BCryptCloseAlgorithmProvider");
 H provider=0;int ok=open&&close&&digest&&!open(&provider,L"SHA1",0,0)&&!digest(provider,0,0,source,60,hash,20);
 if(provider)close(provider,0);FreeLibrary(h);
#else
 void*h=dlopen("libcrypto.so.3",RTLD_NOW);if(!h)return 0;
 unsigned char*(*digest)(S,size_t,unsigned char*)=dlsym(h,"SHA1");int ok=digest&&digest(source,60,hash);dlclose(h);
#endif
 if(!ok)return 0;
 S alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
 char enc[29];int j=0;
 for(int i=0;i<21;i+=3){unsigned v=hash[i]*65536+hash[i+1]*256+hash[i+2];for(int k=18;k>=0;k-=6)enc[j++]=alphabet[(v>>k)&63];}
 enc[27]='=';enc[28]=0;
 return send130(fd,"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ")&&send130(fd,enc)&&send130(fd,"\r\n\r\n");
}
static int text140(S s,int n){
 for(int i=0;i<n;){unsigned char x=s[i++];if(!x)return 0;if(x<128)continue;
 int k=x<194?-1:x<=223?1:x<=239?2:x<=244?3:-1;if(k<0||i+k>n)return 0;
 unsigned char y=s[i];if((x==224&&y<160)||(x==237&&y>=160)||(x==240&&y<144)||(x==244&&y>143))return 0;
 while(k--)if(!continuation(s[i++]))return 0;}
 return 1;
}
static void webClient140(Socket130 fd,S host,Native handler,S buf){
 I until=ticks()+5000;int n=0;S end=0;
 while(n<8192&&ticks()<until){int got=recv(fd,buf+n,8192-n,0);if(got<=0)return;n+=got;buf[n]=0;
 if((end=strstr(buf,"\r\n\r\n")))break;}
 if(!end||strlen(buf)!=n)return;
 int post=!strncmp(buf,"POST /",6);if(!post&&strncmp(buf,"GET /",5))return;
 S path=buf+(post?5:4),space=strchr(path,' ');if(!space||space>end||strncmp(space," HTTP/1.1\r\n",11))return;
 *space=0;S row=space+11,key=0;int hosts=0,origin=0,len=-1,upgrade=0,version=0,connection=0;
 while(row<end){
 S next=strstr(row,"\r\n");if(!next)return;*next=0;S colon=strchr(row,':');if(!colon)return;*colon=0;
 for(S p=row;*p;p++){if(*p>='A'&&*p<='Z')*p+=32;if(*p<=32)return;}
 S v=colon+1;while(*v==' ')v++;
 if(!strcmp(row,"host")){if(strcmp(v,host)||hosts++)return;}
 else if(!strcmp(row,"origin")){if(strncmp(v,"http://",7)||strcmp(v+7,host)||origin++)return;}
 else if(!strcmp(row,"content-length")){if(len!=-1||!*v)return;len=0;for(;*v;v++){if(*v<'0'||*v>'9')return;len=len*10+*v-'0';if(len>8192)return;}}
 else if(!strcmp(row,"transfer-encoding"))return;
 else if(!strcmp(row,"sec-websocket-key"))key=v;
 else if(!strcmp(row,"sec-websocket-version"))version=!strcmp(v,"13");
 else if(!strcmp(row,"upgrade"))upgrade=!strcmp(v,"websocket");
 else if(!strcmp(row,"connection")){for(S q=v;*q;q++)if(*q>='A'&&*q<='Z')*q+=32;connection=strstr(v,"upgrade")!=0;}
 row=next+2;}
 if(!hosts||((post||key)&&!origin))return;
 S body=end+4;int got=n-(body-buf);
 if(key){
 if(post||!upgrade||!version||!connection||got||!handshake140(fd,key))return;
 unsigned char h[4],mask[4];if(!exact140(fd,h,2)||h[0]!=129||!(h[1]&128))return;
 len=h[1]&127;if(len==127)return;if(len==126){if(!exact140(fd,h,2))return;len=h[0]*256+h[1];if(len<126)return;}
 if(len>8192||!exact140(fd,mask,4)||!exact140(fd,(void*)body,len))return;
 for(int i=0;i<len;i++)body[i]^=mask[i%4];
 }else if(post){if(len<0||got>len||!exact140(fd,(void*)(body+got),len-got))return;}
 else len=0;
 if(!text140(body,len))return;body[len]=0;
 V req=f_mapNew(0,0,0);pair140(req,"path",string(path));pair140(req,"method",string(key?"WS":post?"POST":"GET"));pair140(req,"body",string(body));
 V args=f_listNew(0,0,0);f_push(args,req,0);V response=invoke(handler,args);
 int json=response->kind==4||response->kind==5;
 S payload=json?f_json(response,0,0)->text:response->text;
 int z=strlen(payload);
 if(key){
 if(z>65535)return;
 unsigned char reply[4]={129,z<126?z:126,z>>8,z};
 if(blockSend140(fd,(S)reply,z<126?2:4)&&blockSend140(fd,payload,z))blockSend140(fd,"\x88\x02\x03\xe8",4);
 return;}
 S status=response->kind==6?"404 Not Found":"200 OK",mime=json?"application/json":!post&&!strcmp(path,"/")?"text/html":"text/plain";
 char headers[512];snprintf(headers,sizeof headers,"HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\n\r\n",status,mime,z);
 if(send130(fd,headers))send130(fd,payload);
}
FN(webServer){
 I count=integer(c);if(count<0||count>1000000||ctx()->worker)die("serveWeb: bad count or thread");
 Socket130 server=open130(a,0,1);char host[64];snprintf(host,64,"127.0.0.1:%d",(int)a->n);
 S buf=malloc(16400);if(!buf)die("server memory");
 printf("http://%s\n",host);fflush(0);
 V old=ctx()->boundary;ctx()->boundary=ctx()->first;
 for(I i=0;!count||i<count;i++){
 Socket130 fd=accept(server,0,0);if(fd==(Socket130)-1)break;
 timeout130(fd);webClient140(fd,host,(Native)b,buf);closesocket(fd);
 poll130();f_sweep(0,0,0);}
 ctx()->boundary=old;free(buf);end130(server);return flag(1);
}
