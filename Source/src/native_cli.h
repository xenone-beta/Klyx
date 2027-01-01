// Native run uses a fresh output path so failed compilations never execute a stale binary.
static int run130(S source){
 md("build");
 S path=0;
 for(int i=0;i<64;i++){
 path=join("build",cat(".run-",str(integer(ms()+i))));
#ifdef KWIN
 path=cat(path,".exe");
#endif
 if(!exists(path))break;path=0;
 }
 if(!path)fail("No free build path");
 quiet130=1;
#ifdef __aarch64__
 compileSelf(source,"<linux-arm64>");
 if(!make(path,captured.p,captured.n)||chmod(path,0755))fail("ARM64 temporary executable failed");
#else
 application127(source,path);
#endif
 fflush(0);int status=1;
#ifdef KWIN
 extern I _wspawnv(int,W*,W**);W *name=wide(path),*args[]={name,0};
 for(W*p=name;*p;p++)if(*p==47)*p=92;
 status=(int)_wspawnv(0,name,args);
#else
 int pid=fork();if(!pid){execl(path,path,(S)0);_exit(126);}
 int rc;if(pid>0&&waitpid(pid,&rc,0)==pid)status=WIFEXITED(rc)?WEXITSTATUS(rc):128+WTERMSIG(rc);
#endif
 eraseFile(path);return status;
}
