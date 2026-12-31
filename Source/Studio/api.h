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
extern int GetDiskFreeSpaceExW(W*,U*,U*,U*),GetSystemPowerStatus(void*);
extern I SetClassLongPtrW(H,int,I);
extern H ShellExecuteW(H,W*,W*,W*,W*,int);
extern int GlobalMemoryStatusEx(void*),GetWindowTextLengthW(H),GetWindowTextW(H,W*,int),SetWindowTextW(H,W*),GetMessageW(void*,H,int,int),TranslateMessage(void*),ShowWindow(H,int),DestroyWindow(H),MessageBoxW(H,W*,W*,int),SetProcessDPIAware(void),GetDpiForSystem(void);
extern H CreateWindowExW(int,W*,W*,unsigned,int,int,int,int,H,H,H,void*),LoadCursorW(H,W*),LoadIconW(H,W*),GetStockObject(int),CreateSolidBrush(int);
extern I DefWindowProcW(H,unsigned,U,I),DispatchMessageW(void*),SendMessageW(H,unsigned,U,I);
extern unsigned short RegisterClassW(void*);
extern void PostQuitMessage(int);
extern U SetTimer(H,U,unsigned,H);
extern unsigned SetTextColor(H,unsigned),SetBkColor(H,unsigned);
extern int MoveWindow(H,int,int,int,int,int),IsWindowEnabled(H),EnableWindow(H,int);
