#include "platform.h"
#include "compiler.h"
#include "vm.h"
#include "std.h"
#include "network.h"
#include "desktop.h"
#include "game.h"
#include "driver.h"
int main(int argc,char**argv){
#ifndef KWIN
 self=realpath("/proc/self/exe",0);base=dir(self);
#endif
 return driver(argc,argv);
}
#ifdef KWIN
void start(void){
 SetConsoleOutputCP(65001);SetConsoleCP(65001);
 int n=0;W**v=CommandLineToArgvW(GetCommandLineW(),&n);
 S*a=alloc(sizeof(S)*(n+1));for(int i=0;i<n;i++)a[i]=utf(v[i]);
 W*p=alloc(65536);GetModuleFileNameW(0,p,32768);self=utf(p);base=dir(self);
 ExitProcess(main(n,a));
}
#endif
#include "dll.h"
