#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
typedef long long I;
typedef unsigned long long U;
#ifdef KWIN
typedef void FILE;
typedef wchar_t W;
typedef void *H;
extern void *malloc(size_t),*calloc(size_t,size_t),*realloc(void*,size_t),*memcpy(void*,const void*,size_t),*memmove(void*,const void*,size_t),*memset(void*,int,size_t);
extern void free(void*);
extern char *strcpy(char*,const char*),*strcat(char*,const char*),*strchr(const char*,int),*strrchr(const char*,int),*strstr(const char*,const char*);
extern int strcmp(const char*,const char*),strncmp(const char*,const char*,size_t),memcmp(const void*,const void*,size_t),printf(const char*,...),_snprintf(char*,size_t,const char*,...),puts(const char*),putchar(int),getchar(void),fflush(FILE*),fclose(FILE*),fseek(FILE*,int,int),ftell(FILE*);
extern size_t strlen(const char*),fread(void*,size_t,size_t,FILE*),fwrite(const void*,size_t,size_t,FILE*);
extern FILE *_wfopen(const W*,const W*);
extern I _strtoi64(const char*,char**,int);
extern double strtod(const char*,char**),sqrt(double),fmod(double,double),floor(double),pow(double,double);
extern int rand(void);extern void srand(unsigned);
extern void ExitProcess(int) __attribute__((noreturn));
extern void Sleep(int),LocalFree(H);
extern W **CommandLineToArgvW(W*,int*),*GetCommandLineW(void);
extern int MultiByteToWideChar(int,int,const char*,int,W*,int),WideCharToMultiByte(int,int,W*,int,char*,int,void*,void*),SetConsoleOutputCP(int),SetConsoleCP(int),GetModuleFileNameW(H,W*,int),SetCurrentDirectoryW(W*),CreateDirectoryW(W*,H),GetFileAttributesW(W*),GetEnvironmentVariableW(W*,W*,int),GetCurrentDirectoryW(int,W*),DeleteFileW(W*),MoveFileExW(W*,W*,int);
extern H GetModuleHandleW(W*),GetProcAddress(H,const char*),LoadLibraryW(W*);
extern U GetTickCount64(void);
#define snprintf _snprintf
#define strtoll _strtoi64
#define FMT "%I64d"
#define exit ExitProcess
#else
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <signal.h>
#define FMT "%lld"
#endif
typedef char *S;
#include "mem.h"
static S self,base;
static void *alloc(size_t n){void *p=calloc(1,n?n:1);if(!p)exit(90);track(p);allocated+=n;return p;}
static S cut(S s,size_t n){S v=alloc(n+1);memcpy(v,s,n);return v;}
static S dupstr(S s){return cut(s,strlen(s));}
static S cat(S a,S b){S c=alloc(strlen(a)+strlen(b)+1);return strcat(strcpy(c,a),b);}
static int eq(S a,S b){return a&&b&&*a==*b&&!strcmp(a,b);}
static S join(S a,S b){S p=cat(a,"/"),r=cat(p,b);free(p);return r;}
static S dir(S s){S p=dupstr(s);for(S t=p;*t;t++)if(*t=='\\')*t='/';S q=strrchr(p,'/');if(!q)return ".";*q=0;return p;}
#ifdef KWIN
static W *wide(S s){if(!s)return 0;int n=MultiByteToWideChar(65001,0,s,-1,0,0);W *w=alloc((n+1)*2);MultiByteToWideChar(65001,0,s,-1,w,n);return w;}
static S utf(W*w){int n=WideCharToMultiByte(65001,0,w,-1,0,0,0,0);S r=alloc(n+1);WideCharToMultiByte(65001,0,w,-1,r,n,0,0);return r;}
static FILE *openf(S s,S mode){W*p=wide(s),*m=wide(mode);FILE*f=_wfopen(p,m);free(p);free(m);return f;}
static int exists(S p){W*w=wide(p);int a=GetFileAttributesW(w);free(w);return a!=-1;}
static void md(S p){CreateDirectoryW(wide(p),0);}
static S env(S s){W*w=alloc(65536);GetEnvironmentVariableW(wide(s),w,32768);S v=utf(w);free(w);return v;}
static void cd(S p){SetCurrentDirectoryW(wide(p));}
static I ms(){return GetTickCount64();}
static void pausems(int n){Sleep(n);}
#else
#define openf fopen
static int exists(S p){return !access(p,F_OK);}
static void md(S p){mkdir(p,0755);}
static S env(S s){return getenv(s)?getenv(s):"";}
static void cd(S s){if(chdir(s))exit(2);}
static I ms(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (I)t.tv_sec*1000+t.tv_nsec/1000000;}
static void pausems(int n){usleep(n*1000);}
#endif
static S readf(S p,size_t*n){FILE*f=openf(p,"rb");if(!f)return 0;fseek(f,0,2);I z=ftell(f);if(z<0||z>256*1024*1024){fclose(f);return 0;}fseek(f,0,0);S r=alloc(z+1);size_t got=fread(r,1,z,f);fclose(f);if(n)*n=got;return r;}
static int writef(S p,S s,size_t n){FILE*f=openf(p,"wb");if(!f)return 0;int ok=fwrite(s,1,n,f)==n;return !fclose(f)&&ok;}
