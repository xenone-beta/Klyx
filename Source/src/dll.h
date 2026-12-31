// Fixed numerical interface for a library compiled from Klyx functions.
#ifdef KWIN
static H currentDLL;
int KlyxEntry(H module,int reason,H reserved){if(reason==1)currentDLL=module;return 1;}
#endif
static int ready;
int KlyxCall(const char *symbol,const I *args,int count,I *out){
 if(!symbol||!out||count<0||count>32||(count&&!args))return -1;
 void*jump[5];guard=jump;
 if(__builtin_setjmp(jump)){guard=0;nv=globals;calls=evaldepth=flow=0;local=0;return -2;}
 if(!ready){
#ifdef KWIN
  W*file=alloc(65536);GetModuleFileNameW(currentDLL,file,32768);self=utf(file);
#endif
  sym[0]="";
  if(!embedded()){guard=0;return -3;}
  for(int p=code[root].a;p;p=code[p].next){
   if(code[p].op!=FUNC)fail("A DLL accepts function declarations only");
   exec(p);
  }
  globals=nv;ready=1;
 }
 V a[32];for(int i=0;i<count;i++)a[i]=integer(args[i]);
 for(int i=0;i<globals;i++)if(eq(sym[vars[i].k],(S)symbol)){
  V v=call(vars[i].val,a,count,0,nil);guard=0;
  if(v.t!=INT&&v.t!=BOOL)return -4;*out=v.i;return 0;
 }
 guard=0;return -5;
}
