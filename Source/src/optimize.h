// Fold closed integer operations. Preserve divide-by-zero for runtime try/catch.
static void optimize(void){
 for(int i=1;i<=nc;i++){
  Inst *p=code+i;
  if(p->op!=BINARY||code[p->a].op!=NUM||code[p->b].op!=NUM)continue;
  S op=sym[p->key];
  if(!eq(op,"+")&&!eq(op,"-")&&!eq(op,"*")&&!eq(op,"/")&&!eq(op,"%"))continue;
  V a=eval(p->a),b=eval(p->b);if(a.t!=INT||b.t!=INT)continue;
  if((*op=='/'||*op=='%')&&(!b.i||(b.i==-1&&a.i==INT64_MIN)))continue;
  V r=mathop(op,a,b);
  p->key=id(str(r));p->op=NUM;p->a=1;p->b=0;
 }
}
// Text view of the actual indexed representation used by KXB3.
static void dumpIR15(void){
 static S names[]={"NONE","BLOCK","STR","NUM","REF","ARR","MAP","FUNC","CLASS","GET","INDEX","CALL","UNARY","BINARY","COND","DEF","SET","IF","LOOP","WHILE","RETURN","BREAK","CONTINUE","TRY","TIMER","MEASURE","IMPORT","EXPR","SAFE","WATCH","RETRY","UNPACK","BLOB","MATCH","DEFER","AWAIT"};
 printf("KXB3 root=%d nodes=%d\nid op key a b c next line\n",root,nc);
 for(int i=1;i<=nc;i++){
 Inst t=code[i];
 printf("%d %s %d %d %d %d %d %d",i,names[t.op],t.key,t.a,t.b,t.c,t.next,t.line);
 if(t.key&&t.op!=STR&&t.op!=BLOB)printf("  %.70s",sym[t.key]);putchar(10);
 }
}
