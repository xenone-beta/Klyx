#ifndef KWIN
#include <sys/stat.h>
#endif
static I boundLiteral(int x){
 if(!x||code[x].op!=NUM||eval(x).t!=INT)fail("aot: range bounds must be integer literals");return eval(x).i;
}
static void aotBuild(S path,S output){
 selfOpt=1;compileSelf(path,0);staticPass();optimize();int entry=0,term=0,mainFn=0;
 int head=0,tail=0,functions=0,ft=0;
 for(int x=code[root].a,next;x;x=next){
 next=code[x].next;code[x].next=0;
 if(code[x].op!=FUNC){if(tail)code[tail].next=x;else head=x;tail=x;continue;}
 if(ft)code[ft].next=x;else functions=x;ft=x;
 if(eq(sym[code[x].key],"main")){if(entry||code[x].a)fail("aot: expected main()");mainFn=x;entry=code[x].b;}
 else term=x;}
 if(head){
 if(mainFn){int call=node(CALL,0,node(REF,id("main"),0,0,0),0,0);code[tail].next=node(RETURN,0,call,0,0);}
 entry=node(BLOCK,0,head,0,0);mainFn=node(FUNC,0,0,entry,0);
 }
 code[root].a=functions;
 if(code[entry].op==BLOCK)entry=code[entry].a;
 if(!mainFn)fail("aot: expected main()");
 int win=ends(output,".exe");Kernel storage={.grow=1,.index=-1,.total=-1},*g=&storage;
 target125=win?2:1;
 Inst v=code[code[entry].a];
#define OP(x) emitBytes(g,x,sizeof(x)-1)
 if(code[entry].op==RETURN&&!code[entry].next&&v.op==CALL&&code[v.a].op==REF&&eq(sym[code[v.a].key],"sumRange")){
 OP("\xf3\x0f\x1e\xfa");
 int p=v.b,a=code[p].next,b=code[a].next;
 if(!term||code[p].op!=REF||code[p].key!=code[term].key||!b||code[b].next)fail("aot: sumRange(term, start, end)");
 I lo=boundLiteral(a),hi=boundLiteral(b);if(lo>=hi)fail("aot: expected nonempty range");
 OP("\x49\xb8");emitBytes(g,&lo,8);OP("\x48\xb9");emitBytes(g,&hi,8);OP("\x45\x31\xc9");
 if(!kernelBody(term,g))fail("aot: unsupported range expression");

 if(win){OP("\xc3");}else{OP("\x89\xc7\xb8\x3c\x00\x00\x00\x0f\x05");}
 }else program64(g,mainFn,0,0,!win);
#undef OP
 if(g->bad)fail("aot: expression too large");
 int size=512+((g->len+511)&~511);int rva=4096+((g->len+4095)&~4095);
 S data=alloc(size+512);
 if(numImports125){
 for(int i=0;i<numImports125;i++){
 int at=imports125[i]/4,off=rva+80+(imports125[i]%4)*8-4096-at-4;
 memcpy(g->buf+at,&off,4);
 }
 S b=data+size;
 int pos[]={0,12,16,40,48,56,64,80,88,96,104},val[]={40,208,80,128,148,164,188,128,148,164,188};
 for(int i=0;i<11;i++){int a=rva+val[i];memcpy(b+pos[i],&a,4);}
 strcpy(b+190,"ExitProcess");strcpy(b+208,"KERNEL32.dll");strcpy(b+130,"GetStdHandle");strcpy(b+150,"WriteFile");strcpy(b+166,"SetConsoleOutputCP");
 size+=512;
 }
 memcpy(data+512,g->buf,g->len);
 // Run KXC a second time to lay out the platform header.
 memset(cachedNumber,0,(nc+1)*sizeof(V));
 memset(globalSlots,0,(ns+1)*sizeof(int));globalDirty=1;
 memset(hashes,0,sizeof hashes);memset(sym+1,0,ns*sizeof(S));
 nc=ns=active=root=globals=nv=local=calls=evaldepth=flow=0;ret=nil;
 S args[]={"<image>",win?(numImports125?"PEIO":"PE"):"ELF",str(integer(g->len))};
 appargc=3;appargv=args;compilingSelf=1;
 unpack((S)seed,sizeof seed);run();compilingSelf=0;
 if(captured.n!=512)fail("KXC: invalid executable header");
 memcpy(data,captured.p,512);
 if(!make(output,data,size))fail("aot: choose new output");
#ifndef KWIN
 if(!win&&chmod(output,0755))fail("chmod failed");
#endif
 printf("AOT x64 %s, %d bytes\n",win?"PE":"ELF",size);
}
