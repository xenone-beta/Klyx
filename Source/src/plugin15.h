// Narrow ABI. The host chooses an absolute path, source code supplies only integers.
#ifndef KWIN
#include <dlfcn.h>
#else
extern H LoadLibraryExW(W*,H,unsigned);
#endif
typedef I(*Plugin15)(I,I);
static V foreign15(V*a,int n){
 if(n!=2||a[0].t!=INT||a[1].t!=INT)fail("foreignInt expects two int64 values");
 static Plugin15 fn;
 if(!fn){
  S path=env("KLYX_PLUGIN");
#ifdef KWIN
  if(!alpha(path[0])||path[1]!=':'||(path[2]!='\\'&&path[2]!='/'))fail("KLYX_PLUGIN: absolute DLL path required");
  H module=LoadLibraryExW(wide(path),0,0x900);
  if(module)fn=(Plugin15)GetProcAddress(module,"klyx_i64");
#else
  if(*path!='/')fail("KLYX_PLUGIN: absolute shared library path required");
  void*module=dlopen(path,RTLD_NOW|RTLD_LOCAL);
  if(module)fn=(Plugin15)dlsym(module,"klyx_i64");
#endif
  if(!fn)fail("KLYX_PLUGIN: expected klyx_i64 export");
 }
 return integer(fn(a[0].i,a[1].i));
}
#include "klyx_abi.h"
typedef int(*Dispatch16)(const char*,const KxValue*,size_t,KxValue*);
static V foreign16(V*a,int n){
 if(n<1||n>17||a[0].t!=TEXT)fail("foreign(name, up to 16 scalars)");
 static Dispatch16 invoke;
 if(!invoke){
 S path=env("KLYX_PLUGIN");
#ifdef KWIN
 if(!alpha(path[0])||path[1]!=':'||(path[2]!='\\'&&path[2]!='/'))fail("KLYX_PLUGIN requires absolute DLL path");
 H module=LoadLibraryExW(wide(path),0,0x900);
 if(module)invoke=(Dispatch16)GetProcAddress(module,"klyx_call_v1");
#else
 if(*path!='/')fail("KLYX_PLUGIN requires absolute path");
 void*module=dlopen(path,RTLD_NOW|RTLD_LOCAL);
 if(module)invoke=(Dispatch16)dlsym(module,"klyx_call_v1");
#endif
 if(!invoke)fail("Expected plugin export klyx_call_v1");
 }
 KxValue args[16]={0},out={0};
 for(int i=1;i<n;i++){
 V v=a[i];KxValue*p=args+i-1;
 switch(v.t){
 case NIL:break;
 case INT:case BOOL:p->kind=v.t==INT?KX_INT:KX_BOOL;p->i=v.i;break;
 case REAL:p->kind=KX_FLOAT;p->f=v.f;break;
 case TEXT:p->kind=KX_STR;p->s=v.s;break;
 default:fail("Unsupported foreign argument");
 }}
 if(invoke(a[0].s,args,n-1,&out))fail("Plugin rejected call");
 switch(out.kind){
 case KX_NULL:return nil;
 case KX_INT:return integer(out.i);
 case KX_FLOAT:return real(out.f);
 case KX_BOOL:return boolean(out.i!=0);
 case KX_STR:if(out.s)return text(dupstr((S)out.s));break;
 }
 fail("Invalid plugin result");return nil;
}
