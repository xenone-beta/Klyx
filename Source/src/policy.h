// Function annotations are opt-in. Cache only positional integer calls
// with an integer or boolean result. The table contains no heap references.
typedef struct {int fn,n;I keys[4];V value;} Memo;
static Memo memo[1024];
static struct Rate {I start,count;} rates[MAXCODE];
static int scalarCall(int,V*,int,int*,V*);
static V callBody(V,V*,int,int*,V);
static V watch15[512],callbacks15[512];static int watching15;
static V pending[4096];static int pendingCount;
static void queueTask(V t){
 t.o->frozen=1;
 if(t.o->v[1].t==LIST)t.o->v[1].o->frozen=1;
  if(pendingCount>=4096){
   int retained=0;
   for(int i=0;i<pendingCount;i++)if(!pending[i].o->size)pending[retained++]=pending[i];
   pendingCount=retained;
   if(pendingCount>=4096)fail("Task queue limit");
  }
 pending[pendingCount++]=t;
}
static int joinParallel(Object*);
static int pump16(Object*);
static int workerPending16(Object*);
static V awaitTask(V task){
 if(task.t!=OBJ||task.o->cls!=-6)fail("await expects task");
 Object*o=task.o;
 if(!o->size&&o->v[0].t==INT){
  while(!o->size&&o->v[0].i>ms()){if(!pump16(o))pausems(1);}
  if(o->size==3)fail(o->v[2].s);
  o->size=2;return o->v[2]=boolean(1);
 }
 while(!o->size&&workerPending16(o)){if(!pump16(o))pausems(1);}
 if(!o->size)joinParallel(o);
 if(o->size==2)return o->v[2];
 if(o->size==1)fail("Task cycle");
 if(o->size==3)fail(o->v[2].s);
 o->size=1;
 void*j[5],*save=guard;guard=j;
 if(__builtin_setjmp(j)){guard=save;o->v[2]=text(errtext);o->size=3;fail(errtext);}
 Object*args=o->v[1].o;
 if(o->n==4){
 if(evaldepth>96)fail("Continuation depth");
 evaldepth++;V value=awaitTask(o->v[3]);evaldepth--;
 if(args->n)fail("Modified continuation arguments");append(args,0,value);
 }
 V result=callBody(o->v[0],args->v,args->n,0,nil);
 guard=save;o->v[2]=result;o->size=2;return result;
}
static V call(V fn,V*a,int n,int*keys,V receiver){
 if(fn.t!=FN||!code[fn.i].c)return callBody(fn,a,n,keys,receiver);
 Inst spec=code[code[fn.i].c];
 if(spec.key&&(eq(sym[spec.key],"strict")||eq(sym[spec.key],"typed")))return callBody(fn,a,n,keys,receiver);
 if(spec.key&&eq(sym[spec.key],"async")){
  V t=object(OBJ),args=object(LIST);t.o->cls=-6;
  for(int i=0;i<n;i++){if(keys&&keys[i])fail("async uses positional arguments");append(args.o,0,a[i]);}
  put(t,"function",fn);put(t,"arguments",args);put(t,"result",nil);
  queueTask(t);return t;
 }
 if(spec.key&&eq(sym[spec.key],"native")){
  V output=nil;if(receiver.t==NIL&&scalarCall(fn.i,a,n,keys,&output))return output;
  return callBody(fn,a,n,keys,receiver);
 }
 if(spec.b){
  I max=num(eval(spec.a)),period=num(eval(spec.b)),now=ms();
  struct Rate*r=rates+fn.i;
  if(now-r->start>=period){r->start=now;r->count=0;}
  if(r->count>=max)fail("Превышен лимит вызовов");
  r->count++;return callBody(fn,a,n,keys,receiver);
 }
 if(n>4||receiver.t!=NIL)return callBody(fn,a,n,keys,receiver);
 U h=fn.i;
 for(int i=0;i<n;i++){
  if((keys&&keys[i])||a[i].t!=INT)return callBody(fn,a,n,keys,receiver);
  h=(h^(U)a[i].i)*1099511628211ULL;
 }
 Memo*m=&memo[h%1024];
 if(m->fn==fn.i&&m->n==n){
  int i=0;while(i<n&&m->keys[i]==a[i].i)i++;
  if(i==n)return m->value;
 }
 V result=callBody(fn,a,n,keys,receiver);
 if(result.t==INT||result.t==BOOL){
  m->fn=fn.i;m->n=n;m->value=result;
  for(int i=0;i<n;i++)m->keys[i]=a[i].i;
 }
 return result;
}
