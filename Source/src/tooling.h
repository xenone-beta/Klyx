// Project tools. Never run application code during fmt / doc / lint.
static int eraseFile(S p){
#ifdef KWIN
 return DeleteFileW(wide(p));
#else
 return !unlink(p);
#endif
}
static void cleanupBuild(void){
 S suffixes[]={".kxb",".exe",".dll","-Setup.exe","",0};
 for(int i=0;suffixes[i];i++){
  S p=join("build",cat(title,suffixes[i])); size_t n=0;S b=readf(p,&n);
  if(!b||n<16)continue;
  if(!memcmp(b+n-8,"KLYXN130",8)||(i==0&&!memcmp(b,"KXB3",4))||(!memcmp(b+n-8,i==3?"KXINST03":"KLYXAPP3",8))){
   if(!eraseFile(p))fail("clean failed");puts(p);
  }
 }
}
static void repl(void){
 puts("Klyx " VERSION "   .exit / .reset / =expression");
 configdir=base;
 for(;;){
  printf("> ");fflush(0);Buffer b={0};int c;while((c=getchar())>=0&&c!='\n')if(c!='\r')ch(&b,c);
  if(!b.n){if(c<0)return;continue;}
  if(eq(b.p,".exit"))return;
  if(eq(b.p,".reset")){nv=globals=0;memset(globalSlots,0,sizeof globalSlots);continue;}
  S s=*b.p=='='?cat("print(",cat(b.p+1,")")):b.p;
  int stack=nv;void*j[5];guard=j;
  if(__builtin_setjmp(j)){printf("! %s\n",errtext);nv=stack;local=calls=evaldepth=depth=flow=0;globalDirty=1;guard=0;continue;}
  ni=0;stdinSource=s;root=loadfile("repl.kx");sequence(code[root].a);flow=0;guard=0;
 }
}
static void formatSource(S src){
 S s=readf(src,0);if(!s)fail("fmt: input");
 if(strstr(s,"\"\"\"")||strstr(s,"/*")){printf("%s",s);return;}
 int depth=0;
 while(*s){
  S stop=strchr(s,'\n');if(!stop)stop=s+strlen(s);
  S l=trim(cut(s,stop-s));
  int indent=depth-(*l=='}');if(*l)for(int i=0;i<indent;i++)printf("    ");
  puts(l);
  int quote=0;for(S p=l;*p;p++){
   if(quote){if(*p=='\\'&&p[1])p++;else if(*p=='"')quote=0;continue;}
   if(*p=='#'||(*p=='/'&&p[1]=='/'))break;
   if(*p=='"')quote=1;
   if(*p=='{')depth++;if(*p=='}')depth--;
  }
  s=*stop?stop+1:stop;
 }
}
static void docSource(S src){
 printf("# %s\n\n",src);
 for(int i=code[root].a;i;i=code[i].next){
  Inst t=code[i];if(t.op!=FUNC&&t.op!=CLASS)continue;
  printf("- `%s",sym[t.key]);putchar('(');
  for(int j=t.a;j;j=code[j].next){printf("%s",sym[code[j].key]);if(code[j].next)printf(", ");}
  printf(")` (line %d)\n",t.line);
 }
}
static int lintSource(void){
 int warnings=0;
 for(int i=1;i<=nc;i++){
  Inst t=code[i];S issue=0;
  if((t.op==RETURN||t.op==CONTINUE||t.op==BREAK)&&t.next)issue="unreachable statement";
  if(t.op==BINARY&&(*sym[t.key]=='/'||*sym[t.key]=='%')&&code[t.b].op==NUM&&!dec(eval(t.b)))issue="literal zero divisor";
  if(t.op==MAP)for(int p=t.a;p;p=code[p].next)for(int q=code[p].next;q;q=code[q].next)if(code[p].key==code[q].key)issue="duplicate key";
  if(issue){printf("%s:%d: %s\n",sym[t.file],t.line,issue);warnings++;}
 }
 printf("Lint: %d warnings\n",warnings);return warnings!=0;
}
#ifndef KWIN
#include <sys/wait.h>
#endif
static void watchSource(S source){
 I prior=-1;
 for(;;){
  I stamp=modified(source);
  if(stamp!=-1&&stamp!=prior){
   prior=stamp;printf("Running %s\n",source);fflush(0);
#ifdef KWIN
   extern I _wspawnv(int,W*,W**);
   W *args[]={L"klyx",L"run",wide(source),0};_wspawnv(0,wide(self),args);
#else
   int pid=fork();if(!pid){execl(self,self,"run",source,(S)0);_exit(1);}
   if(pid>0)waitpid(pid,0,0);
#endif
  }
  pausems(250);
 }
}
// Single-module offline registry. Lockfile is an ordered JSON object.
static S registryRoot(void){
 S root=env("KLYX_REGISTRY");if(*root)return root;
#ifdef KWIN
 root=join(env("LOCALAPPDATA"),"KlyxPackages");
#else
 root=join(env("HOME"),".klyx-packages");
#endif
 md(root);return root;
}
#include "versions150.h"
static void publishLocal(S src,S ver){
 S name=src;for(S p=src;*p;p++)if(*p=='/'||*p=='\\')name=p+1;
 if(!ends(name,".kxl"))fail("publish file.kxl version");
 name=cut(name,strlen(name)-4);
 if(!validname(name)||!*ver||!digit(*ver))fail("Package name/version");
 for(S p=ver;*p;p++)if(!digit(*p)&&*p!='.')fail("Expected numeric version");
 compileSelf(src,0);S data=readf(src,0),dir=join(registryRoot(),name);md(dir);
 if(!make(join(dir,cat(ver,".kxl")),data,strlen(data)))fail("Version already published");
 index150(dir,ver);
 printf("%s@%s published locally\n",name,ver);
}
static void managePkg(S op,S req){
 S name=dupstr(req),ver=strchr(name,'@');if(ver)*ver++=0;
 if(!validname(name))fail("Invalid module name");
 S dir=join(registryRoot(),name),path=join("packages",cat(name,".kxl"));
 S raw=readf("klyx.lock",0);V lock=raw?parsejson(raw):object(OBJ);
 if(lock.t!=OBJ)fail("Invalid klyx.lock");
 V old=get(lock,name);
 if(old.t!=NIL&&old.t!=TEXT)fail("Invalid package version");
 if(old.t==TEXT)for(S p=old.s;*p;p++)if(!digit(*p)&&*p!='.')fail("Invalid locked version");
 if(exists(path)){
  S current=readf(path,0),known=old.t==TEXT?readf(join(dir,cat(old.s,".kxl")),0):0;
  if(!current||!known||!eq(known,current))fail("Local file changed or unmanaged");
 }
 if(eq(op,"remove")){
  if(old.t!=TEXT)fail("Not managed by KPM");
  if(exists(path)&&!eraseFile(path))fail("Cannot remove package");
  V fresh=object(OBJ);
  for(int i=0;i<lock.o->n;i++)if(!eq(name,lock.o->keys[i]))put(fresh,lock.o->keys[i],lock.o->v[i]);
  lock=fresh;
 }else{
  if(!ver)ver=eq(op,"add")&&old.t==TEXT?old.s:readf(join(dir,"latest"),0);
  if(!ver||!*ver)fail("Package missing in local registry");
  if(*ver==94||*ver==126)ver=range150(dir,ver);
  for(S p=ver;*p;p++)if(!digit(*p)&&*p!='.')fail("Invalid version");
  S data=readf(join(dir,cat(ver,".kxl")),0);if(!data)fail("Version missing");
  md("packages");if(!writef(path,data,strlen(data)))fail("Package install failed");put(lock,name,text(ver));
 }
 S out=json(lock);if(!writef("klyx.lock",out,strlen(out)))fail("Lockfile write failed");puts(out);
}
static void restoreLocal(int restore){
 S raw=readf("klyx.lock",0);if(!raw)fail("Missing klyx.lock");V lock=parsejson(raw);
 if(lock.t!=OBJ)fail("Invalid lockfile");
 for(int pass=0;pass<=restore;pass++)for(int i=0;i<lock.o->n;i++){
 S k=lock.o->keys[i];V v=lock.o->v[i];
 if(!validname(k)||v.t!=TEXT||!digit(*v.s))fail("Invalid package entry");
 for(S p=v.s;*p;p++)if(!digit(*p)&&*p!='.')fail("Invalid version");
 S path=join("packages",cat(k,".kxl")),src=join(join(registryRoot(),k),cat(v.s,".kxl"));
 S existing=readf(path,0),data=readf(src,0);
 if(!pass)printf("%s@%s  %s\n",k,v.s,!existing?"missing":!data?"unverified":eq(existing,data)?"ok":"modified");
 if(restore&&(!data||(existing&&!eq(existing,data))))fail("Missing registry version or modified module");
 if(pass&&!existing){md("packages");if(!make(path,data,strlen(data)))fail("Cannot restore");}
 }
}
// Vendor locked source snapshots for offline builds. Verify the entire plan
// before writing any missing file. A conflict never replaces a user's edits.
static void vendor130(int restore){
 S raw=readf("klyx.lock",0);if(!raw)fail("Missing klyx.lock");
 V lock=parsejson(raw);if(lock.t!=OBJ||lock.o->n>512)fail("Expected lockfile with up to 512 packages");
 for(int pass=0;pass<2;pass++)for(int i=0;i<lock.o->n;i++){
 S k=lock.o->keys[i];V v=lock.o->v[i];
 if(!validname(k)||v.t!=TEXT||!digit(*v.s))fail("Invalid lock entry");
 for(S p=v.s;*p;p++)if(!digit(*p)&&*p!='.')fail("Invalid version");
 S file=cat(v.s,".kxl"),path=join("packages",cat(k,".kxl")),cache=join(join(registryRoot(),k),file);
 S folder=join("vendor",k),snapshot=join(folder,file);
 size_t n=0,m=0,l=0;
 S src=readf(restore?snapshot:path,&n),other=readf(restore?path:snapshot,&m),known=readf(cache,&l);
 if(!src||n!=strlen(src)||n>1048576)fail(cat("Missing/invalid source: ",k));
 if(!restore&&!known)fail(cat("Unknown local package: ",k));
 if((known&&(n!=l||memcmp(src,known,n)))||(other&&(n!=m||memcmp(src,other,n))))fail(cat("Source conflict: ",k));
 if(pass){
 if(restore){md("packages");if(!other&&!make(path,src,n))fail("Offline restore failed");}
 else{md("vendor");md(folder);if(!other&&!make(snapshot,src,n))fail("Snapshot failed");}
 printf("%s@%s  %s\n",k,v.s,restore?"restored":"vendored");
 }
 }
}
static void audit140(void){
 S raw=readf("klyx.lock",0);if(!raw)fail("Missing klyx.lock");
 V lock=parsejson(raw);if(lock.t!=OBJ)fail("Invalid klyx.lock");
 for(int i=0;i<lock.o->n;i++){
 S key=lock.o->keys[i];V v=lock.o->v[i];
 if(!validname(key)||v.t!=TEXT||!digit(*v.s))fail("Invalid package entry");
 for(S p=v.s;*p;p++)if(!digit(*p)&&*p!='.')fail("Invalid version");
 S name=cat(v.s,".kxl");size_t n=0,z=0,t=0;
 S actual=readf(join("packages",cat(key,".kxl")),&n);
 S cache=readf(join(join(registryRoot(),key),name),&z);
 S snapshot=readf(join(join("vendor",key),name),&t);
 if(!actual||(!snapshot&&!cache)||strlen(actual)!=n||(cache&&(n!=z||memcmp(actual,cache,n)))||(snapshot&&(n!=t||memcmp(actual,snapshot,n))))fail(cat("KPM: missing, modified or unverified: ",key));
 printf("%s@%s OK (%s)\n",key,v.s,cache?"local registry":"vendor");
 }}
