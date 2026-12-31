// Numeric leaf functions use a pointer to an array of unboxed 64-bit operands.
// The compiler emits instructions only for closed arithmetic trees, in evaluation order.
static I nativeCalls;
#if defined(__x86_64__)
typedef struct {int id,kind,n,params[16];void*entry;} Scalar;
static Scalar scalar[256];static int scalarCount;
static int scalarExpr(Kernel*g,Scalar*f,int index,int reg,int depth){
 if(reg>5||depth>48||g->bad)return 0;
 Inst t=code[index];int fp=f->kind==REAL;
 if(t.op==NUM){
  V v=eval(index);if(!fp&&v.t!=INT)return 0;
  EMIT("\x48\xb8");
  if(!fp)emitBytes(g,&v.i,8);
  else{double x=dec(v);emitBytes(g,&x,8);EMIT("\x66\x48\x0f\x6e");unsigned char mod=0xc0+reg*8;emitBytes(g,&mod,1);}
  return v.t;
 }
 if(t.op==REF){
  int i=f->n-1;while(i>=0&&f->params[i]!=t.key)i--;if(i<0)return 0;
  if(fp){EMIT("\xf2\x41\x0f\x10");unsigned char mod=0x42+reg*8;emitBytes(g,&mod,1);}
  else{EMIT("\x49\x8b\x42");}
  unsigned char off=i*8;emitBytes(g,&off,1);return f->kind;
 }
 if(t.op!=BINARY)return 0;
 S op=sym[t.key];if(!eq(op,"+")&&!eq(op,"-")&&!eq(op,"*")&&!eq(op,"/"))return 0;
 if(*op=='/'&&(!fp||code[t.b].op!=NUM||!dec(eval(t.b))))return 0;
 int left=scalarExpr(g,f,t.a,reg,depth+1);if(!left)return 0;
 if(!fp){EMIT("\x50");}
 int right=scalarExpr(g,f,t.b,reg+fp,depth+1);if(!right)return 0;
 if(fp){
  if(left==INT&&right==INT)return 0;
  unsigned char cmd[4]={0xf2,0x0f,*op=='+'?0x58:*op=='-'?0x5c:*op=='*'?0x59:0x5e,0xc1+reg*9};
  emitBytes(g,cmd,4);
 }else{
  EMIT("\x49\x5b");
  if(*op=='+'){EMIT("\x4c\x01\xd8");}
  else if(*op=='-'){EMIT("\x49\x29\xc3\x4c\x89\xd8");}
  else{EMIT("\x49\x0f\xaf\xc3");}
 }
 return f->kind;
}
static void* scalarBuild(Scalar*f){
 Kernel temp={0},*g=&temp;
 Inst fn=code[f->id];int body=fn.b;
 if(code[body].op==BLOCK)body=code[body].a;
 if(code[body].op!=RETURN||code[body].next)return 0;
 EMIT("\xf3\x0f\x1e\xfa");
#ifdef KWIN
 EMIT("\x49\x89\xca");
#else
 EMIT("\x49\x89\xfa");
#endif
 if(scalarExpr(g,f,code[body].a,0,0)!=f->kind)return 0;
 if(f->kind==REAL){EMIT("\x66\x48\x0f\x7e\xc0");}
 EMIT("\xc3");return g->bad?0:publishCode(g);
}
#endif
static int scalarCall(int id,V*a,int n,int*keys,V*out){
#if defined(__x86_64__)
 if(nojit||n<1||n>16||calls>=180||(a->t!=INT&&a->t!=REAL))return 0;
 U values[16];for(int j=0;j<n;j++){
  if(a[j].t!=a->t||(keys&&keys[j]))return 0;
  memcpy(values+j,&a[j].i,8);
 }
 int i=0;while(i<scalarCount&&(scalar[i].id!=id||scalar[i].kind!=a->t))i++;
 if(i==256)return 0;Scalar*f=scalar+i;
 if(i==scalarCount){
  int pos=0;
  for(int p=code[id].a;p;p=code[p].next){
   if(pos==n)return 0;S key=sym[code[p].key];
   if(eq(key,"true")||eq(key,"false")||eq(key,"null"))return 0;
   f->params[pos++]=code[p].key;
  }
  if(pos!=n)return 0;
  f->id=id;f->kind=a->t;f->n=n;f->entry=scalarBuild(f);scalarCount++;
 }
 if(!f->entry||n!=f->n)return 0;
 U bits=((U(*)(U*))f->entry)(values);out->t=f->kind;memcpy(&out->i,&bits,8);nativeCalls++;return 1;
#else
 return 0;
#endif
}
