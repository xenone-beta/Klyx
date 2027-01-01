// Fixed, immutable postfix programs for non-x86 and --no-jit workers.
// No references to the VM heap, shared globals or mutable arguments.
typedef struct {int n,mode;unsigned char op[256];U imm[256];} Work150;
static void emit150(Work150*w,int op,U value){
 if(w->n>=256)fail("portable worker expression limit");
 w->op[w->n]=op;w->imm[w->n++]=value;
}
static void lower150(Work150*w,int x,int params,V*args,int depth){
 if(!x||depth>48)fail("portable worker: expression nesting");
 Inst t=code[x];S k=sym[t.key];
 if(t.op==NUM){V v=eval(x);if(v.t!=INT)fail("worker expects integer");emit150(w,'c',v.i);return;}
 if(t.op==REF){
  int i=0;
  for(int p=params;p;p=code[p].next,i++)if(code[p].key==t.key){
   if(w->mode==1)emit150(w,'c',args[i].i);else emit150(w,'i',0);
   return;
  }
  fail("portable worker: unknown parameter");
 }
 if(t.op==UNARY&&eq(k,"-")){lower150(w,t.a,params,args,depth+1);emit150(w,'n',0);return;}
 if(t.op!=BINARY||!(eq(k,"+")||eq(k,"-")||eq(k,"*")))fail("portable worker expects integer + - *");
 lower150(w,t.a,params,args,depth+1);lower150(w,t.b,params,args,depth+1);emit150(w,*k,0);
}
static Work150 portable150(int id,V*args,int argc,int mode){
 Inst f=code[id];int i=0;
 for(int p=f.a;p;p=code[p].next,i++){
  if(code[p].a||i>=argc||(mode==1&&args[i].t!=INT))fail("portable worker: invalid argument");
 }
 int r=f.b;if(code[r].op==BLOCK)r=code[r].a;
 if(i!=argc||!r||code[r].op!=RETURN||code[r].next)fail("portable worker: expected one return and matching arity");
 Work150 w={.mode=mode};lower150(&w,code[r].a,f.a,args,0);return w;
}
static U compute150(const Work150*w,I index){
 U stack[64];int sp=0;
 for(int i=0;i<w->n;i++)switch(w->op[i]){
 case 'c':stack[sp++]=w->imm[i];break;
 case 'i':stack[sp++]=index;break;
 case 'n':stack[sp-1]=0-stack[sp-1];break;
 case '+':sp--;stack[sp-1]+=stack[sp];break;
 case '-':sp--;stack[sp-1]-=stack[sp];break;
 case '*':sp--;stack[sp-1]*=stack[sp];break;
 }
 return stack[0];
}
