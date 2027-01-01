// Patch RIP-relative calls after the native bodies have been emitted.
static int symbols130[MAXSYM],functions130[512],owner130[MAXCODE],begin130[MAXCODE];
static int functionsCount,fixups[4096],destinations[4096],fixCount,current130,classes130[256];
static void register130(int x,int owner){
 if(functionsCount==512)fail("native: too many functions");
 functions130[functionsCount++]=x;owner130[x]=owner;
}
static void discover130(int x,int depth){
 if(depth>80)fail("native: module nesting");
 for(;x;x=code[x].next){
 Inst t=code[x];
 if(t.op==IMPORT&&t.a){discover130(code[t.a].a,depth+1);continue;}
 if(t.op!=FUNC&&t.op!=CLASS)continue;
 if(symbols130[t.key]){active=x;fail(cat("Duplicate declaration: ",sym[t.key]));}
 symbols130[t.key]=x;
 if(t.op==FUNC)register130(x,0);
 else for(int i=t.b;i;i=code[i].next)register130(i,x);
 }}
static void expr127(Machine*,int);
static void block127(Machine*,int);
static void load130(Machine*m,int i){E("\x49\x8b\x85");word64(m,i*8);}
static void save130(Machine*m,int i){E("\x49\x89\x85");word64(m,i*8);}
static int bind130(int key,int mut,int cls){
 if(app.count>=256)fail("native: 256 local variables");
 int i=app.count++;app.keys[i]=key;app.mutable[i]=mut;classes130[i]=cls;return i;
}
static void number130(Machine*m,I n){imm64(m,n);push127(m);call127(m,api_number);}
static int method130(int cls,S name){
 if(cls)for(int x=code[cls].b;x;x=code[x].next)if(eq(sym[code[x].key],name))return x;
 return 0;
}
static int type130(int x){
 Inst t=code[x];
 if(t.op==REF&&!eq(sym[t.key],"true")&&!eq(sym[t.key],"false")&&!eq(sym[t.key],"null"))return classes130[slot127(t.key)];
 if(t.op==CALL&&code[t.a].op==REF){int f=symbols130[code[t.a].key];if(code[f].op==CLASS)return f;}
 return 0;
}
static int count130(int x){int n=0;for(;x;x=code[x].next)if(++n>1024)fail("native: argument limit");return n;}
static void user130(Machine*m,int fn,int args,int recv,int worker){
 if(!fn||code[fn].op!=FUNC)fail("native: expected function");
 int n=count130(args);
 if(n>count130(code[fn].a)||count130(code[fn].a)+(recv!=0)>32)fail(cat("native: argument count for ",sym[code[fn].key]));
 if(fixCount>=4096)fail("native: call limit");
 E("\x48\x8d\x05");destinations[fixCount]=fn;fixups[fixCount++]=hole64(m);push127(m);
 call127(m,api_listNew);
 if(recv){push127(m);if(recv<0)call127(m,api_mapNew);else expr127(m,recv);push127(m);call127(m,api_push);}
 int fields[32],bound[32]={0},total=0;
 for(int p=code[fn].a;p;p=code[p].next)fields[total++]=p;
 int nextArg=0;
 for(int x=args;x;x=code[x].next){
 int at=nextArg;
 if(code[x].op==DEF){at=0;while(at<total&&code[fields[at]].key!=code[x].key)at++;}
 else nextArg++;
 if(at>=total||bound[at])fail("native: unknown or duplicate argument");
 bound[at]=code[x].op==DEF?code[x].a:x;
 }
 int argIndex=0;
 for(int param=code[fn].a;param;param=code[param].next){
 int arg=bound[argIndex++],p=arg?arg:code[param].a;
 if(!p)fail("native: missing required argument");
 if(!arg&&code[p].op!=STR&&code[p].op!=NUM&&!(code[p].op==REF&&(eq(sym[code[p].key],"true")||eq(sym[code[p].key],"false")||eq(sym[code[p].key],"null"))))fail("native: default must be a literal");

 push127(m);expr127(m,p);push127(m);call127(m,api_push);}
 push127(m);
 call127(m,worker||eq(sym[code[code[fn].c].key],"async")?api_dispatch:api_invoke);
}
static void construct130(Machine*m,int cls,int args){
 int init=method130(cls,"init");
 if(init){user130(m,init,args,-1,0);return;}
 if(count130(args)!=count130(code[cls].a))fail("native: field count does not match constructor");
 call127(m,api_mapNew);
 for(int p=code[cls].a;p;p=code[p].next,args=code[args].next){
 push127(m);literal127(m,sym[code[p].key]);push127(m);expr127(m,args);push127(m);call127(m,api_storeItem);}
 if(code[cls].c){push127(m);call127(m,api_freeze);}
}
static void key130(Machine*m,Inst t){if(t.op==GET)literal127(m,sym[t.key]);else expr127(m,t.b);}
static void callExpr130(Machine*m,Inst t){
 Inst callee=code[t.a];S name=sym[callee.key];int recv=callee.op==GET?callee.a:0;
 int fn=recv?method130(type130(recv),name):symbols130[callee.key];
 if(recv&&(eq(name,"map")||eq(name,"filter")||eq(name,"any")||eq(name,"all"))){
 int cb=t.b,fnid=code[cb].op==FUNC?cb:code[cb].op==REF?symbols130[code[cb].key]:0;
 if(code[cb].next||code[fnid].op!=FUNC||count130(code[fnid].a)!=1||eq(sym[code[code[fnid].c].key],"async")||fixCount>=4096)fail("expected synchronous unary callback");
 if(fnid==cb)register130(cb,0);
 expr127(m,recv);push127(m);
 E("\x48\x8d\x05");destinations[fixCount]=fnid;fixups[fixCount++]=hole64(m);push127(m);
 number130(m,eq(name,"map")?0:eq(name,"filter")?1:eq(name,"any")?2:3);push127(m);call127(m,api_transform);return;
 }
 if(fn){if(code[fn].op==CLASS)construct130(m,fn,t.b);else user130(m,fn,t.b,recv,0);return;}
 if(!recv&&(eq(name,"serveLocal")||eq(name,"serveWeb"))){
 int cb=code[t.b].next,dest=symbols130[code[cb].key];
 if(count130(t.b)!=3||code[cb].op!=REF||code[dest].op!=FUNC||count130(code[dest].a)!=1||fixCount>=4096||eq(sym[code[code[dest].c].key],"async"))fail("serveLocal(port, handler, count): expected a synchronous named handler(path)");
 expr127(m,t.b);push127(m);
 E("\x48\x8d\x05");destinations[fixCount]=dest;fixups[fixCount++]=hole64(m);push127(m);
 expr127(m,code[cb].next);push127(m);call127(m,eq(name,"serveWeb")?api_webServer:api_serve);return;}
 if(!recv&&eq(name,"onComplete")){
 int cb=code[t.b].next,dest=symbols130[code[cb].key];
 if(!t.b||code[cb].op!=REF||code[cb].next||code[dest].op!=FUNC||count130(code[dest].a)!=1||fixCount>=4096)fail("onComplete(task, callback) needs a named unary function");
 expr127(m,t.b);push127(m);
 E("\x48\x8d\x05");destinations[fixCount]=dest;fixups[fixCount++]=hole64(m);push127(m);call127(m,api_observe);return;}
 if(!recv&&eq(name,"spawn")&&code[t.b].op==REF){
 user130(m,symbols130[code[t.b].key],code[t.b].next,0,1);return;}
 if(recv&&eq(name,"add"))name="push";
 if(eq(name,"assert"))name="checkValue";
 if(eq(name,"sqrt"))name="squareRoot";if(eq(name,"float"))name="asFloat";
 if(eq(name,"int"))name="asInt";
 int i=api_str;while(i<api_listNew&&(!eq(name,apiNames[i])||i==api_sweep||i==api_write))i++;
 if(recv&&eq(name,"remove"))i=api_listRemove;
 if(recv&&eq(name,"clear"))i=api_listClear;
 if(eq(name,"deepFreeze"))i=api_deepFreeze;
 if(i==api_listNew)fail(cat("native app: unknown function ",name));
 if(count130(t.b)+(recv!=0)!=arity127[i])fail(cat("native app: wrong argument count for ",name));
 if(recv){expr127(m,recv);push127(m);}
 for(int p=t.b;p;p=code[p].next){expr127(m,p);push127(m);}
 call127(m,i);
}
static void set130(Machine*m,Inst t){
 Inst a=code[t.a];S k=sym[t.key];
 int op=eq(k,"=")?0:eq(k,"+=")?api_add:eq(k,"-=")?api_sub:eq(k,"*=")?api_mul:eq(k,"/=")?api_divide:eq(k,"%=")?api_modulo:-1;
 if(op<0)fail("native: assignment operator");
 if(a.op==REF){
 int i=slot127(a.key);if(!app.mutable[i])fail("native: immutable variable");
 if(op){load130(m,i);push127(m);}expr127(m,t.b);
 if(op){push127(m);call127(m,op);}save130(m,i);
 }else if(a.op==INDEX||a.op==GET){
 expr127(m,a.a);push127(m);key130(m,a);push127(m);
 if(op){
 E("\x48\x8b\x44\x24\x08");push127(m);E("\x48\x8b\x44\x24\x08");push127(m);
 call127(m,api_loadItem);push127(m);}
 expr127(m,t.b);push127(m);if(op){call127(m,op);push127(m);}call127(m,api_storeItem);
 }else fail("native: assignment target");
}
static void loop130(Machine*m,Inst t){
 int base=app.count,jumps=m->njump;m->loops++;
 int index=bind130(t.b?t.key:0,0,0),limit=bind130(0,0,0);
 if(t.b&&t.a)expr127(m,t.a);else number130(m,0);save130(m,index);
 int item=-1,source=-1;
 if(t.b)expr127(m,t.b);
 else{source=bind130(0,0,0);item=bind130(t.key,0,0);expr127(m,t.a);save130(m,source);push127(m);call127(m,api_len);}
 save130(m,limit);
 int start=HERE;
 load130(m,index);push127(m);load130(m,limit);push127(m);call127(m,api_less);push127(m);call127(m,api_truthy);
 E("\x48\x85\xc0\x0f\x84");int stop=hole64(m);
 if(item>=0){load130(m,source);push127(m);load130(m,index);push127(m);call127(m,api_loadItem);save130(m,item);}
 block127(m,t.c);
 int again=HERE;load130(m,index);push127(m);number130(m,1);push127(m);call127(m,api_add);save130(m,index);
 call127(m,api_sweep);E("\xe9");int back=hole64(m);fix64(m,back,start);fix64(m,stop,HERE);finishLoop125(m,jumps,again);
 while(app.count>base){E("\x49\xc7\x85");word64(m,8*--app.count);word64(m,0);}
}
static void leave130(Machine*m){E("\x48\x83\xc4\x08\x41\x5d\x41\x5c\xc3");}
static void enter130(Machine*m){E("\xf3\x0f\x1e\xfa\x41\x54\x41\x55\x48\x83\xec\x08\x49\x89\xcc\x49\x89\xd5");}
