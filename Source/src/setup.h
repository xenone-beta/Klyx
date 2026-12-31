#ifdef KWIN
extern int RegOpenKeyExW(H,W*,int,int,H*),RegCreateKeyExW(H,W*,int,W*,int,int,H,H*,int*),RegSetValueExW(H,W*,int,int,H,int),RegQueryValueExW(H,W*,int*,int*,H,int*),RegCloseKey(H),RegDeleteValueW(H,W*),RegDeleteTreeW(H,W*);
extern I SendMessageTimeoutW(H,int,U,I,int,int,H);
extern void SHChangeNotify(int,int,H,H);
#define USERKEY ((H)(I)-2147483647)
static S regread(S key,S value,int *kind){
 H h;int t=0,len=65534;W*w=alloc(65536);
 if(RegOpenKeyExW(USERKEY,wide(key),0,1,&h))return 0;
 int r=RegQueryValueExW(h,wide(value),0,&t,w,&len);RegCloseKey(h);
 if(r==2)return 0;
 if(r||(t!=1&&t!=2))fail("Registry value unreadable");
 if(kind)*kind=t;return utf(w);
}
static void regset(S key,S value,S str,int type){
 H h;if(RegCreateKeyExW(USERKEY,wide(key),0,0,0,3,0,&h,0))fail("Cannot open HKCU");
 int r=0;
 if(str){W*w=wide(str);int n=0;while(w[n])n++;r=RegSetValueExW(h,wide(value),0,type,w,2*(n+1));}
 else RegDeleteValueW(h,wide(value));RegCloseKey(h);if(r)fail("Cannot update HKCU");
}
static S windowsPath(S s){S p=dupstr(s);for(S t=p;*t;t++)if(*t=='/')*t='\\';return p;}
static int ask(S message){return MessageBoxW(0,wide(message),L"Klyx 1.4.0   |   Setup",0x24)==6;}
static void notice(S message){MessageBoxW(0,wide(message),L"Klyx 1.4.0   |   Setup",64);}
static S installdir(void){S l=env("LOCALAPPDATA");if(!*l)fail("Missing LOCALAPPDATA");return cat(l,"\\Programs\\Klyx140");}
static void shellconfig(S folder,int remove){
 S ext[]={"kx","kxb","kxl","kxp","kxui","kxproj",0};
 S classes="Software\\Classes\\",ico=cat(folder,"\\klyx.ico,0"),marker="Software\\Klyx140";
 S editor=cat(env("LOCALAPPDATA"),"\\Programs\\Microsoft VS Code\\Code.exe");
 if(!exists(editor))editor=cat(env("ProgramFiles"),"\\Microsoft VS Code\\Code.exe");
 if(!exists(editor))editor=cat(env("SystemRoot"),"\\System32\\notepad.exe");
 for(int i=0;ext[i];i++){
  S suffix=cat(".",ext[i]),key=cat(classes,suffix),id3=cat("Klyx140",suffix),prog=cat(classes,id3);
  S old=regread(key,0,0);
  if(remove){
   if(eq(old,id3)){S orig=regread(marker,suffix,0);regset(key,0,orig&&*orig?orig:0,1);}
   if(eq(regread(cat(prog,"\\DefaultIcon"),0,0),ico))RegDeleteTreeW(USERKEY,wide(prog));
   continue;
  }
  regset(prog,0,cat("Klyx  ",suffix),1);
  regset(cat(prog,"\\DefaultIcon"),0,ico,1);
  if(i!=1&&i!=3)regset(cat(prog,"\\shell\\open\\command"),0,cat(cat("\"",editor),"\" \"%1\""),1);
  if(!eq(old,id3)&&(!old||!*old||eq(old,"Klyx.Source")||eq(old,cat("Klyx3",suffix))||eq(old,cat("Klyx4",suffix)))){regset(marker,suffix,old?old:"",1);regset(key,0,id3,1);}
 }
 int kind=2;S path=regread("Environment","Path",&kind);if(!path)path="";
 S pref=cat(folder,";");S key="PathAdded";
 if(!remove&&!strstr(cat(path,";"),pref)){
  regset("Environment","Path",cat(pref,path),kind);regset(marker,key,"yes",1);
 }else if(remove&&eq(regread(marker,key,0),"yes")&&!strncmp(path,pref,strlen(pref))){
  regset("Environment","Path",path+strlen(pref),kind);regset(marker,key,0,1);
 }
 SHChangeNotify(0x8000000,0,0,0);
 SendMessageTimeoutW((H)65535,26,0,(I)L"Environment",2,1000,0);
}
static void deployfile(S path,S data,size_t n){
 S tmp=cat(path,".install.tmp");if(exists(tmp)||!writef(tmp,data,n)||!MoveFileExW(wide(tmp),wide(path),9))fail(cat("Cannot install ",path));
}
static int install(int remove){
 S folder=installdir(),bin=cat(folder,"\\klyx.exe");
 if(remove){
  if(!ask("Снять регистрацию расширений и убрать Klyx 1.4.0 из PATH? Файлы в папке установки останутся."))return 0;
  shellconfig(folder,1);notice(cat("Регистрация снята. После закрытия Klyx можно удалить папку:\n",folder));return 0;
 }
 if(!ask(cat("Klyx 1.4.0     •     Windows x64\n\nУстановить компилятор для текущего пользователя, добавить его в PATH и зарегистрировать значки файлов Klyx?\n\n",folder)))return 0;
 md(cat(env("LOCALAPPDATA"),"\\Programs"));md(folder);
 if(!eq(windowsPath(self),bin))deployfile(bin,image,imageLen);
 if(!exists(cat(folder,"\\klyx.ico"))){size_t n;S data=readf(join(base,"klyx.ico"),&n);if(!data)fail("Missing klyx.ico. Use Setup.exe.");deployfile(cat(folder,"\\klyx.ico"),data,n);}
 shellconfig(folder,0);
 notice(cat("Готово. Перезапустите PowerShell и VS Code.\n\nПроверка: klyx --version\n\nПапка установки:\n",folder));return 0;
}
static int setup(void){
 if(imageLen<16||memcmp(image+imageLen-8,"KXSETUP3",8))return 0;
 unsigned origin=word(image+imageLen-12);
 if(origin>=imageLen-12)fail("Invalid installer");
 S end=image+imageLen-12,s=image+origin;imageLen=origin;
 S folder=installdir();
 if(!ask(cat("Klyx 1.4.0     •     Windows x64\n\nУстановить компилятор, значки файлов и справку для текущего пользователя?\n\nПапка будет добавлена в PATH. Расширение VS Code можно установить отдельно из VSIX.\n\n",folder)))return 1;
 md(cat(env("LOCALAPPDATA"),"\\Programs"));md(folder);
 while(s<end){
  if(end-s<8)fail("Installer data");unsigned n=word(s),z=word(s+4);s+=8;if(!n||n>128||n+z>(U)(end-s))fail("Installer entry");
  S file=cut(s,n);for(S p=file;*p;p++)if(!alpha(*p)&&!digit(*p)&&*p!='.'&&*p!='-')fail("Installer name");
  s+=n;deployfile(join(folder,file),s,z);s+=z;
 }
 deployfile(cat(folder,"\\klyx.exe"),image,origin);shellconfig(folder,0);
 if(ask("Установка завершена. Перезапустите PowerShell и VS Code.\n\nОткрыть папку со справкой и расширением VSIX?"))ShellExecuteW(0,L"open",wide(folder),0,0,1);
 return 1;
}
#else
static int install(int remove){puts("Windows only");return 1;}
static int setup(void){return 0;}
#endif
