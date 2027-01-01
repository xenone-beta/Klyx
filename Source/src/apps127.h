#include "templates127.h"
enum {
#define X(n,k) api_##n,
#include "../runtime/api.def"
#undef X
 api_count
};
static char*apiNames[]={
#define X(n,k) #n,
#include "../runtime/api.def"
#undef X
};
static int arity127[]={
#define X(n,k) k,
#include "../runtime/api.def"
#undef X
};
typedef struct {Machine m;int keys[256],mutable[256],count,stack,depth;} App127;
static App127 app;
#define E(x) emitBytes(m->g,x,sizeof(x)-1)
#define HERE m->g->len
static void call127(Machine*m,int index){
 int n=arity127[index];
 if(n==3){E("\x41\x58");}
 if(n>=2){E("\x5a");}
 if(n){E("\x59");}
 app.stack-=n;
 int space=(app.stack&1)?40:32;
 E("\x48\x83\xec");unsigned char z=space;emitBytes(m->g,&z,1);
 E("\x41\xff\x94\x24");word64(m,index*8);
 E("\x48\x83\xc4");emitBytes(m->g,&z,1);
}
static void push127(Machine*m){E("\x50");app.stack++;}
static void literal127(Machine*m,S s){
 int n=strlen(s)+1;E("\x48\x8d\x05");word64(m,5);E("\xe9");word64(m,n);emitBytes(m->g,s,n);push127(m);call127(m,api_lit);
}
static int slot127(int key){
 for(int i=app.count-1;i>=0;i--)if(app.keys[i]==key)return i;
 fail(cat("native app: unknown variable ",sym[key]));return 0;
}
#include "link130.h"
#include "fast130.h"
#include "trace140.h"
static void expr127(Machine*m,int x){
 if(!x||++app.depth>80||m->g->bad)fail("native app: expression limit");
 Inst t=code[x];S k=sym[t.key];active=x;
 if(t.op==STR)literal127(m,k);
 else if(t.op==NUM&&eval(x).t==INT){imm64(m,eval(x).i);push127(m);call127(m,api_number);}
 else if(t.op==NUM){double xval=eval(x).f;I bits;memcpy(&bits,&xval,8);imm64(m,bits);push127(m);call127(m,api_realBits);}
 else if(t.op==REF){
 if(eq(k,"null"))call127(m,api_noValue);else if(eq(k,"true")||eq(k,"false")){imm64(m,*k=='t');push127(m);call127(m,api_boolean);}
 else{E("\x49\x8b\x85");word64(m,8*slot127(t.key));}
 }else if(t.op==ARR||t.op==MAP){
 call127(m,t.op==ARR?api_listNew:api_mapNew);
 for(int p=t.a;p;p=code[p].next){
 push127(m);if(t.op==MAP){literal127(m,sym[code[p].key]);push127(m);}
 expr127(m,t.op==MAP?code[p].a:p);push127(m);call127(m,t.op==MAP?api_storeItem:api_push);}
 }else if(t.op==GET&&!t.b&&eq(k,"length")){
 expr127(m,t.a);push127(m);call127(m,api_memberLength);
 }else if(t.op==GET||t.op==INDEX){
 expr127(m,t.a);push127(m);key130(m,t);push127(m);call127(m,t.op==GET&&t.b?api_optional:api_loadItem);
 }else if(t.op==CALL&&(code[t.a].op==REF||code[t.a].op==GET)){
 callExpr130(m,t);
 }else if(t.op==BINARY&&eq(k,"??")){
 expr127(m,t.a);push127(m);push127(m);call127(m,api_present);E("\x48\x85\xc0\x58\x0f\x85");app.stack--;
 int skip=hole64(m);expr127(m,t.b);fix64(m,skip,HERE);
 }else if(t.op==AWAIT){expr127(m,t.a);push127(m);call127(m,api_wait);}
 else if(t.op==UNARY&&eq(k,"!")){expr127(m,t.a);push127(m);call127(m,api_negate);}
 else if(t.op==UNARY&&eq(k,"-")){imm64(m,0);push127(m);call127(m,api_number);push127(m);expr127(m,t.a);push127(m);call127(m,api_sub);}
 else if(t.op==BINARY&&(eq(k,"&&")||eq(k,"||"))){
 expr127(m,t.a);push127(m);call127(m,api_truthy);E("\x48\x85\xc0");
 if(*k=='&'){E("\x0f\x84");}else{E("\x0f\x85");}int skip=hole64(m);
 expr127(m,t.b);push127(m);call127(m,api_truthy);fix64(m,skip,HERE);push127(m);call127(m,api_boolean);
 }else if(t.op==BINARY){
 int op=eq(k,"+")?api_add:eq(k,"-")?api_sub:eq(k,"*")?api_mul:eq(k,"/")?api_divide:eq(k,"%")?api_modulo:eq(k,"==")||eq(k,"!=")?api_equal:eq(k,"<")||eq(k,">")||eq(k,"<=")||eq(k,">=")?api_less:-1;
 if(op<0)fail(cat("native app: unsupported operator ",k));
 expr127(m,t.a);push127(m);expr127(m,t.b);push127(m);
 if(eq(k,">")||eq(k,"<=")){E("\x58\x59\x50\x51");}
 call127(m,op);
 if(eq(k,"!=")||eq(k,"<=")||eq(k,">=")){push127(m);call127(m,api_negate);}
 }else if(t.op==COND){
 expr127(m,t.a);push127(m);call127(m,api_truthy);E("\x48\x85\xc0\x0f\x84");int alt=hole64(m);
 expr127(m,t.b);E("\xe9");int done=hole64(m);fix64(m,alt,HERE);expr127(m,t.c);fix64(m,done,HERE);
 }else fail("native app: unsupported expression");
 app.depth--;
}
static int defers140[256],scope140[256],nd140,inCleanup140;
static void cleanup140(Machine*m,int base){
 if(nd140<=base)return;
 inCleanup140++;
 for(int i=nd140-1;i>=base;i--)block127(m,defers140[i]);
 inCleanup140--;
}
static void block127(Machine*m,int x){
 if(++app.depth>80)fail("native app: block depth");
 int base=app.count,mark140=nd140;
 for(;x;x=code[x].next){
 Inst t=code[x];active=x;
 emitTrace140(m,t);
 if(t.op==BLOCK)block127(m,t.a);
 else if(t.op==FUNC||t.op==CLASS)continue;
 else if(t.op==IMPORT&&t.a)block127(m,code[t.a].a);
 else if(t.op==UNPACK){
 int tmp=bind130(0,0,0);expr127(m,t.b);save130(m,tmp);push127(m);number130(m,count130(t.a));push127(m);call127(m,api_unpackSize);
 int idx=0;for(int v=t.a;v;v=code[v].next){
 for(int z=base;z<app.count;z++)if(app.keys[z]==code[v].key)fail("duplicate unpack binding");
 load130(m,tmp);push127(m);number130(m,idx++);push127(m);call127(m,api_loadItem);save130(m,bind130(code[v].key,t.c,0));}
 }
 else if(t.op==DEFER){
 if(inCleanup140||nd140==256)fail("nested defer or defer limit");
 scope140[nd140]=m->loops;defers140[nd140++]=t.a;
 }
 else if(t.op==RETURN&&current130){
 if(inCleanup140)fail("return inside defer");
 if(t.a)expr127(m,t.a);else call127(m,api_noValue);
 if(nd140){int tmp=bind130(0,0,0);save130(m,tmp);cleanup140(m,0);load130(m,tmp);app.count--;}
 leave130(m);
 }
 else if(t.op==LOOP)loop130(m,t);
 else if(t.op==BREAK||t.op==CONTINUE){
 if(inCleanup140)fail("jump inside defer");
 int z=nd140;while(z&&scope140[z-1]==m->loops)z--;cleanup140(m,z);
 if(!m->loops||m->njump>=1024)fail("native: invalid loop jump");
 E("\xe9");m->jump[m->njump++]=(t.op==BREAK?1:-1)*hole64(m);
 }
 else if(t.op==DEF&&t.b<=1){
 if(app.count==256)fail("native app: 256 local variables");
 for(int i=base;i<app.count;i++)if(app.keys[i]==t.key)fail("native app: duplicate name");
 expr127(m,t.a);int cls=type130(t.a);
 save130(m,bind130(t.key,t.b,cls));
 }else if(t.op==SET){set130(m,t);
 }else if(t.op==EXPR){
 Inst e=code[t.a];
 if(e.op==CALL&&code[e.a].op==REF&&eq(sym[code[e.a].key],"print")){
 for(int p=e.b;p;p=code[p].next){
 if(p!=e.b){literal127(m," ");push127(m);call127(m,api_write);}
 expr127(m,p);push127(m);call127(m,api_write);}
 literal127(m,"\n");push127(m);call127(m,api_write);
 }else expr127(m,t.a);
 }else if(t.op==IF||t.op==WHILE){
 int jumps=m->njump;if(t.op==WHILE)m->loops++;
 int start=HERE;expr127(m,t.a);push127(m);call127(m,api_truthy);
 E("\x48\x85\xc0\x0f\x84");int no=hole64(m);block127(m,t.b);
 if(t.op==WHILE){call127(m,api_sweep);E("\xe9");int jump=hole64(m);fix64(m,jump,start);}
 if(t.c){E("\xe9");int end=hole64(m);fix64(m,no,HERE);block127(m,t.c);fix64(m,end,HERE);}
 else fix64(m,no,HERE);
 if(t.op==WHILE)finishLoop125(m,jumps,start);
 }else fail("native app: unsupported statement, use klyx build for VM features");
 if(app.stack||m->g->bad)fail("native app: code limit");
 call127(m,api_sweep);
 }
 cleanup140(m,mark140);nd140=mark140;
 while(app.count>base){E("\x49\xc7\x85");word64(m,8*--app.count);word64(m,0);}
 app.depth--;
}
static int quiet130,check130,typed130,prune140;
static void application127(S path,S dst){
 selfOpt=!typed130;compileSelf(path,0);if(typed130){checkingNative130=1;staticPass();}optimize();Kernel g={.grow=1};Machine*m=&app.m;m->g=&g;
 discover130(code[root].a,0);
 enter130(m);block127(m,root);
 int entry=symbols130[id("main")];
 if(entry){user130(m,entry,0,0,0);push127(m);call127(m,api_exitCode);}else{call127(m,api_sweep);E("\x31\xc0");}leave130(m);
 int cursor=0;
 for(int i=0;prune140?cursor<fixCount:i<functionsCount;i++){
 current130=prune140?destinations[cursor++]:functions130[i];
 if(begin130[current130])continue;
 Inst f=code[current130];active=current130;
 begin130[current130]=HERE;enter130(m);app.count=0;
 if(!owner130[current130]&&!nojit&&fast130(m,current130))continue;
 if(owner130[current130])bind130(id("self"),0,owner130[current130]);
 for(int p=f.a;p;p=code[p].next){

 bind130(code[p].key,1,0);}
 block127(m,f.b);
 if(owner130[current130]&&eq(sym[f.key],"init"))load130(m,0);
 else call127(m,api_noValue);
 leave130(m);
 }
 for(int i=0;i<fixCount;i++)fix64(m,fixups[i],begin130[destinations[i]]);
 if(g.bad||g.len>262144)fail("native app: over 256 KiB code and literals");
 if(check130){printf("OK  %s  (native x64, %d bytes)\n",path,g.len);return;}
 int win=ends(dst,".exe");size_t size=win?sizeof image_win:sizeof image_linux;
 S data=alloc(size+8);memcpy(data,win?image_win:image_linux,size);
 memcpy(data+(win?start_win:start_linux),g.buf,g.len);
 memcpy(data+size,"KLYXN130",8);
 int reuse=0;
 if(exists(dst)){size_t oldSize=0;S old=readf(dst,&oldSize);reuse=old&&oldSize==size+8&&!memcmp(old,data,oldSize);}
 if(!reuse&&!saveoutput(dst,data,size+8))fail("native app: cannot write output or path is unmanaged");
#ifndef KWIN
 if(!win&&chmod(dst,0755))fail("chmod");
#endif
 if(!quiet130)printf("Klyx native app x64 %s, %d bytes of code + literals, %d integer kernels\n",win?"PE":"ELF",g.len,fastCount);
}
#undef HERE
#undef E
