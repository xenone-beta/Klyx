typedef struct {S p;size_t n,c;} Buffer;
static void bytes(Buffer*b,S s,size_t n){
 if(n>268435456-b->n)fail("Слишком большой буфер");
 if(b->n+n>=b->c){b->c=(b->n+n+16)*2;b->p=realloc(b->p,b->c);if(!b->p)exit(90);}
 memcpy(b->p+b->n,s,n);b->n+=n;b->p[b->n]=0;
}
static void pushstr(Buffer*b,S s){bytes(b,s,strlen(s));}
static void ch(Buffer*b,char c){bytes(b,&c,1);}
static void encode(Buffer*b,V v,int depth){
 if(depth>50)fail("Циклический объект");
 if(v.t==TEXT){
  ch(b,'"');for(S p=v.s;*p;p++){
   if(*p=='"'||*p=='\\')ch(b,'\\');
   if(*p=='\n')pushstr(b,"\\n");else if(*p=='\r')pushstr(b,"\\r");else if(*p=='\t')pushstr(b,"\\t");else if((unsigned char)*p>=32)ch(b,*p);
  }ch(b,'"');
 }else if(v.t==OBJ||v.t==LIST){
  int map=v.t==OBJ;ch(b,map?'{':'[');
  for(int i=0;i<v.o->n;i++){if(i)ch(b,',');if(map){encode(b,text(v.o->keys[i]),depth+1);ch(b,':');}encode(b,v.o->v[i],depth+1);}
  ch(b,map?'}':']');
 }else pushstr(b,str(v));
}
static S json(V v){Buffer b={0};encode(&b,v,0);return b.p;}
static S jp;
static void ws(void){while(*jp&&(unsigned char)*jp<=32)jp++;}
static int jt(char c){ws();if(*jp!=c)return 0;jp++;return 1;}
static V decode(int d){
 if(d>60)fail("JSON depth");ws();
 if(jt('"')){
  Buffer b={0};while(*jp&&*jp!='"'){char c=*jp++;
   if(c=='\\'){if(!*jp)fail("JSON escape");c=*jp++;if(c=='n')c='\n';else if(c=='r')c='\r';else if(c=='t')c='\t';
   else if(c=='u'){int n=0;for(int i=0;i<4;i++){char h=*jp++;int v=digit(h)?h-'0':(h|32)-'a'+10;if(!h||v<0||v>15)fail("JSON unicode");n=n*16+v;}
    if(!n||(n>=55296&&n<=57343))fail("Use UTF-8");if(n>2047){ch(&b,224|(n>>12));ch(&b,128|((n>>6)&63));}else if(n>127)ch(&b,192|(n>>6));ch(&b,n>127?128|(n&63):n);continue;}
   }ch(&b,c);}
  if(!jt('"'))fail("JSON string");return text(b.p?b.p:"");
 }
 if(*jp=='['||*jp=='{'){
  int map=*jp++=='{';char end=map?'}':']';V a=object(map?OBJ:LIST);
  if(!jt(end)){do{S k=0;if(map){ws();if(*jp!='"')fail("JSON key");k=decode(d+1).s;if(!jt(':'))fail("JSON colon");}V v=decode(d+1);append(a.o,k,v);}while(jt(','));if(!jt(end))fail("JSON bracket");}
  return a;
 }
 if(!strncmp(jp,"null",4)){jp+=4;return nil;}if(!strncmp(jp,"true",4)){jp+=4;return boolean(1);}if(!strncmp(jp,"false",5)){jp+=5;return boolean(0);}
 S e;double f=strtod(jp,&e);if(jp==e)fail("JSON value");S s=jp;jp=e;S t;I i=strtoll(s,&t,10);return e==t?integer(i):real(f);
}
static V parsejson(S s){if(!s)fail("Нет данных JSON");jp=s;V v=decode(0);ws();if(*jp)fail("JSON trailing characters");return v;}
static S escapehtml(S);
static V stats(void);
static V webmethod(V,S,V*,int);
static V uimethod(V,S,V*,int);
static V uiwindow(S,V*,int);
static V download(S,S);
static V botPost(int,S,S,S);
static V fetchAsync(V*,int);static int pollRequests(void);
static V launch(S);
static S trim(S s){while(*s&&(unsigned char)*s<=32)s++;int n=strlen(s);while(n&&(unsigned char)s[n-1]<=32)n--;return cut(s,n);}
static S inputline(void){Buffer b={0};int c;while((c=getchar())>=0&&c!='\n')if(c!='\r')ch(&b,c);return b.p?b.p:"";}
static int ends(S s,S suf){return strlen(s)>=strlen(suf)&&eq(s+strlen(s)-strlen(suf),suf);}
static V arrOp(S k,V v,V*a,int n){
 if(v.t!=LIST)fail("Ожидается массив");Object*o=v.o;
 if(o->frozen&&(eq(k,"add")||eq(k,"push")||eq(k,"remove")||eq(k,"pop")||eq(k,"clear")))fail("Frozen list");
 if((eq(k,"add")||eq(k,"push"))&&n){append(o,0,a[0]);return v;}
 if(eq(k,"pop")){if(!o->n)fail("Пустой массив");return o->v[--o->n];}
 if(eq(k,"clear")){o->n=0;return nil;}
 if(eq(k,"remove")&&n){for(int i=0;i<o->n;i++)if(same(o->v[i],a[0])){o->n--;memmove(o->v+i,o->v+i+1,(o->n-i)*sizeof(V));return boolean(1);}return boolean(0);}
 if(eq(k,"reduce")){
  if(n!=2||a[1].t!=FN)fail("reduce(initial, fn)");
  V acc=a[0];int count=o->n;
  for(int i=0;i<count&&i<o->n;i++){
   V pair[]={acc,o->v[i]};acc=call(a[1],pair,2,0,nil);
  }return acc;
 }
 if(eq(k,"find")||eq(k,"all")||eq(k,"any")){
  if(n!=1||a[0].t!=FN)fail("Expected a predicate");
  int all=eq(k,"all"),search=eq(k,"find"),count=o->n;
  for(int i=0;i<count&&i<o->n;i++){
   V cur=o->v[i];int ok=truth(call(a[0],&cur,1,0,nil));
   if(ok!=all)return search?cur:boolean(ok);
  }
  return search?nil:boolean(all);
 }
 if(eq(k,"sum")){
  int i=0;U sum=0;V*v=o->v;
  typedef U Pair __attribute__((vector_size(16)));
  Pair lanes={0,0};
  for(;i+3<o->n;i+=4){
   if(v[i].t!=INT||v[i+1].t!=INT||v[i+2].t!=INT||v[i+3].t!=INT)break;
   lanes+=(Pair){v[i].i,v[i+1].i}+(Pair){v[i+2].i,v[i+3].i};
  }
  sum=lanes[0]+lanes[1];while(i<o->n&&v[i].t==INT)sum+=(U)v[i++].i;
  V total=integer((I)sum);for(;i<o->n;i++)total=mathop("+",total,v[i]);return total;
 }
 if(eq(k,"join")&&n){Buffer b={0};for(int i=0;i<o->n;i++){if(i)pushstr(&b,str(a[0]));pushstr(&b,str(o->v[i]));}return text(b.p?b.p:"");}
 if((eq(k,"map")||eq(k,"filter"))&&n){V out=object(LIST);int count=o->n;for(int i=0;i<count&&i<o->n;i++){
  V cur=o->v[i],f=call(a[0],&cur,1,0,nil);if(*k=='m'||truth(f))append(out.o,0,*k=='m'?f:cur);
 }return out;}
 fail(cat("Неизвестный метод массива ",k));return nil;
}
#include "formats.h"
#include "time.h"
#include "sort.h"
#include "database.h"
#include "windows.h"
static V gameAPI(S,S,V*,int,V);
static Buffer captured;static int compilingSelf;
#include "futures.h"
#include "plugin15.h"
// First validate and collect the whole graph. Do not partially freeze a graph
// containing unsupported handles. Epoch markers also handle aliasing and cycles.
static V deepFreeze150(V value){
 static unsigned epoch;
 if(value.t!=LIST&&value.t!=OBJ)fail("deepFreeze: collection required");
 if(epoch==UINT32_MAX)fail("deepFreeze epoch limit");
 epoch++;
 int count=1,capacity=32;
 Object**todo=alloc(capacity*sizeof(*todo));
 todo[0]=value.o;value.o->freezeEpoch=epoch;
 for(int i=0;i<count;i++){
  Object*o=todo[i];
  if(o->cls&&o->cls!=-5){free(todo);fail("deepFreeze: unsupported runtime handle");}
  for(int j=0;j<o->n;j++){
   V v=o->v[j];
   if((v.t!=LIST&&v.t!=OBJ)||v.o->freezeEpoch==epoch)continue;
   if(count==capacity){if(capacity>=1048576){free(todo);fail("deepFreeze graph limit");}
    capacity*=2;todo=realloc(todo,capacity*sizeof(*todo));}
   v.o->freezeEpoch=epoch;todo[count++]=v.o;
  }
 }
 for(int i=0;i<count;i++)todo[i]->frozen=1;
 free(todo);return value;
}
static V builtin(S k,V*a,int n){
#define F(x) eq(k,x)
#define NEED(i) if(n<(i))fail(cat("Недостаточно аргументов ",k))
#include "binary.h"
 if(F("deepFreeze")){if(n!=1)fail("deepFreeze(value)");return deepFreeze150(a[0]);}
 if(F("getOr")){NEED(3);if(a[0].t!=LIST||a[1].t!=INT)fail("getOr(list,int,default)");I i=a[1].i;return i>=0&&i<a[0].o->n?a[0].o->v[i]:a[2];}
 if(F("foreign"))return foreign16(a,n);
 if(F("foreignInt"))return foreign15(a,n);
 if(F("onComplete")){
  NEED(2);if(a[0].t!=OBJ||a[0].o->cls!=-6||a[1].t!=FN||watching15>=512)fail("onComplete(task, callback), limit 512");
  watch15[watching15]=a[0];callbacks15[watching15++]=a[1];return a[0];
 }
 if(F("readAsync")){NEED(1);if(a[0].t!=TEXT)fail("readAsync(path)");return asyncRead14(a[0].s);}
 if(F("freeze")||F("isFrozen")){
  NEED(1);if(a[0].t!=LIST&&a[0].t!=OBJ)fail("freeze expects a list, dictionary or buffer");
  Object*o=a[0].o;if(F("isFrozen"))return boolean(o->frozen);if(o->cls&&o->cls!=-5)fail("cannot freeze runtime handles or classes");
  o->frozen=1;return a[0];
 }
 if(F("spawnMap"))return spawnWork(a,n,2);
 if(F("then")){
 if(n!=2||a[0].t!=OBJ||a[0].o->cls!=-6||a[1].t!=FN)fail("then(task,fn)");
 V t=object(OBJ);t.o->cls=-6;put(t,"function",a[1]);put(t,"arguments",object(LIST));put(t,"result",nil);put(t,"parent",a[0]);t.o->frozen=1;
 queueTask(t);return t;
 }
 if(F("spawn"))return spawnWork(a,n,1);
 if(F("spawnSum"))return spawnRange(a,n);
 if(F("sumRange"))return awaitTask(spawnRange(a,n));
 if(F("awaitAll")){NEED(1);if(a[0].t!=LIST)fail("awaitAll expects list");V out=object(LIST);int len=a[0].o->n;for(int i=0;i<len;i++){if(i>=a[0].o->n)fail("task list mutated");append(out.o,0,awaitTask(a[0].o->v[i]));}return out;}
 if(F("ready")){NEED(1);return boolean(isReady14(a[0]));}
 if(F("delay")){NEED(1);return delay14(num(a[0]));}
 if(F("cancelTask")){NEED(1);return cancel14(a[0]);}
 if(F("awaitAny")){NEED(1);return waitAny14(a[0],n>1?num(a[1]):-1);}
 if(F("Game")||F("Player"))return gameAPI("create",k,a,n,nil);
 if(F("daily")||F("watchFile"))return newJob(k,a,n);
 if(F("cancelJob")){NEED(1);I i=num(a[0]);if(i<0||i>=64||!jobs[i].active)return boolean(0);free(jobs[i].path);jobs[i]=(struct Job){0};return boolean(1);}
 if(F("epoch"))return integer(epoch());
 if(F("uuid"))return makeUUID();
 if(F("modified")){NEED(1);return integer(modified(str(a[0])));}
 if(F("print")||F("info")||F("warn")||F("error")){for(int j=0;j<n;j++){if(j)putchar(' ');printf("%s",str(a[j]));}putchar(10);fflush(0);return nil;}
#ifdef KWIN
 if(F("clipboard"))return clip(a,n);
 if(F("notify")){NEED(1);MessageBoxW(0,wide(str(*a)),L"Klyx",64);return nil;}
 if(F("play")){NEED(1);return boolean(PlaySoundW(wide(str(*a)),0,0x20002));}
#endif
 if(F("sql"))return sql(a,n);
 if(F("input")){if(n){printf("%s",str(a[0]));fflush(0);}return text(inputline());}
 if(F("millis")||F("now"))return integer(ms());
 if(F("getAsync"))return fetchAsync(a,n);
 if(F("programDir"))return text(base);
 if(F("args")){V r=object(LIST);for(int i=0;i<appargc;i++)append(r.o,0,text(appargv[i]));return r;}
 if(F("system_stats")||F("stats"))return stats();
 if(F("Web")){V v=object(OBJ);v.o->cls=-1;return v;}
 if(F("Window")||F("App")){NEED(1);return uiwindow(k,a,n);}
 if(F("platform")){
#ifdef KWIN
 return text("windows");
#else
 return text("linux");
#endif
 }
 if(F("tuple")){V r=object(LIST);for(int i=0;i<n;i++)append(r.o,0,a[i]);return r;}
 NEED(1);V x=*a;
 if(F("assert")){if(!truth(x))fail(n>1?str(a[1]):"assertion failed");return nil;}
 if(F("str"))return text(str(x));if(F("int"))return integer(num(x));if(F("float"))return real(dec(x));
 if(F("sqrt"))return real(sqrt(dec(x)));
 if(F("len"))return integer(x.t==LIST||x.t==OBJ?x.o->n:(I)strlen(str(x)));
 if(F("sleep")){I delay=num(x);if(delay<0||delay>86400000)fail("Неверный интервал");pausems(delay);return nil;}
 if(F("exit"))exit((int)num(x));
 if(F("json_str")||F("stringify"))return text(json(x));
 if(F("parse_json")||F("parse"))return parsejson(str(x));
 if(F("find")||F("all")||F("any")||F("reduce")||F("push")||F("sum")||F("pop")||F("join")||F("filter")||F("map"))return arrOp(k,x,a+1,n-1);
 if(F("keys")||F("values")||F("has")){
  if(x.t!=OBJ||x.o->cls)fail("Ожидается словарь");
  if(F("has")){NEED(2);return boolean(field(x.o,str(a[1]))>=0);}
  V out=object(LIST);int keys=F("keys");
  for(int i=0;i<x.o->n;i++)append(out.o,0,keys?text(x.o->keys[i]):x.o->v[i]);
  return out;
 }
 if(F("implements")){
  NEED(2);V iface=a[1];if(x.t!=OBJ||x.o->cls<=0||iface.t!=OBJ)return boolean(0);
  for(int i=0;i<iface.o->n;i++){
   int found=0;
   for(int p=code[x.o->cls].b;p;p=code[p].next)if(eq(sym[code[p].key],iface.o->keys[i])){
    int count=0;for(int q=code[p].a;q;q=code[q].next)count++;
    found=count==num(iface.o->v[i]);
   }
   if(!found)return boolean(0);
  }
  return boolean(1);
 }
 if(F("telegramSend")||F("discordSend")){NEED(3);return botPost(F("discordSend"),str(x),str(a[1]),str(a[2]));}
 if(F("zipStore")){NEED(2);return zipStore(str(x),a[1]);}
 if(F("csvRead"))return csvRead(str(x));
 if(F("csvWrite"))return csvWrite(x);
 if(F("typeOf"))return text(runtimeType(x));
 if(F("codepoints")){
  if(x.t!=TEXT)fail("Expected string");
  V result=object(LIST);S p=x.s;
  while(*p){S start=p++;while((*p&192)==128)p++;append(result.o,0,text(cut(start,p-start)));}
  return result;
 }
 if(F("sorted"))return sorted(x);
 if(F("unique")){
  if(x.t!=LIST)fail("Ожидается массив");V result=object(LIST);
  int kind=x.o->n?x.o->v[0].t:NIL;
  if((kind==INT||kind==TEXT)&&x.o->n>=32){
   int n=x.o->n;for(int i=0;i<n;i++)if(x.o->v[i].t!=kind){kind=NIL;break;}
   if(kind!=NIL){
    unsigned cap=64;while(cap<(unsigned)n*2)cap*=2;
    unsigned *slots=alloc(cap*sizeof(unsigned));
    for(int i=0;i<n;i++){
     V item=x.o->v[i];U h=1469598103934665603ULL;
     if(kind==INT){h=(U)item.i;h=(h^(h>>30))*0xbf58476d1ce4e5b9ULL;h=(h^(h>>27))*0x94d049bb133111ebULL;h^=h>>31;}
     else for(unsigned char*p=(unsigned char*)item.s;*p;p++)h=(h^*p)*1099511628211ULL;
     unsigned k=h&(cap-1);
     while(slots[k]&&!same(item,x.o->v[slots[k]-1]))k=(k+1)&(cap-1);
     if(!slots[k]){slots[k]=i+1;append(result.o,0,item);}
    }
    free(slots);return result;
   }
  }
  for(int i=0;i<x.o->n;i++){
   V item=x.o->v[i];int j=0;
   for(;j<result.o->n;j++)if(same(item,result.o->v[j]))break;
   if(j==result.o->n)append(result.o,0,item);
  }return result;
 }
 if(F("clamp")){NEED(3);return dec(x)<dec(a[1])?a[1]:dec(x)>dec(a[2])?a[2]:x;}
 if(F("max")||F("min")){NEED(2);return dec(x)>dec(a[1])?(F("max")?x:a[1]):(F("max")?a[1]:x);}
 S s=str(x);
 if(F("html_escape"))return text(escapehtml(s));
 if(F("env"))return text(env(s));
 if(F("exists"))return boolean(exists(s));
 if(F("mkdir")){md(s);return nil;}
 if(F("open")||F("launch"))return launch(s);
 if(F("download")){NEED(2);return download(s,str(a[1]));}
 if(F("http_get")||F("get"))return download(s,0);
 if(F("read")||F("load")){if(compilingSelf&&stdinSource&&F("read")&&eq(s,appargv[0]))return text(stdinSource);S data=readf(s,0);if(!data)fail(cat("Ошибка чтения ",s));return F("load")?parsejson(data):text(data);}
 if(F("write")||F("save")||F("append_file")){NEED(2);S data=F("save")?json(a[1]):str(a[1]);FILE*f=openf(s,F("append_file")?"ab":"wb");if(!f)fail(cat("Ошибка записи ",s));size_t size=fwrite(data,1,strlen(data),f);if(fclose(f)||size!=strlen(data))fail("write failed");return nil;}
 if(F("lines")){
  V r=object(LIST);while(*s){S end=strchr(s,'\n');int z=end?(int)(end-s):(int)strlen(s);
  append(r.o,0,text(cut(s,z&&s[z-1]=='\r'?z-1:z)));if(!end)break;s=end+1;}return r;
 }
 if(F("trim"))return text(trim(s));
 if(F("chars")){I count=0;while(*s)if((*s++&192)!=128)count++;return integer(count);}
 if(F("upper")||F("lower")){S r=dupstr(s);for(S p=r;*p;p++){
  if(((unsigned char)*p==208||(unsigned char)*p==209)&&((p[1]&192)==128)){
   unsigned cp=(*p&31)*64+(p[1]&63);
   if(F("upper")){if(cp>=1072&&cp<=1103)cp-=32;else if(cp==1105)cp=1025;}
   else{if(cp>=1040&&cp<=1071)cp+=32;else if(cp==1025)cp=1105;}
   *p=192|(cp>>6);*++p=128|(cp&63);continue;
  }
 if(F("upper")&&*p>='a'&&*p<='z')*p-=32;else if(F("lower")&&*p>='A'&&*p<='Z')*p+=32;}return text(r);}
 NEED(2);S other=str(a[1]);
 if(F("contains"))return boolean(strstr(s,other)!=0);
 if(F("starts_with"))return boolean(!strncmp(s,other,strlen(other)));
 if(F("ends_with"))return boolean(ends(s,other));
 if(F("repeat")){Buffer b={0};I count=num(a[1]);for(I i=0;i<count;i++)pushstr(&b,s);return text(b.p?b.p:"");}
 if(F("split")||F("replace")){
  if(!*other)fail("Пустой разделитель");int split=F("split");if(!split&&n<3)fail("replace expects 3 arguments");Buffer b={0};V r=object(LIST);S e;
  while((e=strstr(s,other))){if(split)append(r.o,0,text(cut(s,e-s)));else{bytes(&b,s,e-s);pushstr(&b,str(a[2]));}s=e+strlen(other);}
  if(split){append(r.o,0,text(dupstr(s)));return r;}pushstr(&b,s);return text(b.p);
 }
 fail(cat("Неизвестная функция ",k));return nil;
}
static V method(V v,S k,V*a,int n){
 if(v.t==LIB){
  S lib=v.s;
  if(eq(lib,"game")||eq(lib,"graphics")||eq(lib,"math")||eq(lib,"input")||eq(lib,"physics")||eq(lib,"binary")||eq(lib,"memory")||(eq(lib,"audio")&&!F("play")))return gameAPI(lib,k,a,n,v);
  return builtin(k,a,n);
 }
 if(v.t==LIST)return arrOp(k,v,a,n);
 if(v.t==TEXT&&n<31){V args[32];args[0]=v;memcpy(args+1,a,n*sizeof(V));return builtin(k,args,n+1);}
 if(v.t==OBJ){
  if(!v.o->cls&&(F("keys")||F("values")||F("has"))){
   V args[]={v,n?a[0]:nil};return builtin(k,args,n?2:1);
  }
  if(v.o->cls<=-3)return gameAPI(v.o->cls==-3?"game":v.o->cls==-4?"player":"memory",k,a,n,v);
  if(v.o->cls==-1)return webmethod(v,k,a,n);
  if(v.o->cls==-2)return uimethod(v,k,a,n);
  if(v.o->cls>0)for(int m=code[v.o->cls].b;m;m=code[m].next)if(eq(sym[code[m].key],k))return call((V){FN,.i=m},a,n,0,v);
 }
 fail(cat("Нет метода ",k));return nil;
}
static struct {I due,interval;int block;} timers[128];
static int nt;
static void schedule(I delay,int block,int repeat){
 if(delay<0||(repeat&&delay==0)||nt>=128)fail("timer limit");timers[nt++]=(typeof(*timers)){ms()+delay,repeat?delay:0,block};
}
static int tick(void){
 int live=pollJobs()|pollRequests();
 if(pendingCount){
  int count=pendingCount;
  for(int i=0;i<count&&i<pendingCount;i++){
   V v=pending[i];if(v.o->size)continue;
   if(v.o->n==4&&!isReady14(v.o->v[3]))continue;
   if(isReady14(v)||(v.o->v[0].t==FN&&!lookupFuture(v.o)))awaitTask(v);
  }
  int kept=0;for(int i=0;i<pendingCount;i++)if(!pending[i].o->size)pending[kept++]=pending[i];
  pendingCount=kept;live=1;
 }
 for(int i=0;i<512&&pump16(0);i++)live=1;
 if(watching15)live=1;
 for(int i=0;i<nt;i++){if(!timers[i].block)continue;live++;
 if(ms()>=timers[i].due){int b=timers[i].block;if(!timers[i].interval)timers[i].block=0;else timers[i].due=ms()+timers[i].interval;exec(b);}}
 return live;
}
