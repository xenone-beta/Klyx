// Private x64 calling convention. Arguments pushed left-to-right, result in RAX.
// Only volatile registers and RBP (saved by each callee) are used.
typedef struct {int key,slot,mut,length,logical;} Local64;
typedef struct {Kernel*g;Local64 vars[96];int loops,njump,jump[1024],current,body,count,slots,depth,fn[64],start[64],busy[64],nf,patch[256],target[256],np;} Machine;
#define M(s) emitBytes(m->g,s,sizeof(s)-1)
#define POS (m->g->len)
static void word64(Machine*m,int i){emitBytes(m->g,&i,4);}
static int hole64(Machine*m){int p=POS;word64(m,0);return p;}
static void fix64(Machine*m,int p,int dest){int d=dest-p-4;if(m->g->bad||p<0||p+4>POS)fail("native code exceeds 1 MiB");memcpy(m->g->buf+p,&d,4);}
static void imm64(Machine*m,I v){M("\x48\xb8");emitBytes(m->g,&v,8);}
static Local64 lookup64(Machine*m,int key){
 for(int j=m->count-1;j>=0;j--)if(m->vars[j].key==key)return m->vars[j];
 fail(cat("native: unknown local ",sym[key]));return (Local64){0};
}
static int local64(Machine*m,int key,int mut,int slot){
 if(m->count>=96||m->slots>=64)fail("native: locals limit");
 if(!slot)slot=-8*++m->slots;
 m->vars[m->count++]=(Local64){key,slot,mut,0,0};return slot;
}
static void store64(Machine*m,int slot){M("\x48\x89\x85");word64(m,slot);}
static void load64(Machine*m,int slot){M("\x48\x8b\x85");word64(m,slot);}
static int function64(Machine*m,int fn){
 for(int i=0;i<m->nf;i++)if(m->fn[i]==fn)return i;
 if(m->nf>=64)fail("native: too many helpers");
 int n=m->nf++;m->fn[n]=fn;return n;
}
static void invoke64(Machine*m,int fn,int n){
 int total=0;for(int p=code[fn].a;p;p=code[p].next)total++;
 if(n!=total||n>16||m->np>=256)fail("native: check argument count or call limit");
 int dest=function64(m,fn);
 M("\xe8");m->target[m->np]=dest;m->patch[m->np++]=hole64(m);
 if(n){M("\x48\x81\xc4");word64(m,n*8);}
}
static void op64(Machine*m,S k){
 if(eq(k,"+")||eq(k,"+=")){M("\x48\x01\xc8");}
 else if(eq(k,"-")||eq(k,"-=")){M("\x48\x29\xc8");}
 else if(eq(k,"*")||eq(k,"*=")){M("\x48\x0f\xaf\xc1");}
 else if(eq(k,"/")||eq(k,"%")){M("\x48\x99\x48\xf7\xf9");if(*k=='%'){M("\x48\x89\xd0");}}
 else{
 int cc=eq(k,"==")?148:eq(k,"!=")?149:eq(k,"<")?156:eq(k,"<=")?158:eq(k,">")?159:eq(k,">=")?157:0;
 if(!cc)fail(cat("native: unsupported operator ",k));
 M("\x48\x39\xc8\x0f");unsigned char byte=cc;emitBytes(m->g,&byte,1);M("\xc0\x48\x0f\xb6\xc0");}
}
static void expr64(Machine*,int);
#include "console125.h"
#include "checked126.h"
static void expr64(Machine*m,int x){
 if(!x||++m->depth>64||m->g->bad)fail("native: missing or too complex expression");
 active=x;Inst t=code[x];S k=sym[t.key];
 if(t.op==NUM&&eval(x).t==INT)imm64(m,eval(x).i);
 else if(t.op==REF){if(eq(k,"true")||eq(k,"false"))imm64(m,*k=='t');else {Local64 v=lookup64(m,t.key);if(v.length)fail("native: expected scalar");load64(m,v.slot);}}
 else if(t.op==INDEX&&code[t.a].op==REF&&code[t.b].op==NUM){
 Local64 v=lookup64(m,code[t.a].key);V index=eval(t.b);
 if(index.t!=INT||index.i<0||index.i>=v.length)fail("native: array index out of bounds");
 load64(m,v.slot+8*index.i);
 }
 else if(t.op==CALL&&code[t.a].op==REF&&(eq(sym[code[t.a].key],"getOr")||eq(sym[code[t.a].key],"len"))&&code[t.b].op==REF){
 Local64 v=lookup64(m,code[t.b].key);int i=code[t.b].next,d=code[i].next;
 if(v.length<0&&eq(sym[code[t.a].key],"len")&&!i){imm64(m,strlen(sym[-v.length]));m->depth--;return;}
 if(v.length<=0)fail("native: expected local array");
 if(eq(sym[code[t.a].key],"len")){if(i)fail("native: len(array)");imm64(m,v.length);}
 else{
 if(!i||!d||code[d].next)fail("native: getOr(array,index,default)");
 expr64(m,i);M("\x50");expr64(m,d);M("\x59\x48\x81\xf9");word64(m,v.length);
 M("\x0f\x83");int skip=hole64(m);M("\x48\x8b\x84\xcd");word64(m,v.slot);fix64(m,skip,POS);
 }}
 else if(target125&&t.op==INDEX&&code[t.a].op==REF){
 Local64 v=lookup64(m,code[t.a].key);if(v.length<=0)fail("native: local array required");
 expr64(m,t.b);bounds126(m,v.length);M("\x48\x8b\x84\xc5");word64(m,v.slot);
 }
 else if(t.op==UNARY&&eq(k,"!")){
 expr64(m,t.a);M("\x48\x85\xc0\x0f\x94\xc0\x0f\xb6\xc0");
 }
 else if(t.op==BINARY&&(eq(k,"&&")||eq(k,"||"))){
 expr64(m,t.a);M("\x48\x85\xc0");if(*k=='&'){M("\x0f\x84");}else{M("\x0f\x85");}
 int skip=hole64(m);expr64(m,t.b);M("\x48\x85\xc0");fix64(m,skip,POS);
 M("\x0f\x95\xc0\x0f\xb6\xc0");
 }
 else if(t.op==COND){
 expr64(m,t.a);M("\x48\x85\xc0\x0f\x84");int alt=hole64(m);
 expr64(m,t.b);M("\xe9");int end=hole64(m);fix64(m,alt,POS);expr64(m,t.c);fix64(m,end,POS);
 }
 else if(t.op==UNARY&&eq(k,"-")){expr64(m,t.a);M("\x48\xf7\xd8");}
 else if(t.op==BINARY){
 if((*k=='/'||*k=='%')&&(code[t.b].op!=NUM||eval(t.b).t!=INT||eval(t.b).i<=0))fail("native: positive literal divisor required");
 expr64(m,t.a);M("\x50");expr64(m,t.b);M("\x48\x89\xc1\x58");op64(m,k);
 }else if(t.op==CALL&&code[t.a].op==REF){
 int fn=0,n=0;
 for(int p=code[root].a;p;p=code[p].next)if(code[p].op==FUNC&&code[p].key==code[t.a].key){if(fn)fail("native: duplicate function");fn=p;}
 if(!fn)fail(cat("native: unsupported call ",cat(sym[code[t.a].key],target125?" (try klyx build)":"")));
 for(int p=t.b;p;p=code[p].next){expr64(m,p);M("\x50");n++;}invoke64(m,fn,n);
 }else fail("native: expected integer expression");
 m->depth--;
}
static void finishLoop125(Machine*m,int base,int again){
 while(m->njump>base){int j=m->jump[--m->njump];fix64(m,j<0?-j:j,j<0?again:POS);}
 m->loops--;
}
static void statement64(Machine*m,int x){
 if(++m->depth>64||m->g->bad)fail("native: statement limit");
 active=x;Inst t=code[x];int count=m->count;
 if(t.op==BLOCK){for(int p=t.a;p;p=code[p].next)statement64(m,p);m->count=count;}
 else if(target125&&t.op==EXPR&&code[t.a].op==CALL&&code[code[t.a].a].op==REF&&eq(sym[code[code[t.a].a].key],"print"))print125(m,code[t.a].b);
 else if(t.op==RETURN){
 Inst val=code[t.a],fn=code[m->current];
 if(val.op==CALL&&code[val.a].op==REF&&code[val.a].key==fn.key&&fn.key){
  int n=0;for(int p=val.b;p;p=code[p].next){expr64(m,p);M("\x50");n++;}
  int arity=0;for(int p=fn.a;p;p=code[p].next)arity++;
  if(n!=arity)fail("native: tail call arity");
  for(int i=0;i<n;i++){M("\x58");store64(m,16+8*i);}
  M("\xe9");int jump=hole64(m);fix64(m,jump,m->body);
 }else{expr64(m,t.a);M("\xc9\xc3");}
 }
 else if(t.op==BREAK||t.op==CONTINUE){
 if(!m->loops||m->njump>=1024)fail("native: invalid loop jump");
 M("\xe9");m->jump[m->njump++]=(t.op==BREAK?1:-1)*hole64(m);
 }
 else if(target125&&t.op==DEF&&!t.b&&code[t.a].op==STR){
 local64(m,t.key,0,0);m->vars[m->count-1].length=-code[t.a].key;
 }
 else if(t.op==DEF&&code[t.a].op==ARR&&t.b<=1){
 int n=0;
 for(int p=code[t.a].a;p;p=code[p].next){if(++n+m->slots>64)fail("native: array frame limit");expr64(m,p);M("\x50");}
 if(!n)fail("native: empty array");
 m->slots+=n-1;int base=local64(m,t.key,0,0);m->vars[m->count-1].length=n;
 while(n){M("\x58");store64(m,base+8*--n);}
 }
 else if(t.op==DEF&&t.b<=1){
 expr64(m,t.a);int logical=bool126(m,t.a);store64(m,local64(m,t.key,t.b,0));m->vars[m->count-1].logical=logical;
 }
 else if(target125&&t.op==SET&&code[t.a].op==INDEX&&code[code[t.a].a].op==REF){
 Inst idx=code[t.a];Local64 v=lookup64(m,code[idx.a].key);
 if(v.length<=0)fail("native: local array required");
 expr64(m,t.b);M("\x50");expr64(m,idx.b);bounds126(m,v.length);
 M("\x4c\x8d\x94\xc5");word64(m,v.slot);M("\x58");
 if(!eq(sym[t.key],"=")){M("\x48\x89\xc1\x49\x8b\x02");op64(m,sym[t.key]);}
 M("\x49\x89\x02");
 }
 else if(t.op==SET&&code[t.a].op==REF){
 Local64 v=lookup64(m,code[t.a].key);if(!v.mut)fail("native: use var");if(target125&&v.logical!=bool126(m,t.b))fail("native: cannot change boolean type");
 expr64(m,t.b);if(!eq(sym[t.key],"=")){M("\x48\x89\xc1");load64(m,v.slot);op64(m,sym[t.key]);}store64(m,v.slot);
 }else if(t.op==IF||t.op==WHILE){
 int base=m->njump;if(t.op==WHILE)m->loops++;
 int begin=POS;expr64(m,t.a);M("\x48\x85\xc0\x0f\x84");int skip=hole64(m);
 statement64(m,t.b);m->count=count;
 if(t.op==WHILE){M("\xe9");int back=hole64(m);fix64(m,back,begin);}
 if(t.c){M("\xe9");int finish=hole64(m);fix64(m,skip,POS);statement64(m,t.c);fix64(m,finish,POS);}
 else fix64(m,skip,POS);if(t.op==WHILE)finishLoop125(m,base,begin);m->count=count;
 }else if(t.op==LOOP&&t.b&&!code[t.c].b){
 if(t.a)expr64(m,t.a);else imm64(m,0);
 int index=local64(m,-1,0,0);store64(m,index);
 expr64(m,t.b);int limit=local64(m,-2,0,0);store64(m,limit);
 m->vars[count].key=t.key;int begin=POS;load64(m,index);M("\x48\x3b\x85");word64(m,limit);M("\x0f\x8d");int skip=hole64(m);
 int base=m->njump;m->loops++;statement64(m,t.c);int again=POS;M("\x48\xff\x85");word64(m,index);M("\xe9");int back=hole64(m);fix64(m,back,begin);fix64(m,skip,POS);finishLoop125(m,base,again);m->count=count;
 }else fail(target125?"native: unsupported statement (try klyx build)":"native: unsupported statement");
 m->depth--;
}
static void cycle64(Machine*m,int i,int d){
 if(d>24||m->busy[i]==1)fail("native: recursive or deep call chain");
 if(m->busy[i]==2)return;m->busy[i]=1;
 for(int p=0;p<m->np;p++)if(m->patch[p]>=m->start[i]&&(i+1==m->nf||m->patch[p]<m->start[i+1]))cycle64(m,m->target[p],d+1);
 m->busy[i]=2;
}
static void program64(Kernel*g,int fn,V*args,int n,int linuxExit){
 g->grow=1;Machine*m=calloc(1,sizeof(Machine));if(!m)fail("allocation");track(m);m->g=g;
 M("\xf3\x0f\x1e\xfa");
 if(n==-2){M("\x51");n=1;}else if(n==-1){
#ifdef KWIN
 M("\x51");
#else
 M("\x57");
#endif
 n=1;
 }else for(int i=0;i<n;i++){if(args[i].t!=INT)fail("spawn: int arguments only");imm64(m,args[i].i);M("\x50");}
 invoke64(m,fn,n);
 if(linuxExit){M("\x89\xc7\xb8\x3c\x00\x00\x00\x0f\x05");}else{M("\xc3");}
 for(int j=0;j<m->nf;j++){
 Inst f=code[m->fn[j]],spec=code[f.c];
 if(f.c&&(!(eq(sym[spec.key],"typed")||eq(sym[spec.key],"strict"))||spec.a||!eq(sym[code[spec.b].key],"int")))fail("native: only integer functions");
 for(int p=f.a;p;p=code[p].next)if(code[p].c&&!eq(sym[code[code[p].c].key],"int"))fail("native: int parameters required");
 m->count=m->slots=0;m->start[j]=POS;
 M("\x55\x48\x89\xe5\x48\x81\xec");int frame=hole64(m);
 int cnt=0;for(int p=f.a;p;p=code[p].next)cnt++;
 for(int p=f.a;p;p=code[p].next){if(code[p].a)fail("native: no defaults");local64(m,code[p].key,1,16+8*--cnt);}
 int last=f.b;if(code[last].op==BLOCK)last=code[last].a;while(code[last].next)last=code[last].next;
 if((!target125||j!=0)&&code[last].op!=RETURN)fail("native: finish function with return");
 m->current=m->fn[j];m->body=POS;statement64(m,f.b);if(code[last].op!=RETURN){M("\x31\xc0\xc9\xc3");}if(g->bad)fail("native: code limit 1 MiB");
 int size=m->slots*8;memcpy(g->buf+frame,&size,4);
 }
 cycle64(m,0,0);
 for(int i=0;i<m->np;i++)fix64(m,m->patch[i],m->start[m->target[i]]);
 free(m);
}
#undef M
#undef POS
