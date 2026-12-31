#include "../src/klyx_abi.h"
#include <string.h>
int klyx_call_v1(const char*name,const KxValue*a,size_t n,KxValue*r){
 if(n==2&&!strcmp(name,"scale")&&a[0].kind==KX_INT&&a[1].kind==KX_FLOAT){
 *r=(KxValue){KX_FLOAT,.f=a[0].i*a[1].f};return 0;}
 if(n==1&&!strcmp(name,"echo")&&a[0].kind==KX_STR){*r=a[0];return 0;}
 if(n==1&&!strcmp(name,"invert")&&a[0].kind==KX_BOOL){*r=(KxValue){KX_BOOL,.i=!a[0].i};return 0;}
 return 1;
}
