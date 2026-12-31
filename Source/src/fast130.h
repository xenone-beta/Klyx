// Unbox only closed int -> int bodies with no effects except local arithmetic.
static int fastCount;
static int math130(int x,int d){
 if(!x||d>35)return 0;
 Inst t=code[x];S k=sym[t.key];
 if(t.op==REF)return !eq(k,"true")&&!eq(k,"false")&&!eq(k,"null");
 if(t.op==NUM)return eval(x).t==INT;
 if(t.op==UNARY)return eq(k,"-")&&math130(t.a,d+1);
 if(t.op!=BINARY)return 0;
 if(eq(k,"/")||eq(k,"%")){if(code[t.b].op!=NUM||eval(t.b).t!=INT||eval(t.b).i<=0)return 0;}
 else if(!eq(k,"+")&&!eq(k,"-")&&!eq(k,"*"))return 0;
 return math130(t.a,d+1)&&math130(t.b,d+1);
}
static int kernelBlock130(int x,int d,int*slots){
 if(d>16||code[x].op!=BLOCK)return 0;
 for(int i=code[x].a;i;i=code[i].next){
 Inst t=code[i];S k=sym[t.key];
 if(t.op==DEF&&t.b<=1&&math130(t.a,0)){(*slots)++;continue;}
 if(t.op==SET&&code[t.a].op==REF&&(eq(k,"=")||eq(k,"+=")||eq(k,"-=")||eq(k,"*="))&&math130(t.b,0))continue;
 if(t.op==RETURN&&!t.next&&d==0&&math130(t.a,0))return 1;
 if(t.op==LOOP&&t.b&&!code[t.c].b&&(!t.a||math130(t.a,0))&&math130(t.b,0)){
 *slots+=2;if(!kernelBlock130(t.c,d+1,slots))return 0;continue;}
 return 0;
 }return d!=0;
}
static int fast130(Machine*m,int fn){
 Inst f=code[fn],s=code[f.c],arg=code[f.a];int slots=0;
 if(!eq(sym[s.key],"typed")||!eq(sym[code[s.b].key],"int")||!f.a||arg.next||arg.a||!arg.c||!eq(sym[code[arg.c].key],"int"))return 0;
 if(code[f.b].op==RETURN){if(!math130(code[f.b].a,0))return 0;}
 else if(!kernelBlock130(f.b,0,&slots)||slots>50)return 0;
 Kernel g={.grow=1};program64(&g,fn,0,-2,0);
 E("\x48\x8d\x05");int patch=hole64(m);push127(m);load130(m,0);push127(m);call127(m,api_kernel);leave130(m);
 fix64(m,patch,HERE);emitBytes(m->g,g.buf,g.len);if(g.buf!=g.small)free(g.buf);fastCount++;return 1;
}
