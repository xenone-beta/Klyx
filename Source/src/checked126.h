// The unsigned comparison rejects negative indices too. Never emit a load
// until the address has been checked. The failure path does not return.
static void bounds126(Machine*m,int length){
 M("\x48\x3d");word64(m,length);M("\x0f\x82");int ok=hole64(m);
 literal125(m,"Klyx: array index out of bounds\n");
 if(target125==1){M("\xbf\x46\0\0\0\xb8\x3c\0\0\0\x0f\x05");}
 else{M("\x48\x83\xe4\xf0\x48\x83\xec\x20\xb9\x46\0\0\0");import125(m,3);}
 M("\x0f\x0b");fix64(m,ok,POS);
}
static int bool126(Machine*m,int x){
 Inst t=code[x];S k=sym[t.key];
 if(t.op==REF)return eq(k,"true")||eq(k,"false")||lookup64(m,t.key).logical;
 if(t.op==UNARY)return eq(k,"!");
 return t.op==BINARY&&(eq(k,"&&")||eq(k,"||")||eq(k,"==")||eq(k,"!=")||eq(k,"<")||eq(k,">")||eq(k,"<=")||eq(k,">="));
}
// Stream text concatenations without allocating temporary strings.
static int text126(Machine*m,int p,int depth){
 if(depth>64)fail("native: text nesting limit");
 Inst t=code[p];S k=sym[t.key];
 if(t.op==STR)return 1;
 if(t.op==REF)return !eq(k,"true")&&!eq(k,"false")&&lookup64(m,t.key).length<0;
 if(t.op==CALL)return code[t.a].op==REF&&eq(sym[code[t.a].key],"str");
 if(t.op==COND)return text126(m,t.b,depth+1)&&text126(m,t.c,depth+1);
 return t.op==BINARY&&eq(k,"+")&&(text126(m,t.a,depth+1)||text126(m,t.b,depth+1));
}
static void value126(Machine*m,int p,int depth){
 if(depth>64)fail("native: print nesting limit");
 Inst t=code[p];S k=sym[t.key];
 if(t.op==STR)literal125(m,k);
 else if(t.op==REF&&text126(m,p,0))literal125(m,sym[-lookup64(m,t.key).length]);
 else if(t.op==COND){
 expr64(m,t.a);M("\x48\x85\xc0\x0f\x84");int no=hole64(m);
 value126(m,t.b,depth+1);M("\xe9");int done=hole64(m);
 fix64(m,no,POS);value126(m,t.c,depth+1);fix64(m,done,POS);
 }else if(t.op==CALL&&text126(m,p,0)){
 if(!t.b||code[t.b].next)fail("native: str expects one argument");
 value126(m,t.b,depth+1);
 }else if(t.op==BINARY&&text126(m,p,0)){
 value126(m,t.a,depth+1);value126(m,t.b,depth+1);
 }else if(bool126(m,p)){
 expr64(m,p);M("\x48\x85\xc0\x0f\x84");int no=hole64(m);literal125(m,"true");M("\xe9");int done=hole64(m);fix64(m,no,POS);literal125(m,"false");fix64(m,done,POS);
 }else{expr64(m,p);decimal125(m);}
}
static void print125(Machine*m,int arg){
 for(int p=arg;p;p=code[p].next){if(p!=arg)literal125(m," ");value126(m,p,0);}
 literal125(m,"\n");
}
