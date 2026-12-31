static int profileOn,debugOn,stops[64],nstops,mode130,stepDepth,frames130[182];
static I visits[MAXCODE];
static void addStop(S s){
 S end=0;I n=strtoll(s,&end,10);if(*end||n<1||n>2147483647||nstops==64)fail("debug --break LINE (up to 64)");
 stops[nstops++]=n;
}
static int stop130(int line){
 for(int i=0;i<nstops;i++)if(stops[i]==line)return 1;
 return mode130==0||(mode130==2&&calls<=stepDepth)||(mode130==3&&calls<stepDepth);
}
static void show130(int i){
 V v=vars[i].val;if(v.t==FN||v.t==TYPE)return;
 printf("  %s = ",sym[vars[i].k]);
 if(v.t==LIST||v.t==OBJ){
 Object*o=v.o;printf("%s(%d)",v.t==LIST?"list":"object",o->n);
 for(int j=0;j<o->n&&j<6;j++){
 V item=o->v[j];printf(" %s%.60s",o->keys&&o->keys[j]?cat(o->keys[j],"="):"",item.t==LIST?"[...]":item.t==OBJ?"{...}":str(item));}
 }else printf("%.140s",str(v));putchar(10);
}
static void breakpoint(Inst t){
 printf("%s:%d  [Enter] step  [n] next  [o] out  [c] continue  [bt] stack  [p NAME]  [q] quit\n",sym[t.file],t.line);
 for(int i=local;i<nv;i++)show130(i);
 for(;;){
 fflush(0);char line[192];int n=0,c;
 while((c=getchar())>=0&&c!='\n')if(c!='\r'&&n<191)line[n++]=c;
 line[n]=0;if(c<0&&!n){debugOn=0;return;}
 if(eq(line,"q"))exit(0);
 if(eq(line,"bt")){
 for(int i=calls;i;i--){Inst f=code[frames130[i]];printf("#%d %s %s:%d\n",calls-i,f.key?sym[f.key]:"<fn>",sym[f.file],f.line);}
 continue;}
 if(!strncmp(line,"p ",2)){
 int i=nv-1;while(i>=0&&!eq(sym[vars[i].k],line+2))i--;
 if(i<0)puts("Unknown variable");else show130(i);continue;}
 if(eq(line,"clear")){nstops=0;puts("Breakpoints cleared");continue;}
 stepDepth=calls;mode130=eq(line,"n")?2:eq(line,"o")?3:eq(line,"c")?1:0;
 if(mode130==1&&!nstops)debugOn=0;
 return;
 }}
