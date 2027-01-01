enum Kind{NIL,INT,REAL,BOOL,TEXT,LIST,OBJ,FN,TYPE,LIB,BUILTIN};
typedef struct Object Object;
typedef struct {int t;union{I i;double f;S s;Object*o;};} V;
struct Object {int n,cap,cls,frozen;unsigned freezeEpoch;unsigned *slots;V*v;S*keys;unsigned char *data;size_t size;};
typedef struct {int k,mode,formula;V val;} Var;
static Var vars[32768];static int nv,globals,local,flow,calls;
static V ret;
static int evaldepth;
static V cachedNumber[MAXCODE];
static S configdir;
static int appargc;static S *appargv;
static V eval(int),call(V,V*,int,int*,V),builtin(S,V*,int),method(V,S,V*,int);
static void exec(int);
#define nil ((V){0})
static V integer(I x){return (V){INT,.i=x};}
static V boolean(int x){return (V){BOOL,.i=!!x};}
static V real(double x){return (V){REAL,.f=x};}
static V text(S x){return x?(V){TEXT,.s=x}:nil;}
static V object(int kind){return (V){kind,.o=alloc(sizeof(Object))};}
static I num(V v){if(v.t==REAL){if(!(v.f>=-0x1p63&&v.f<0x1p63))fail("Integer conversion out of range");return (I)v.f;}if(v.t==TEXT)return strtoll(v.s,0,10);if(v.t==INT||v.t==BOOL)return v.i;fail("Ожидается число");return 0;}
static double dec(V v){return v.t==REAL?v.f:v.t==TEXT?strtod(v.s,0):(double)num(v);}
static int truth(V v){return v.t==TEXT?!!*v.s:v.t==REAL?v.f!=0:v.t!=NIL&&v.i!=0;}
static S json(V);
static S str(V v){
 if(v.t==TEXT||v.t==LIB||v.t==BUILTIN)return v.s;
 if(v.t==NIL)return "null";if(v.t==BOOL)return v.i?"true":"false";
 if(v.t==LIST||v.t==OBJ)return json(v);
 S p=alloc(80);if(v.t==REAL)snprintf(p,79,"%.14g",v.f);else snprintf(p,79,FMT,v.i);return p;
}
// Objects keep insertion order in keys/v. Large objects get an auxiliary
// open-addressed index. Slots contain 1-based offsets, never pointers.
static unsigned keySlot(Object*o,S key){
 unsigned h=2166136261u;
 for(unsigned char*p=(unsigned char*)key;*p;p++)h=(h^*p)*16777619u;
 unsigned mask=(unsigned)o->cap*2-1;
 h=(h^(h>>16))&mask;
 while(o->slots[h]&&!eq(o->keys[o->slots[h]-1],key))h=(h+1)&mask;
 return h;
}
static void append(Object*o,S key,V val){
 int resizeIndex=key && o->cap==o->n;
 if(o->n==o->cap){if(o->cap>=16777216)fail("collection too large");o->cap=o->cap?o->cap*2:8;o->v=realloc(o->v,sizeof(V)*o->cap);if(key)o->keys=realloc(o->keys,sizeof(S)*o->cap);}
 if(resizeIndex && o->cap>=32){
  free(o->slots);o->slots=alloc(2*o->cap*sizeof(unsigned));
  for(int i=0;i<o->n;i++)o->slots[keySlot(o,o->keys[i])]=i+1;
 }
 if(key){
  if(o->slots)o->slots[keySlot(o,key)]=o->n+1;
  o->keys[o->n]=key;
 }
 o->v[o->n++]=val;
}
static int field(Object*o,S k){if(o->slots)return (int)o->slots[keySlot(o,k)]-1;for(int i=0;i<o->n;i++)if(eq(o->keys[i],k))return i;return -1;}
static V get(V v,S k){if(v.t!=OBJ)fail(cat("Ожидается объект для .",k));int i=field(v.o,k);return i<0?nil:v.o->v[i];}
static void put(V v,S k,V val){if(v.t!=OBJ)fail("Ожидается объект");int i=field(v.o,k);if(i<0)append(v.o,k,val);else v.o->v[i]=val;}
static int idx(V v,V n){I i=num(n);if(v.t!=LIST||i<0||i>=v.o->n)fail("Индекс за границами массива");return i;}
// Only the top-level frame is visible through a function boundary.
static int globalSlots[MAXSYM],globalDirty=1;
static void indexGlobals(void){
 if(!globalDirty&&globals==nv)return;
 for(int i=0;i<globals;i++)globalSlots[vars[i].k]=0;
 for(int i=0;i<nv;i++)globalSlots[vars[i].k]=i+1;
 globals=nv;globalDirty=0;
}
static Var* find(int k){
 for(int i=nv-1;i>=local;i--)if(vars[i].k==k)return &vars[i];
 if(calls&&globalSlots[k]){
  int i=globalSlots[k]-1;
  if(i<globals&&vars[i].k==k)return vars+i;
 }
 return 0;
}
static void bindvar(int k,V v,int mode,int formula){
 if(!calls)globalDirty=1;
 if(nv>=32760)fail("Переполнение стека");vars[nv++]=(Var){k,mode,formula,v};
}
static int same(V a,V b){
 if(a.t==TEXT&&b.t==TEXT)return eq(a.s,b.s);
 if(a.t==REAL||b.t==REAL)return (a.t==INT||a.t==REAL)&&(b.t==INT||b.t==REAL)&&dec(a)==dec(b);
 return a.t==b.t&&a.i==b.i;
}
static V mathop(S op,V a,V b){
 if(a.t==INT&&b.t==INT){
  switch(*op){
   case '+':return integer((U)a.i+b.i);
   case '-':return integer((U)a.i-b.i);
   case '*':return integer((U)a.i*b.i);
   case '=':return boolean(a.i==b.i);
   case '!':return boolean(a.i!=b.i);
   case '<':return boolean(op[1]?a.i<=b.i:a.i<b.i);
   case '>':return boolean(op[1]?a.i>=b.i:a.i>b.i);
  }
 }
 if(eq(op,"in")){
  if(b.t==LIST){for(int i=0;i<b.o->n;i++)if(same(a,b.o->v[i]))return boolean(1);return boolean(0);}
  if(b.t==OBJ)return boolean(field(b.o,str(a))>=0);
  if(b.t==TEXT)return boolean(strstr(b.s,str(a))!=0);
  fail("in требует список, строку или объект");
 }
 if(eq(op,"=="))return boolean(same(a,b));if(eq(op,"!="))return boolean(!same(a,b));
 if(*op=='+'&&(a.t==TEXT||b.t==TEXT))return text(cat(str(a),str(b)));
 if(*op=='<'||*op=='>'){
  int c;if(a.t==TEXT&&b.t==TEXT)c=strcmp(a.s,b.s);
  else if(a.t==INT&&b.t==INT)c=(a.i>b.i)-(a.i<b.i);
  else c=(dec(a)>dec(b))-(dec(a)<dec(b));
  return boolean((*op=='<'?c<0:c>0)||(op[1]=='='&&!c));
 }
 if(a.t==REAL||b.t==REAL){
  double x=dec(a),y=dec(b);if(!y&&(*op=='/'||*op=='%'))fail("Деление на ноль");
  return real(*op=='+'?x+y:*op=='-'?x-y:*op=='*'?x*y:*op=='/'?x/y:fmod(x,y));
 }
 I x=num(a),y=num(b);
 if(!y&&(*op=='/'||*op=='%'))fail("Деление на ноль");
 if(x==INT64_MIN&&y==-1&&(*op=='/'||*op=='%'))fail("Переполнение");
 return integer(*op=='+'?(I)((U)x+y):*op=='-'?(I)((U)x-y):*op=='*'?(I)((U)x*y):*op=='/'?x/y:x%y);
}
static S setting(int k){return join(configdir,cat(sym[k],".json"));}
static V parsejson(S);
static void assign(int x,V b,S op){
 Inst t=code[x];V*p=0;Var*v=0;
 if(t.op==REF){v=find(t.key);if(!v)fail(cat("Неизвестная переменная ",sym[t.key]));if(v->mode!=1&&v->mode!=3)fail("Используйте var");p=&v->val;}
 else if(t.op==INDEX||t.op==GET){
  V a=eval(t.a),i=t.op==GET?text(sym[t.key]):eval(t.b);
  if((a.t==OBJ||a.t==LIST)&&a.o->frozen)fail("Frozen value");
  if(a.t==OBJ){if(a.o->cls==-6)fail("Task is read-only");S k=str(i);int ix=field(a.o,k);if(ix<0){if(*op!='=')fail("Нет поля");put(a,k,b);return;}p=&a.o->v[ix];}
  else {int slot=idx(a,i);p=&a.o->v[slot];}
 }else fail("Некорректное присваивание");
 V before=*p;
 *p=*op=='='?b:mathop(op,*p,b);
 if(v&&v->mode==1&&v->formula&&!same(before,*p)){int handler=v->formula;v->formula=0;exec(handler);v->formula=handler;}
 if(v&&v->mode==3){S data=json(*p);md(configdir);if(!writef(setting(v->k),data,strlen(data)))fail("Ошибка записи настроек");}
}
static V invoke(int x){
 Inst t=code[x],f=code[t.a];V args[32],receiver=nil,fn=nil;int keys[32]={0},n=0;
 if(f.op==GET){receiver=eval(f.a);if(receiver.t==NIL&&f.b)return nil;}
 else if(f.op==REF){
  Var*v=find(f.key);
  if(!v)fn=(V){BUILTIN,.s=sym[f.key]};
  else fn=v->mode==2?eval(v->formula):v->val;
 }else fn=eval(t.a);
 for(int i=t.b;i;i=code[i].next){if(n==32)fail("Максимум 32 аргумента");int named=code[i].op==DEF;
  if(named)keys[n]=code[i].key;args[n++]=eval(named?code[i].a:i);
 }
 active=x;
 if(f.op==GET)return method(receiver,sym[f.key],args,n);
 if(fn.t==BUILTIN&&eq(fn.s,"print")&&n&&eq(sym[keys[n-1]],"color"))n--;
 return call(fn,args,n,keys,nil);
}
static V safeexpr(Inst t){void*j[5],*save=guard;int stack=nv,l=local,c=calls,d=evaldepth;guard=j;V r=nil;if(!__builtin_setjmp(j))r=eval(t.a);else{guard=save;nv=stack;local=l;calls=c;evaldepth=d;flow=0;r=eval(t.b);}guard=save;return r;}
static V blob(size_t);
static unsigned nibble(char c){if(digit(c))return c-'0';if(c>='a'&&c<='f')return c-'a'+10;fail("asset hex");return 0;}
static V awaitTask(V);
static V evaluate(int x){
 Inst t=code[x];S k=sym[t.key];
 switch(t.op){
 case AWAIT:return awaitTask(eval(t.a));
 case SAFE:return safeexpr(t);
 case BLOB:{
  size_t size=strlen(k);if(size%2||size>33554432)fail("asset size");
  V b=blob(size/2);for(size_t i=0;i<size;i+=2)b.o->data[i/2]=nibble(k[i])*16+nibble(k[i+1]);return b;
 }
 case STR:return text(k);
 case NUM:if(cachedNumber[x].t)return cachedNumber[x];return cachedNumber[x]=strchr(k,'.')?real(strtod(k,0)*t.a):integer((U)strtoll(k,0,10)*t.a);
 case REF:{
  if(eq(k,"null"))return nil;if(eq(k,"true")||eq(k,"false"))return boolean(*k=='t');
  Var*v=find(t.key);if(v)return v->mode==2?eval(v->formula):v->val;
  if(eq(k,"game")||eq(k,"math")||eq(k,"graphics")||eq(k,"input")||eq(k,"physics")||eq(k,"binary")||eq(k,"memory")||eq(k,"time")||eq(k,"database")||eq(k,"notification")||eq(k,"http")||eq(k,"fs")||eq(k,"json")||eq(k,"system")||eq(k,"log")||eq(k,"process")||eq(k,"config")||eq(k,"audio")||eq(k,"windows"))return (V){LIB,.s=k};
  fail(cat("Неизвестное имя ",k));break;
 }
 case ARR:case MAP:{
  V a=object(t.op==ARR?LIST:OBJ);for(int i=t.a;i;i=code[i].next){
   if(t.op==ARR)append(a.o,0,eval(i));else put(a,sym[code[i].key],eval(code[i].a));
  }return a;
 }
 case INDEX:{V a=eval(t.a),b=eval(t.b);if(a.t==OBJ)return get(a,str(b));int slot=idx(a,b);return a.o->v[slot];}
 case GET:{V a=eval(t.a);if(t.b&&a.t==NIL)return nil;if((a.t==TEXT||a.t==LIST)&&eq(k,"length"))return integer(a.t==TEXT?(int)strlen(a.s):a.o->n);return get(a,k);}
 case CALL:return invoke(x);
 case FUNC:return (V){FN,.i=x};
 case MATCH:{
  V selected=eval(t.a);
  for(int i=t.b;i;i=code[i].next){
   Inst arm=code[i];
   for(int p=arm.a;p;p=code[p].next)if(same(selected,eval(p)))return eval(arm.b);
  }
  return eval(t.c);
 }
 case COND:return eval(truth(eval(t.a))?t.b:t.c);
 case UNARY:{V a=eval(t.a);return *k=='!'?boolean(!truth(a)):mathop("-",integer(0),a);}
 case BINARY:{
  V a=eval(t.a);
  if(eq(k,"&&"))return boolean(truth(a)&&truth(eval(t.b)));
  if(eq(k,"||"))return boolean(truth(a)||truth(eval(t.b)));
  if(eq(k,"??"))return a.t==NIL?eval(t.b):a;
  V b=eval(t.b);active=x;return mathop(k,a,b);
 }
 }return nil;
}
static V eval(int x){if(!x)return nil;active=x;if(++evaldepth>640)fail("Глубина вызовов");V v=evaluate(x);evaldepth--;return v;}
#include "policy.h"
static S runtimeType(V v){
 static S names[]={"null","int","float","bool","str","list","object","fn","type","module","builtin"};
 if(v.t==OBJ&&v.o->cls>0)return sym[code[v.o->cls].key];
 return names[v.t];
}
static void contract(Inst spec,int hint,S*bound,V value){
 if(code[hint].a){
  if(value.t!=LIST)fail("Expected list");
  for(int i=0;i<value.o->n;i++)contract(spec,code[hint].a,bound,value.o->v[i]);
  return;
 }
 S expected=sym[code[hint].key],actual=runtimeType(value);
 int j=0;for(int v=spec.a;v&&j<8;v=code[v].next,j++)if(code[hint].key==code[v].key){if(!bound[j])bound[j]=actual;expected=bound[j];break;}
 if(!eq(expected,"any")&&!eq(expected,actual))fail(cat("Expected ",cat(expected,cat(", got ",actual))));
}
#include "debug130.h"
static V callBody(V fn,V*a,int n,int*keys,V receiver){
 if(fn.t==BUILTIN)return builtin(fn.s,a,n);
 if(fn.t==TYPE){
  Inst t=code[fn.i];V o=object(OBJ);o.o->cls=fn.i;int init=0;
  for(int m=t.b;m;m=code[m].next)if(eq(sym[code[m].key],"init"))init=m;
  int i=0;for(int f=t.a;f;f=code[f].next){put(o,sym[code[f].key],!init&&i<n?a[i]:nil);i++;}
  if(t.c){
   S bound[8]={0};int slot=0;
   for(int p=t.a;p;p=code[p].next){
    if(slot>=n||(keys&&keys[slot]))fail("Generic record requires positional fields");
    contract(code[t.c],code[p].c,bound,a[slot++]);
   }
   o.o->frozen=1;
  }
  if(init)call((V){FN,.i=init},a,n,keys,o);else if(i!=n)fail("Число полей не совпадает");return o;
 }
 if(fn.t!=FN)fail("Ожидается функция");
 if(!calls)indexGlobals();
 if(++calls>180)fail("Слишком глубокая рекурсия");
 if(debugOn)frames130[calls]=fn.i;
 Inst f=code[fn.i];int old=nv,prev=local,prior=flow;local=nv;flow=0;V prevret=ret;ret=nil;
 if(receiver.t!=NIL)bindvar(id("self"),receiver,0,0);
 Inst spec=code[f.c];S boundType[8]={0};int strict=spec.key&&(eq(sym[spec.key],"strict")||(eq(sym[spec.key],"async")&&spec.a));
 int pos=0,used=0;
 for(int p=f.a;p;p=code[p].next){
  int ix=-1;
  if(pos<n&&(!keys||!keys[pos]))ix=pos++;
  else if(keys)for(int j=0;j<n;j++)if(keys[j]==code[p].key){ix=j;break;}
  if(ix<0&&!code[p].a)fail(cat("Нет аргумента ",sym[code[p].key]));
  if(ix>=0)used++;
  if(strict&&ix>=0)contract(spec,code[p].c,boundType,a[ix]);
  bindvar(code[p].key,ix<0?eval(code[p].a):a[ix],1,0);
 }
 if(used<n)fail("Лишний аргумент");
 exec(f.b);
 if(strict)contract(spec,spec.b,boundType,ret);
 V result=ret;ret=prevret;nv=old;local=prev;flow=prior;calls--;return result;
}
static void schedule(I,int,int);
static void collect(void);
static void sequence(int first);
static void cleanupTail(int i){
 void*j[5],*save=guard;int n=nv,l=local,c=calls,d=evaldepth;guard=j;
 if(__builtin_setjmp(j)){
  S message=errtext;guard=save;nv=n;local=l;calls=c;evaldepth=d;flow=0;
  exec(code[i].a);flow=0;fail(message);
 }
 sequence(code[i].next);guard=save;
 int state=flow;V result=ret;flow=0;nv=n;
 exec(code[i].a);ret=result;flow=state;
}
static void sequence(int first){
 for(int i=first;i&&!flow;i=code[i].next){
  if(code[i].op==DEFER){cleanupTail(i);return;}
  exec(i);
 }
}
static void attempt(Inst t){
 void *j[5],*save=guard;int stack=nv,oldlocal=local,oldcalls=calls,oldd=evaldepth;guard=j;
 if(!__builtin_setjmp(j))exec(t.a);
 else{guard=save;flow=0;nv=stack;local=oldlocal;calls=oldcalls;evaldepth=oldd;bindvar(t.key,text(errtext),0,0);exec(t.b);nv=stack;}
 guard=save;
}
static void retryBlock(Inst t){volatile I left=num(eval(t.a)),delay=num(eval(t.b));if(left<=0||delay<0||delay>86400000)fail("retry range");void*j[5],*save=guard;int stack=nv,l=local,c=calls,d=evaldepth;guard=j;if(__builtin_setjmp(j)){nv=stack;local=l;calls=c;evaldepth=d;flow=0;if(!--left){guard=save;fail(errtext);}pausems(delay);}exec(t.c);guard=save;}
#include "native.h"
static void exec(int x){
 if(!x)return;active=x;Inst t=code[x];int old=nv;
 if(profileOn)visits[x]++;
 if(debugOn&&t.op!=BLOCK&&stop130(t.line))breakpoint(t);
 switch(t.op){
 case IMPORT:if(t.a)sequence(code[t.a].a);break;
 case WATCH:{Var*v=find(t.key);if(!v||v->mode!=1)fail("watch requires var");v->formula=t.a;break;}
 case RETRY:retryBlock(t);break;
 case BLOCK:sequence(t.a);nv=old;break;
 case UNPACK:{
  V v=eval(t.b);int n=0;
  for(int p=t.a;p;p=code[p].next)n++;
  if(v.t!=LIST||v.o->n!=n)fail("Не совпадает число элементов при распаковке");
  int j=0;for(int p=t.a;p;p=code[p].next)bindvar(code[p].key,v.o->v[j++],t.c,0);
  break;
 }
 case DEF:{
  V v=nil;
  if(t.b==3&&exists(setting(t.key)))v=parsejson(readf(setting(t.key),0));
  else if(t.b!=2)v=eval(t.a);
  bindvar(t.key,v,t.b,t.b==2?t.a:0);break;
 }
 case SET:assign(t.a,eval(t.b),sym[t.key]);break;
 case EXPR:eval(t.a);break;
 case IF:exec(truth(eval(t.a))?t.b:t.c);break;
 case LOOP:{
  V a=t.a?eval(t.a):integer(0);
  int second=code[t.c].key;
  int dict=!t.b&&a.t==OBJ&&a.o->cls==0;
  if(!t.b&&a.t!=LIST&&!dict)fail("for ожидает список или словарь");
  if(second&&(!t.key||t.b))fail("Недопустимая пара в цикле");
  I i=t.b?num(a):0,end=t.b?num(eval(t.b)):a.o->n;
  I step=code[t.c].b?num(eval(code[t.c].b)):1;
  if(!step)fail("step не может быть 0");
  if(!second&&!dict&&step==1&&fastLoop(t,a,i,end))break;
  if(t.key)bindvar(t.key,nil,0,0);
  if(second)bindvar(second,nil,0,0);
  for(;step>0?i<end:i>end;){
   if(!t.b&&i>=a.o->n)break;
   if(t.key)vars[old].val=dict?text(a.o->keys[i]):t.b||second?integer(i):a.o->v[i];
   if(second)vars[old+1].val=a.o->v[i];
   exec(t.c);if(flow==1)break;int s=flow;flow=0;if(s==2)break;
   if(__builtin_add_overflow(i,step,&i))break;
  }nv=old;break;
 }
 case WHILE:while(truth(eval(t.a))){exec(t.b);if(flow==1)break;int s=flow;flow=0;if(s==2)break;}break;
 case RETURN:ret=eval(t.a);flow=1;break;
 case BREAK:flow=2;break;case CONTINUE:flow=3;break;
 case TRY:attempt(t);break;
 case MEASURE:{I begin=ms();S label=str(eval(t.a));exec(t.b);printf("%s: " FMT " ms\n",label,ms()-begin);break;}
 case TIMER:schedule(num(eval(t.a)),t.b,t.c);break;
 case FUNC:case CLASS:bindvar(t.key,(V){t.op==FUNC?FN:TYPE,.i=x},0,0);break;
 }
}
// Iterative marking avoids native stack overflow on deep list graphs.
static Object **work15;static size_t workCap15,workLen15;
static void visit15(V v){
 if(v.t==TEXT)mark(v.s);
 if((v.t==OBJ||v.t==LIST)&&mark(v.o)){
  if(workLen15==workCap15){
   workCap15=workCap15?workCap15*2:128;
   Object**next=malloc(workCap15*sizeof(Object*));if(!next)exit(90);
   if(workLen15)memcpy(next,work15,workLen15*sizeof(Object*));rawFree(work15);work15=next;
  }
  work15[workLen15++]=v.o;
 }
}
static void markval(V v){
 visit15(v);
 while(workLen15){
  Object*o=work15[--workLen15];
  mark(o->data);mark(o->keys);mark(o->slots);mark(o->v);
  for(int i=0;i<o->n;i++){if(o->keys)mark(o->keys[i]);visit15(o->v[i]);}
 }
}
static void collect(void){
 if(allocated<512000)return;
 for(int i=0;i<nv;i++)markval(vars[i].val);
 for(int i=0;i<pendingCount;i++)markval(pending[i]);
 for(int i=0;i<watching15;i++){markval(watch15[i]);markval(callbacks15[i]);}
 markval(ret);for(int i=1;i<=ns;i++)mark(sym[i]);sweep();
}
