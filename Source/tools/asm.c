#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern void LLVMInitializeX86TargetInfo(),LLVMInitializeX86Target(),LLVMInitializeX86TargetMC(),LLVMInitializeX86AsmPrinter(),LLVMInitializeX86AsmParser();
extern void *LLVMModuleCreateWithName(char*),*LLVMCreateTargetMachine(void*,char*,char*,char*,int,int,int);
extern int LLVMGetTargetFromTriple(char*,void**,char**),LLVMTargetMachineEmitToFile(void*,void*,char*,int,char**);
extern void LLVMSetTarget(void*,char*),LLVMSetModuleInlineAsm2(void*,char*,size_t);
int main(int argc,char**argv){
 LLVMInitializeX86TargetInfo();LLVMInitializeX86Target();LLVMInitializeX86TargetMC();LLVMInitializeX86AsmPrinter();LLVMInitializeX86AsmParser();
 char *s=malloc(20000000),*triple="x86_64-w64-windows-gnu",*err=0;void *target,*mod=LLVMModuleCreateWithName("klyx");
 size_t n=fread(s,1,19999999,stdin);
 if(LLVMGetTargetFromTriple(triple,&target,&err))return 1;
 LLVMSetTarget(mod,triple);LLVMSetModuleInlineAsm2(mod,s,n);
 void *tm=LLVMCreateTargetMachine(target,triple,"generic","",3,0,0);
 if(LLVMTargetMachineEmitToFile(tm,mod,argv[1],1,&err)){puts(err);return 1;}
}
