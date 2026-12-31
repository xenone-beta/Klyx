#include "api.h"
#include "default.h"
typedef struct{int x,y;} P;
typedef struct{int x,y,r,b;} R;
extern H BeginPaint(H,H),CreateCompatibleDC(H),CreateCompatibleBitmap(H,int,int),SelectObject(H,H),CreateFontW(int,int,int,int,int,int,int,int,int,int,int,int,int,W*),SetFocus(H),SetCapture(H),CreateFileW(W*,unsigned,int,H,int,int,H);
extern int EndPaint(H,H),InvalidateRect(H,H,int),GetSystemMetrics(int),FillRect(H,R*,H),DrawTextW(H,W*,int,R*,int),DeleteObject(H),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,int),SetBkMode(H,int),Polygon(H,P*,int),GetClientRect(H,R*),ReleaseCapture(void),CreateProcessW(W*,W*,H,H,int,int,H,W*,H,H),CloseHandle(H),GetExitCodeProcess(H,unsigned*),SaveDC(H),RestoreDC(H,int),IntersectClipRect(H,int,int,int,int);
extern short GetKeyState(int);
#define FG 0xe0e5ed
#define DIM 0x98a3b4
#define BLUE 0x90bfff
#define BG 0x202329
#define BAR 0x272b32
#define LINE 0x363c45
#define ACC 0x324d70
#define MINT 0x87dfbc
#define TILE 0x394450
static H win,dc,font[4],code,back,proc;
static W widebuf[65537],folder[32768],cmd[2048];
static char bytes[270000];
static int rgb(int c){return ((c&255)<<16)|(c&65280)|((c>>16)&255);}
static void redraw(){InvalidateRect(win,0,0);}
static void box(int x,int y,int a,int b,int c){R r={x,y,x+a,y+b};H f=CreateSolidBrush(rgb(c));FillRect(dc,&r,f);DeleteObject(f);}
static void txt(int x,int y,int width,W*s,int c,int k){R r={x,y,x+width,y+22};SelectObject(dc,font[k]);SetTextColor(dc,rgb(c));DrawTextW(dc,s,-1,&r,0x8824);}
static void btn(int x,int y,int a,W*s,int c){box(x,y,a,30,c);txt(x+9,y+4,a-12,s,FG,1);}
static int w,h,dirty,building,run,loading,typed=1;
static H console;
static W file[1024]=L"main.kx",compiler[32768],*status=L"Готово";
extern int GetOpenFileNameW(H),GetSaveFileNameW(H);
extern int TerminateProcess(H,unsigned);
extern int WaitForSingleObject(H,unsigned);
static void ui(){
 SetBkMode(dc,1);
 box(0,0,w,h,0x171a20);box(0,0,w,48,BAR);box(0,49,208,h-74,BG);
 box(14,11,26,26,BLUE);txt(21,12,20,L"K",BG,2);txt(51,12,145,L"Klyx Studio",FG,2);
 btn(218,9,100,L"Открыть",LINE);btn(324,9,106,L"Сохранить",LINE);btn(436,9,107,L"Новый",LINE);
 btn(w-382,9,115,L"Проверить",LINE);btn(w-261,9,111,L"Собрать",LINE);btn(w-144,9,129,building?(run==2?L"Стоп  Shift F5":L"В работе..."):L"▶  Запуск F5",building?LINE:0x326ac3);
 txt(17,60,175,L"Рабочая папка",DIM,1);btn(10,94,188,file,ACC);
 btn(10,130,188,L"Открыть в Проводнике",LINE);
 txt(17,185,175,L"Компилятор",DIM,1);btn(10,215,188,typed?L"✓   Проверка типов":L"      Проверка типов",typed?ACC:LINE);
 btn(10,253,188,L"AOT    /    Native x64",LINE);btn(10,289,188,L"Native App   F7 / F8",ACC);
 txt(17,319,175,L"Пакеты  /  KPM",DIM,1);
 btn(10,345,188,L"Список пакетов",LINE);btn(10,383,188,L"Восстановить",LINE);
 txt(15,h-139,175,L"Ctrl + O     Открыть",DIM,0);txt(15,h-111,175,L"Ctrl + S     Сохранить",DIM,0);
 txt(15,h-83,175,L"Ctrl + N     Создать",DIM,0);txt(15,h-55,175,L"F6              Проверить",DIM,0);
 box(209,49,w-209,38,BG);txt(227,57,w-350,file,BLUE,1);txt(w-120,57,116,L"Klyx   /   UTF-8",DIM,0);
 box(209,h-224,w-209,33,BAR);txt(226,h-219,190,L"Вывод и диагностика",FG,1);
 box(0,h-25,w,25,BAR);txt(14,h-24,w-340,status,DIM,0);txt(w-310,h-24,160,dirty?L"Есть изменения":L"Сохранено",dirty?0xffbf75:MINT,0);txt(w-142,h-24,135,L"Klyx   1.4.0   x64",BLUE,1);
}
static int readfile(W*name,int max){
 FILE*f=_wfopen(name,L"rb");if(!f)return -1;
 int n=fread(bytes,1,max,f);fclose(f);bytes[n]=0;return n;
}
static int save(){
 if(building)return 0;
 int n=GetWindowTextW(code,widebuf,65537),size=WideCharToMultiByte(65001,0,widebuf,n,bytes,sizeof(bytes),0,0);
 if(size>=65000){status=L"Файл превышает 65 КБ";return 0;}
 FILE*f=_wfopen(L"build/.studio-saving",L"wb");
 if(!f){status=L"Нет доступа к build";return 0;}
 int ok=fwrite(bytes,1,size,f)==size;
 if(fclose(f)||!ok||!MoveFileExW(L"build/.studio-saving",file,9)){status=L"Ошибка сохранения";return 0;}
 status=L"Сохранено";dirty=0;return 1;
}
static int load(W*path){
 int n=readfile(path,65000);if(n<0||n>=65000)return 0;
 int j=0;for(int i=0;i<n;i++){if(!bytes[i]||j>=65530)return 0;if(bytes[i]=='\n'&&(i==0||bytes[i-1]!='\r'))widebuf[j++]='\r';widebuf[j++]=(unsigned char)bytes[i];}
 for(int i=0;i<j;i++)bytes[i]=widebuf[i];bytes[j]=0;
 if(!MultiByteToWideChar(65001,8,bytes,-1,widebuf,65537))return 0;
 loading=1;SetWindowTextW(code,widebuf);loading=0;dirty=0;return 1;
}
static void choose(int fresh){
 if(building)return;
 if(dirty&&MessageBoxW(win,L"Оставить изменения без сохранения?",L"Klyx Studio",0x34)!=6)return;
 static W path[32768];path[0]=0;
 struct {unsigned size;H owner,instance;W*filter,*custom;unsigned max,index;W*file;unsigned capacity;W*title;unsigned titlemax;W*dir,*caption;unsigned flags;unsigned short off,ext;W*def;H data,hook,tmpl,res;unsigned a,b;}o={.size=152,.owner=win,.filter=L"Klyx\0*.kx;*.kxl\0\0",.file=path,.capacity=32768,.flags=0x80808|(fresh?2:4096),.def=L"kx"};
 _Static_assert(sizeof(o)==152,"dialog");
 if(!(fresh?GetSaveFileNameW(&o):GetOpenFileNameW(&o)))return;
 int n=0;while(path[o.off+n])n++;
 if(n>=1024||!o.off||n<4||path[o.off]=='-'){status=L"Неверное имя";return;}
 W*name=path+o.off;
 if(!(name[n-3]=='.'&&name[n-2]=='k'&&name[n-1]=='x')&&!(name[n-4]=='.'&&name[n-3]=='k'&&name[n-2]=='x'&&name[n-1]=='l')){status=L"Выберите .kx или .kxl";return;}
 GetCurrentDirectoryW(32768,folder);W tmp=name[0];name[0]=0;int ok=SetCurrentDirectoryW(path);name[0]=tmp;
 if(!ok||(!fresh&&!load(name))){SetCurrentDirectoryW(folder);status=L"Нужен UTF-8 файл до 65 КБ";return;}
 memcpy(file,name,(n+1)*2);CreateDirectoryW(L"build",0);
 if(fresh){SetWindowTextW(code,L"print(\"Hello, Klyx!\")\r\n");dirty=1;}
 status=L"Файл открыт";SetWindowTextW(console,L"");SetFocus(code);
}
static void compile(int action){
 int nativeRun=action==7;if(nativeRun)action=2;int appMode=action==6;if(appMode)action=3;
 if(building||(action<4&&!save()))return;
 run=action;SetWindowTextW(console,L"");
 struct{int size;H ptr;int inherit;}sa={24,0,1};
 H out=CreateFileW(L"build/compiler.log",0x40000000,1,&sa,2,128,0);
 if(out==(H)-1){status=L"Нет доступа к build/compiler.log";return;}
 H in=CreateFileW(L"NUL",0x80000000,3,&sa,3,128,0);
 struct{unsigned size;H a,b,c;unsigned v[8];unsigned short show,n;H res,input,output,error;} si={.size=104,.v={[7]=256},.input=in,.output=out,.error=out};
 _Static_assert(sizeof(si)==104,"STARTUPINFO");
 struct{H process,thread;unsigned id,tid;}pi;
 W*parts[]={L"klyx.exe ",(W*[]){L"check ",L"build ",L"run ",L"aot ",L"packages",L"restore"}[action],action<4?L"\"":L"",action<4?file:L"",action<4?L"\"":L"",nativeRun?L" --native":action<3?(typed?L" --typed --self":L" --self"):L"",action==1?L" --release -o build/.studio.exe":action==3?(appMode?L" --app -o build/.studio-native.exe":L" -o build/.studio-native.exe"):L"",0};
 int k=0;for(int i=0;parts[i];i++)for(W*p=parts[i];*p;p++)cmd[k++]=*p;cmd[k]=0;
 if(action==1||action==3)DeleteFileW(action==1?L"build/.studio.exe":L"build/.studio-native.exe");
 int ok=CreateProcessW(compiler,cmd,0,0,1,0x08000000,0,0,&si,&pi);
 CloseHandle(out);CloseHandle(in);
 if(!ok){status=L"Не удалось запустить klyx.exe";return;}
 CloseHandle(pi.thread);proc=pi.process;building=1;status=L"Klyx работает...";
}
static void poll(){
 unsigned ret;if(!building||WaitForSingleObject(proc,0)!=0||!GetExitCodeProcess(proc,&ret))return;
 building=0;CloseHandle(proc);
 int n=readfile(L"build/compiler.log",32768);
 int j=0;for(int i=0;i<n;i++){if(bytes[i]=='\n'&&(!i||bytes[i-1]!='\r'))widebuf[j++]='\r';widebuf[j++]=(unsigned char)bytes[i];}
 for(int i=0;i<j;i++)bytes[i]=widebuf[i];bytes[j]=0;
 MultiByteToWideChar(65001,0,bytes,-1,widebuf,65537);
 SetWindowTextW(console,widebuf);status=ret?L"Ошибка. Полный журнал в build/compiler.log":L"Готово";
 if(!ret&&(run==1||run==3)){
 if(!MoveFileExW(run==1?L"build/.studio.exe":L"build/.studio-native.exe",run==1?L"build/App.exe":L"build/Native.exe",9))status=L"Не удалось заменить EXE";
 else status=run==1?L"Собрано build/App.exe":L"Собрано build/Native.exe";}
 redraw();
}
static void click(int x,int y){
 if(y<49){
 if(x>=w-144&&building&&run==2)TerminateProcess(proc,1);else if(x>=w-144)compile(2);else if(x>=w-261)compile(1);else if(x>=w-382)compile(0);
 else if(x>=218&&x<318)choose(0);else if(x>=324&&x<430)save();else if(x>=436&&x<543)choose(1);
 }else if(x<208){
 if(y>=130&&y<=160)ShellExecuteW(win,L"open",L".",0,0,1);
 if(y>=215&&y<=245)typed=!typed;
 if(y>=253&&y<=283)compile(3);
 if(y>=289&&y<=319)compile(6);
 if(y>=345&&y<=375)compile(4);
 if(y>=383&&y<=413)compile(5);
 }redraw();
}
static I handler(H hwnd,unsigned m,U a,I l){
 int x=(short)l,y=(short)(l>>16);
 if(m==2){PostQuitMessage(0);return 0;}
 if(m==16&&building){status=L"Дождитесь завершения сборки";redraw();return 0;}
 if(m==16&&dirty&&MessageBoxW(hwnd,L"Закрыть без сохранения?",L"Klyx Studio",0x34)!=6)return 0;
 if(m==36){int*p=(int*)l;p[6]=1080;p[7]=675;return 0;}
 if(m==5&&a!=1){w=x;h=y;if(code)MoveWindow(code,226,100,w-242,h-337,1);if(console)MoveWindow(console,226,h-183,w-242,149,1);return 0;}
 if(m==20)return 1;
 if(m==15){
 U ps[16];H main=BeginPaint(hwnd,ps);
 dc=CreateCompatibleDC(main);H bmp=CreateCompatibleBitmap(main,w,h),old=SelectObject(dc,bmp);
 ui();BitBlt(main,0,0,w,h,dc,0,0,0xcc0020);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(hwnd,ps);return 0;}
 if(m==307||m==312){SetTextColor((H)a,rgb(FG));SetBkColor((H)a,rgb(0x171a20));return (I)back;}
 if(m==273&&(a>>16)==0x300&&(H)l==code&&!loading){dirty=1;redraw();}
 if(m==275){poll();return 0;}
 if(m==513){click(x,y);return 0;}
 return DefWindowProcW(hwnd,m,a,l);
}
static void error(W*s){MessageBoxW(0,s,L"Klyx Studio",16);exit(1);}
void start(){
 GetModuleFileNameW(0,folder,32768);int i=0,last=0;
 while(folder[i]){if(folder[i]=='\\')last=i;i++;}folder[last]=0;
 if(!SetCurrentDirectoryW(folder)||last>32740)error(L"Папка недоступна");
 memcpy(compiler,folder,last*2);memcpy(compiler+last,L"\\klyx.exe",sizeof(L"\\klyx.exe"));
 CreateDirectoryW(L"build",0);
 H mod=GetModuleHandleW(0);back=CreateSolidBrush(rgb(0x171a20));
 for(i=0;i<4;i++)font[i]=CreateFontW(i==2?-18:i==3?-17:-15,0,0,0,i==1||i==2?600:400,0,0,0,1,0,0,5,0,i==3?L"Consolas":L"Segoe UI");
 struct{unsigned flags;I(*proc)(H,unsigned,U,I);int cb1,cb2;H mod,icon,cursor,brush;W *menu,*name;}wc={3,handler,0,0,mod,LoadIconW(mod,(W*)1),LoadCursorW(0,(W*)32512),0,0,L"KlyxStudio13"};
 RegisterClassW(&wc);
 win=CreateWindowExW(0,wc.name,L"Klyx Studio  1.4.0",0x02cf0000,0x80000000,0,1280,800,0,0,mod,0);
 if(!win)error(L"Не удалось создать окно");
 loading=1;
 code=CreateWindowExW(0,L"EDIT",L"",0x403011c4,226,100,700,440,win,0,mod,0);
 console=CreateWindowExW(0,L"EDIT",L"",0x403008c4,226,560,700,149,win,0,mod,0);
 if(!code||!console)error(L"Ошибка создания редактора");
 SendMessageW(code,48,(U)font[3],0);SendMessageW(console,48,(U)font[3],0);SendMessageW(code,0xc5,65535,0);
 if(!load(file))error(L"Распакуйте архив вместе с main.kx");
 ShowWindow(code,5);ShowWindow(console,5);ShowWindow(win,3);SetTimer(win,1,125,0);SetFocus(code);
 struct{H hwnd;unsigned msg;U key;I param;unsigned time;P p;unsigned misc;}msg;
 while(GetMessageW(&msg,0,0,0)>0){
 if(msg.msg==256){
 int ctrl=GetKeyState(17)<0;U k=msg.key;
 if(k==116&&building&&run==2&&GetKeyState(16)<0){TerminateProcess(proc,1);continue;}
 if(k==119){compile(7);redraw();continue;}
 if(k==118){compile(6);redraw();continue;}
 if(k==116||k==117){compile(k==116?2:0);redraw();continue;}
 if(ctrl&&k=='S'){save();redraw();continue;}
 if(ctrl&&(k=='O'||k=='N')){choose(k=='N');redraw();continue;}
 }
 TranslateMessage(&msg);DispatchMessageW(&msg);}
 exit(0);
}
