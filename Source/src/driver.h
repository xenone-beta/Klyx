#include "optimize.h"
#define VERSION "1.5.0-dev"
#ifdef __aarch64__
#define HOST150 "arm64"
#define ARM150 1
#else
#define HOST150 "x64"
#define ARM150 0
#endif
static void compileSelf(S,S);
#include "package.h"
#include "seed.h"
static void run(void){
#ifdef KWIN
 S data=join(env("LOCALAPPDATA"),"KlyxData");
#else
 S data=join(env("HOME"),".klyx-data");
#endif
 md(data);S name=strrchr(self,'/');if(!name)name=strrchr(self,'\\');
 if(eq(title,"main")&&name){
  S tag=dupstr(name+1);if(ends(tag,".exe"))tag[strlen(tag)-4]=0;configdir=join(data,tag);
 }else configdir=join(data,title);
 tracking=1;sequence(code[root].a);
 indexGlobals();
 Var*entry=find(id("main"));
 if(entry&&entry->val.t==FN)call(entry->val,0,0,0,nil);
 if(gm.queued){runGame();return;}
 while(tick()){collect();pausems(10);}
}
static int selfOpt;
static void compileSelf(S path,S wasm){
 int count=appargc;S*args=appargv;
 S params[]={path,wasm?wasm:selfOpt?"<optimized>":"<memory>"};appargc=2;appargv=params;
 compilingSelf=1;unpack((S)seed,sizeof seed);run();compilingSelf=0;
 if(!captured.p)fail("KXC: no output");
 appargc=count;appargv=args;
 memset(cachedNumber,0,(nc+1)*sizeof(V));
 memset(globalSlots,0,(ns+1)*sizeof(int));globalDirty=1;
 memset(hashes,0,sizeof hashes);memset(sym+1,0,ns*sizeof(S));
 nc=ns=active=root=globals=nv=local=calls=evaldepth=flow=0;ret=nil;
 if(wasm&&eq(wasm,"<linux-arm64>"))return;
 if(wasm){if(!make(wasm,captured.p,captured.n))fail("Use a new .wasm path");puts(ends(wasm,".wasm")?"WebAssembly OK":"Native object OK");return;}
 untrack(captured.p);sweep();tracking=0;
 unpack(captured.p,captured.n);free(captured.p);captured=(Buffer){0};
}
#include "tooling.h"
#include "registry16.h"
#include "typed.h"
#include "aot.h"
#include "apps127.h"
#include "native_cli.h"
static int driver(int argc,S*argv){
 sym[0]="";if(embedded()){appargc=argc-1;appargv=argv+1;run();return 0;}
 if(setup())return 0;
#ifdef KWIN
 if(installApp())return 0;
#endif
 S cmd=argc>1?argv[1]:"help";
 if(eq(cmd,"vendor")&&argc==2){vendor130(0);return 0;}
 if(eq(cmd,"restore")&&argc==3&&eq(argv[2],"--offline")){vendor130(1);return 0;}
 if(eq(cmd,"fetch")){if(argc!=3)fail("klyx fetch name@1.0.0");fetch16(argv[2]);return 0;}
 if(eq(cmd,"ir")){if(argc<3||argc>4||(argc==4&&!eq(argv[3],"--release")))fail("klyx ir source.kx [--release]");selfOpt=argc==4;compileSelf(argv[2],0);if(selfOpt)optimize();dumpIR15();return 0;}
 if(eq(cmd,"aot")){if(argc==6&&eq(argv[3],"--app")&&eq(argv[4],"-o")){application127(argv[2],argv[5]);return 0;}if(argc!=5||!eq(argv[3],"-o"))fail("klyx aot input.kx -o result.exe");aotBuild(argv[2],argv[4]);return 0;}
 if(eq(cmd,"audit")){audit140();return 0;}
 if(eq(cmd,"search")){S catalog[]={"kstats","prices","units"};for(int i=0;i<3;i++)if(argc==2||strstr(catalog[i],argv[2]))printf("%s@1.0.0\n",catalog[i]);return 0;}
 if(eq(cmd,"packages")||eq(cmd,"restore")){restoreLocal(eq(cmd,"restore"));return 0;}
 if(eq(cmd,"--version")||eq(cmd,"-V")){puts("Klyx " VERSION);return 0;}
 if(eq(cmd,"native")){
  if(argc!=5||!eq(argv[3],"-o")||!(ends(argv[4],".o")||ends(argv[4],".a")||ends(argv[4],".obj")||ends(argv[4],".lib")))fail("klyx native math.kx -o math.o / math.a / math.obj / math.lib");
  compileSelf(argv[2],argv[4]);return 0;
 }
 if(eq(cmd,"wasm")){
  if(argc!=5||!eq(argv[3],"-o")||!ends(argv[4],".wasm"))fail("klyx wasm math.kx -o math.wasm");
  compileSelf(argv[2],argv[4]);return 0;
 }
 if(eq(cmd,"self")){
  if(argc!=5||!eq(argv[3],"-o")||!ends(argv[4],".kxb")||!ends(argv[2],".kx"))fail("klyx self input.kx -o output.kxb");
  compileSelf(argv[2],0);build(argv[4],1);return 0;
 }
 if(eq(cmd,"benchmark")||eq(cmd,"bench")){bench();return 0;}
 if(eq(cmd,"add")&&argc==3&&ends(argv[2],".kxl")){addpackage(argv[2]);return 0;}
 if(eq(cmd,"publish")&&argc==4){publishLocal(argv[2],argv[3]);return 0;}
 if((eq(cmd,"add")||eq(cmd,"remove")||eq(cmd,"update"))&&argc==3){managePkg(cmd,argv[2]);return 0;}
 if(eq(cmd,"update")&&argc==2){S s=readf("klyx.lock",0);if(!s)fail("Missing klyx.lock");V lock=parsejson(s);if(lock.t!=OBJ)fail("Expected lock object");for(int i=0;i<lock.o->n;i++)managePkg(cmd,lock.o->keys[i]);return 0;}
 if(eq(cmd,"clean")){project();cleanupBuild();return 0;}
 if(eq(cmd,"repl")){repl();return 0;}
 if(eq(cmd,"eval")&&argc==3){stdinSource=argv[2];compileSelf("eval.kx",0);run();return 0;}
 if(eq(cmd,"doctor")){
  puts("Klyx " VERSION " | " HOST150 " | KXB3 | standalone");puts(self);
  stdinSource="fn test(n)=>match n { 1=>42, _=>0 } assert(test(1)==42) let m={} for i in 0..512 {m[str(i)]=i} assert(len(m)==512) print(platform())";
  compileSelf("doctor.kx",0);run();puts("Compiler, calls, match and dictionary OK");return 0;
 }
 int report=eq(cmd,"profile")||eq(cmd,"coverage"),debug=eq(cmd,"debug");
 if(eq(cmd,"watch")||eq(cmd,"fmt")||eq(cmd,"lint")||eq(cmd,"doc")){
  project();S src=argc>2?argv[2]:srcfile;if(!exists(src))fail(cat("Missing file ",src));
  if(eq(cmd,"watch"))watchSource(src);
  compileSelf(src,0);
  if(eq(cmd,"lint"))return lintSource();
  if(eq(cmd,"fmt"))formatSource(src);else docSource(src);return 0;
 }
 if(report||debug)cmd="run";
 if(eq(cmd,"pack")){
#ifdef KWIN
  cmd="build";installer=1;
#else
  project();S src=argc>2?argv[2]:srcfile;compileSelf(src,0);optimize();md("build");build(join("build",cat(title,".kxb")),1);return 0;
#endif
 }
 if(eq(cmd,"upgrade"))return install(0);
 if(eq(cmd,"install")||eq(cmd,"uninstall"))return install(eq(cmd,"uninstall"));
 if(eq(cmd,"new")){if(argc<3)fail("klyx new MyApp");newproject(argv[2],argc>3?argv[3]:0);return 0;}
 int test=eq(cmd,"test"),check=eq(cmd,"check"),compile=eq(cmd,"compile"),toexe=eq(cmd,"build");
 if(!test&&!check&&!compile&&!toexe&&!eq(cmd,"run")){
  puts("Klyx " VERSION "\n  klyx build --native --target linux-arm64 file.kx -o app | klyx self file.kx -o file.kxb | native math.kx -o math.o | wasm file.kx -o math.wasm | new NAME [--native/--game] | run/check/build --native | aot file.kx [--app] -o OUTPUT | run [main.kx] [--headless --frames N --screenshot frame.bmp] | check [--strict] | fetch name@1.0.0 | vendor | restore --offline | test | build [--self] [-o FILE] | compile [file.kx] [-o app.kxb] | doctor | fmt lint doc watch debug profile coverage clean repl eval pack upgrade add remove publish update");
  return eq(cmd,"help")||eq(cmd,"--help")?0:1;
 }
 project();S output=0,source=test?"tests/main.kx":srcfile;int useSelf=1,given=0,release=eq(profile,"speed");
#ifdef KWIN
 int hostWin=1;
#else
 int hostWin=0;
#endif
 int targetArm=ARM150,targetWin=hostWin,typedMode=0,nativeMode=projectNative&&!debug&&!report&&!compile,targetFlag=0;
 for(int i=2;i<argc;i++){
  S s=argv[i];
  if(eq(s,"--")){appargc=argc-i-1;appargv=argv+i+1;break;}
  if(eq(s,"--native"))nativeMode=1;else if(eq(s,"--vm"))nativeMode=0;else if(eq(s,"--strict")){typedMode=1;strict16=1;}else if(eq(s,"--typed"))typedMode=1;else if(eq(s,"-o")&&i+1<argc)output=argv[++i];
  else if(eq(cmd,"run")&&eq(s,"--headless"))gm.headless=1;
  else if(eq(cmd,"run")&&eq(s,"--frames")&&i+1<argc){
   S e=0;I frames=strtoll(argv[++i],&e,10);if(*e||frames<1||frames>10000000)fail("--frames 1..10000000");gm.frames=frames;
  }
  else if(eq(cmd,"run")&&eq(s,"--screenshot")&&i+1<argc){
   gm.capturePath=argv[++i];if(!ends(gm.capturePath,".bmp"))fail("--screenshot frame.bmp");
  }
  else if(debug&&eq(s,"--break")&&i+1<argc)addStop(argv[++i]);
  else if(eq(s,"--self"))useSelf=1;
  else if(eq(s,"--legacy-parser"))useSelf=0;
  else if(eq(s,"--no-jit"))nojit=1;
  else if(eq(s,"--debug")){nojit=1;release=0;prune140=0;}
  else if(eq(s,"--release")||eq(s,"--speed")||eq(s,"--fast")||eq(s,"--size")){release=1;prune140=1;if(eq(s,"--size"))nojit=1;}
  else if(toexe&&eq(s,"--target")&&i+1<argc){
   targetArm=0;targetFlag=1;S target=argv[++i];
   if(eq(target,"windows-x64"))targetWin=1;else if(eq(target,"linux-x64"))targetWin=0;
   else if(eq(target,"linux-arm64")){targetArm=1;targetWin=0;}else fail("Supported: windows-x64, linux-x64, linux-arm64");
  }
  else if(toexe&&(eq(s,"--exe")||eq(s,"--portable"))){continue;}
  else if(check&&eq(s,"--stdin")){Buffer buf={0};int c;while((c=getchar())>=0)ch(&buf,c);stdinSource=buf.p?buf.p:"";}
  else if(toexe&&eq(s,"--installer"))installer=1;
  else if(toexe&&eq(s,"--dll"))library=1;
  else if(eq(s,"--gui"))gui=1;
  else if(*s=='-')fail(cat("Неизвестный параметр ",s));
  else if(!given){source=s;given=1;}else if(!output)output=s;else fail("Лишний аргумент");
 }
 if(!stdinSource&&!exists(source))fail(cat("Файл не найден. Откройте папку проекта или укажите полный путь: ",source));
 if(nativeMode&&targetArm){
  if(compile||library||installer||gui||typedMode||ends(source,".kxb")||appargc||debug||report)fail("Use build --native --target linux-arm64 SOURCE -o FILE (integer profile)");
  if(check){compileSelf(source,"<linux-arm64>");puts("OK Linux ARM64");return 0;}
  if(!toexe){if(output)fail("Unexpected output");return run130(source);}
  if(!output){md("build");output=join("build",title);}
  if(ends(output,".exe")||exists(output))fail("Use a new Linux output path");
  compileSelf(source,"<linux-arm64>");
  if(!make(output,captured.p,captured.n))fail("ARM64 output failed");
#ifndef KWIN
  if(chmod(output,0755))fail("chmod failed");
#endif
  puts("Linux ARM64 ELF");return 0;
 }
 if(nativeMode&&ARM150&&!toexe)fail("Use run --vm or build --native --target linux-arm64");
 if(nativeMode){
 if(compile||library||installer||stdinSource||ends(source,".kxb")||appargc||gm.headless||gm.capturePath||gm.frames)fail("Native mode: use a .kx file and run, test, check or build");
 debugging140=debug;profiling140=report;if(debug||report)nojit=1;typed130=typedMode;if(check)prune140=0;
 if(check){check130=1;application127(source,0);return 0;}
 if(!toexe){if(output)fail("run --native takes a single source");return run130(source);}
 if(!output){md("build");output=join("build",targetWin?cat(title,".exe"):title);}
 if(targetFlag&&targetWin!=ends(output,".exe"))fail("Use .exe for Windows and no .exe for Linux");
 application127(source,output);return 0;
 }
 if(ends(source,".kxb")){size_t n;S s=readf(source,&n);if(!s)fail("read failure");unpack(s,n);}
 else if(useSelf){selfOpt=release&&!typedMode;compileSelf(source,0);}
 else root=loadfile(source);
 if(typedMode)staticPass();if(release)optimize();
 if(compile||toexe){
  if(targetWin!=hostWin||targetArm!=ARM150){
   if(library||installer||(appicon&&*appicon))fail("Foreign target supports portable builds without custom icons");
   S runtime=join(base,targetArm?"klyx-linux-arm64":targetWin?"klyx.exe":"klyx-linux");
   if(!targetWin&&!targetArm&&!exists(runtime))runtime=join(base,"klyx");
   image=readf(runtime,&imageLen);
   if(!image||imageLen<256||memcmp(image,targetWin?"MZ":"\177ELF",targetWin?2:4))fail("Target runtime missing");
   if(!targetWin&&((unsigned char)image[4]!=2||image[5]!=1||(unsigned char)image[18]!=(targetArm?183:62)||image[19]))fail("Target runtime CPU mismatch");
   if(!output){md("build");output=join("build",targetWin?cat(title,".exe"):title);}
  }
  if(library&&installer)fail("--dll and --installer cannot be combined");
  if(!output){md("build");
#ifdef KWIN
   output=join("build",cat(title,compile?".kxb":library?".dll":installer?"-Setup.exe":".exe"));
#else
   output=join("build",cat(title,compile?".kxb":""));
#endif
  }build(output,compile);
 }else if(check)printf("OK  %s  (%d instructions)\n",source,nc);
 else {
  profileOn=report;debugOn=debug;mode130=nstops?1:0;if(report||debug)nojit=1;
  I start=ms();run();if(test)puts("OK");
  if(report){
   int all=0,used=0;for(int i=1;i<=nc;i++){
    Inst t=code[i];if(t.op==BLOCK||t.op==FUNC||t.op==CLASS||t.op==DEF||t.op==MAP||t.op==ARR)continue;
    if(t.op!=EXPR&&t.op!=RETURN&&t.op!=IF&&t.op!=LOOP&&t.op!=SET&&t.op!=WHILE)continue;
    all++;if(visits[i])used++;printf("%s:%d  " FMT " hits\n",sym[t.file],t.line,visits[i]);
   }
   printf("Executed %d/%d tracked statements, " FMT " ms\n",used,all,ms()-start);
  }
 }
 return 0;
}
