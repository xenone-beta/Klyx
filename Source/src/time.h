static I epoch(void){
#ifdef KWIN
 extern void GetSystemTimeAsFileTime(U*);U value;GetSystemTimeAsFileTime(&value);return (I)(value/10000)-11644473600000LL;
#else
 struct timespec t;clock_gettime(CLOCK_REALTIME,&t);return (I)t.tv_sec*1000+t.tv_nsec/1000000;
#endif
}
static int clockminute(void){
#ifdef KWIN
 extern void GetLocalTime(unsigned short*);unsigned short time[8];GetLocalTime(time);return time[4]*60+time[5];
#else
 time_t stamp=time(0);struct tm t;localtime_r(&stamp,&t);return t.tm_hour*60+t.tm_min;
#endif
}
static I modified(S path){
#ifdef KWIN
 extern int GetFileAttributesExW(W*,int,void*);
 unsigned fields[10];W*file=wide(path);int ok=GetFileAttributesExW(file,0,fields);free(file);
 return ok?(I)(((U)fields[6]<<32)|fields[5]):-1;
#else
 struct stat st;if(stat(path,&st))return -1;return (I)st.st_mtim.tv_sec*1000000000+st.st_mtim.tv_nsec;
#endif
}
static V makeUUID(void){
 unsigned char b[16];
#ifdef KWIN
 typedef int(*Gen)(H,unsigned char*,unsigned,unsigned);
 static Gen gen;
 if(!gen)gen=(Gen)GetProcAddress(LoadLibraryW(L"bcrypt.dll"),"BCryptGenRandom");
 if(!gen||gen(0,b,16,2))fail("UUID unavailable");
#else
 FILE*f=fopen("/dev/urandom","rb");if(!f)fail("UUID unavailable");
 size_t n=fread(b,1,16,f);fclose(f);if(n!=16)fail("UUID unavailable");
#endif
 b[6]=(b[6]&15)|64;b[8]=(b[8]&63)|128;S s=alloc(37),digits="0123456789abcdef";
 for(int i=0,j=0;i<16;i++){
  if(i==4||i==6||i==8||i==10)s[j++]='-';
  s[j++]=digits[b[i]>>4];s[j++]=digits[b[i]&15];
 }return text(s);
}
static struct Job{int active,minute,last;I next,stamp;V fn;S path;} jobs[64];
static V newJob(S k,V*a,int n){
 if(n!=2||a[0].t!=TEXT||a[1].t!=FN)fail("daily / watchFile (string, fn)");
 int i=0;while(i<64&&jobs[i].active)i++;if(i==64)fail("job limit");
 struct Job *j=jobs+i;S path=a[0].s;
 if(eq(k,"daily")){
  if(strlen(path)!=5||path[2]!=':'||!digit(path[0])||!digit(path[1])||!digit(path[3])||!digit(path[4]))fail("daily HH:MM");
  int h=strtoll(path,0,10),m=strtoll(path+3,0,10);
  if(h>23||m>59)fail("daily HH:MM");*j=(struct Job){1,h*60+m,-1,0,0,a[1],0};
 }else{*j=(struct Job){1,0,0,0,modified(path),a[1],dupstr(path)};untrack(j->path);}
 return integer(i);
}
static int pollJobs(void){
 int live=0;I now=ms();
 for(int i=0;i<64;i++){
  struct Job*j=jobs+i;if(!j->active)continue;
  live=1;if(now<j->next)continue;j->next=now+250;
  if(j->path){I stamp=modified(j->path);if(stamp==j->stamp)continue;j->stamp=stamp;}
  else{int m=clockminute(),prev=j->last;j->last=m;if(prev==m||j->minute!=m)continue;}
  call(j->fn,0,0,0,nil);
 }
 return live;
}
