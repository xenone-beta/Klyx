static void bench(void){
 const int count=2000000;volatile I result=0;
 I start=ms();for(int i=0;i<count;i++)result+=i%97;
 printf("Host integer loop: " FMT " ms   checksum " FMT "\n",ms()-start,result);
 S src="var result = 0 repeat 200000 { result += 3 } assert(result == 600000)";
 P=(Parser){src,0,1,id("benchmark"),1,0};lex();int first=0,tail=0;while(!is("<EOF>"))add(&first,&tail,statement());
 start=ms();sequence(first);printf("KXB3 200000 additions: " FMT " ms\n",ms()-start);
 start=ms();Buffer b={0};for(int i=0;i<100000;i++)pushstr(&b,"Klyx3");printf("500000 bytes: " FMT " ms\n",ms()-start);
}
static int validname(S s){
 if(!alpha(*s))return 0;
 for(;*s;s++)if(!alpha(*s)&&!digit(*s))return 0;return 1;
}
static void addpackage(S src){
 size_t n;S data=readf(src,&n);if(!data)fail("klyx add path/name.kxl");
 S filename=src;for(S p=src;*p;p++)if(*p=='/'||*p=='\\')filename=p+1;
 if(!ends(filename,".kxl"))fail("Expected .kxl");
 S k=cut(filename,strlen(filename)-4);if(!validname(k))fail("Bad module name");
 compileSelf(src,0);
 md("packages");S dest=join("packages",filename);
 if(!make(dest,data,n))exit(1);printf("import %s\n",k);
}
static int installer;
#ifdef KWIN
static int installApp(void){
 if(imageLen<24||memcmp(image+imageLen-8,"KXINST03",8))return 0;
 unsigned n=word(image+imageLen-12),z=word(image+imageLen-16);
 if(n<1||n>120||z>imageLen-16-n||z<12||imageLen<16+n+z)fail("Installer length");
 S name=cut(image+imageLen-16-n,n);
 if(!validname(name))fail("Installer name");
 S folder=cat(cat(env("LOCALAPPDATA"),"\\Programs\\"),name),dest=cat(cat(folder,"\\"),cat(name,".exe"));
 if(exists(dest)){notice(cat("Файл уже существует:\n",dest));return 1;}
 if(ask(cat("Установить приложение в папку пользователя?\n\n",dest))){
  md(cat(env("LOCALAPPDATA"),"\\Programs"));md(folder);
  deployfile(dest,image+imageLen-16-n-z,z);
  if(ask("Установлено. Открыть папку?"))ShellExecuteW(0,L"open",wide(folder),0,0,1);
 }
 return 1;
}
static void packageApp(Buffer *out,S path){
 if(!validname(title)||strlen(title)>120)fail("Installer requires an identifier as project name");
 Buffer data={0};bytes(&data,image,imageLen);bytes(&data,out->p,out->n);pushstr(&data,title);
 number(&data,out->n);number(&data,strlen(title));pushstr(&data,"KXINST03");if(!make(path,data.p,data.n))exit(1);
}
static void seticon(Buffer*out){
 size_t sz=0;S ico=readf(appicon,&sz);
 if(!ico||sz<22||word(ico)!=65536||ico[4]!=1||ico[5]!=0)fail("Expected ICO with one PNG frame");
 unsigned size=word(ico+14),offset=word(ico+18);if(size<8||offset>sz||size>sz-offset||memcmp(ico+offset,"\x89PNG",4))fail("ICO format");
 unsigned pe=word(out->p+60);if(pe+280>out->n)fail("PE header");unsigned section=pe+24+(word(out->p+pe+20)&65535);
 for(;section+40<=out->n;section+=40)if(!memcmp(out->p+section,".rsrc",5)){
  unsigned at=word(out->p+section+20);if(at+180>out->n||size>65536||size>out->n-at-180)fail("Use single-frame PNG ICO up to 64 KiB");
  memcpy(out->p+at+160,ico,18);memcpy(out->p+at+180,ico+offset,size);memcpy(out->p+at+132,&size,4);return;
 }fail("Icon resource missing");
}
#endif
