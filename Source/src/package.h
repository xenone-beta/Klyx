static S srcfile="main.kx",title="main",appicon,profile;
static int gui,library,projectNative;
static S config(S s,S key){
 while(s&&*s){S end=strchr(s,'\n');S row=trim(cut(s,end?(size_t)(end-s):strlen(s)));
 S equal=strchr(row,'=');if(equal){*equal++=0;if(eq(trim(row),key)){S v=trim(equal);if(*v=='"'){S q=strchr(++v,'"');if(!q)fail("klyx.toml: expected closing quote");*q=0;}return v;}}
 s=end?end+1:0;
 }return 0;
}
static void project(void){
 S s=readf("klyx.toml",0);if(s){
  S v=config(s,"entry");if(v)srcfile=v;
  v=config(s,"name");if(v)title=v;
  projectNative=eq(config(s,"backend"),"native");
  appicon=config(s,"icon");profile=config(s,"optimization");gui=eq(config(s,"console"),"false");
 }else if(!exists("main.kx")&&exists("src/main.kx"))srcfile="src/main.kx";
 if(!*title||eq(title,"..")||eq(title,"."))fail("Bad project name");
 for(S p=title;*p;p++)if(!alpha(*p)&&!digit(*p)&&*p!='-'&&*p!='.'&&*p!=' ')fail("Bad project name");
}
static int saveoutput(S path,S data,size_t n){
 if(!exists(path))return writef(path,data,n);
 size_t oldsize=0;S old=readf(path,&oldsize);
 if(!old||oldsize<16||!((!memcmp(old+oldsize-8,"KLYXN130",8)&&n>=8&&!memcmp(data+n-8,"KLYXN130",8))||(!memcmp(old,"KXB3",4)&&!memcmp(data,"KXB3",4))||(!memcmp(old+oldsize-8,"KLYXAPP3",8)&&!memcmp(data+n-8,"KLYXAPP3",8)))){
  printf("Файл уже существует: %s\n",path);return 0;
 }
 S tmp=cat(path,".rebuild.tmp");if(exists(tmp)||!writef(tmp,data,n))return 0;
#ifdef KWIN
 if(!MoveFileExW(wide(tmp),wide(path),9)){DeleteFileW(wide(tmp));return 0;}
#else
 if(rename(tmp,path))return 0;
#endif
 return 1;
}
static int make(S path,S data,size_t n){
 if(exists(path)){printf("Уже существует: %s\n",path);return 0;}
 if(!writef(path,data,n))fail(cat("Ошибка записи: ",path));return 1;
}
static void newproject(S path,S kind){
 S starter=0;
 if(eq(kind,"--game"))starter="import std.game\nimport std.graphics\nimport std.physics\nimport std.input\n\nlet app = Game(\"Klyx / First room\", 480, 270, 2)\nlet player = Player(2.5, 2.5)\nphysics.map([\n    \"11111111111\",\n    \"1.........1\",\n    \"1......1..1\",\n    \"1....1....1\",\n    \"1.........1\",\n    \"11111111111\"\n])\n\nlet panel = graphics.texture(64, 64)\ngraphics.target(panel)\ngraphics.clear(\"#406071\")\ngraphics.rect(2, 2, 60, 60, \"#567F8A\")\ngraphics.rect(4, 6, 56, 5, \"#F1C68A\")\ngraphics.rect(4, 52, 56, 9, \"#23354A\")\ngraphics.wall(1, panel)\ngraphics.target(0)\n\nfn update(dt) {\n    let turn = int(input.down(\"right\")) - int(input.down(\"left\"))\n    player.rotate(input.mouseX() * 0.003 + turn * 2.0 * dt)\n    if input.down(\"W\") { player.forward(3.0 * dt) }\n    if input.down(\"S\") { player.forward(-3.0 * dt) }\n    if input.down(\"A\") { player.strafe(-3.0 * dt) }\n    if input.down(\"D\") { player.strafe(3.0 * dt) }\n}\nfn draw() {\n    graphics.renderWorld(player)\n    graphics.circle(240, 135, 2, \"#FFFFFF\")\n    graphics.rect(12, 12, 236, 24, \"#142032\")\n    graphics.text(\"WASD / MOUSE / ESC\", 20, 17, \"#FFF2D0\", 2)\n}\ninput.capture(true)\napp.onUpdate(update)\napp.onDraw(draw)\napp.run()\n";
 else if(eq(kind,"--desktop"))starter="let win=Window(\"Klyx\",540,260)\nwin.text(\"Моё приложение\")\nwin.input(\"name\",\"Xenone\")\nwin.button(\"Приветствие\",fn(){ win.notify(\"Привет, \"+win.value(\"name\")) })\nwin.show()\n";
 else if(eq(kind,"--web"))starter="let app=Web()\napp.get(\"/\",fn(){ return asset(\"../assets/index.html\") })\napp.listen(8080)\n";
 else if(eq(kind,"--bot"))starter="let bot=Web()\nlet token=env(\"KLYX_TOKEN\")\nassert(len(token)>=12,\"Set KLYX_TOKEN first\")\nbot.bearer(token)\nbot.post(\"/message\",fn(req){ return {reply: \"Получено — \"+req.body} })\nbot.listen(8080)\n";
 else if(eq(kind,"--service"))starter="fn heartbeat(){ log.info(\"Service running\",millis()) }\nheartbeat()\nevery 5s { heartbeat() }\n";
 else if(eq(kind,"--library"))starter="fn square(x) => x*x\n";
 else if(eq(kind,"--native"))starter="fn total(values:[int])->int {\n    var result = 0\n    for value in values { result += value }\n    return result\n}\n\nlet points = [12, 14, 16]\nprint(\"Klyx\", total(points))\n";
 else if(kind)fail("Use --native, --game, --desktop, --web, --bot, --service or --library");
 if(exists(path))fail("Папка уже существует");md(path);cd(path);
 md("src");md("tests");md("assets");md("packages");md("build");
 S file=strrchr(path,'/');if(!file)file=strrchr(path,'\\');S name=file?file+1:path;
 S manifest=cat(cat("[project]\nname = \"",name),"\"\nversion = \"1.0.0\"\nentry = \"src/main.kx\"\n\n[build]\nconsole = true\noptimization = \"balanced\"\n");
 S src="fn main() {\n    print(\"Привет, Klyx!\")\n}\n",test="assert(2+2 == 4)\n";
 if(starter)src=starter;
 if(eq(kind,"--native")){manifest=cat(manifest,"backend = \"native\"\n");test="fn total(xs:[int])->int {var s=0 for n in xs {s+=n} return s}\nassert(total([12,14,16])==42)\n";}
 if(eq(kind,"--desktop")||eq(kind,"--game"))manifest=cat(cut(manifest,strstr(manifest,"console =")-manifest),"console = false\noptimization = \"speed\"\n");
 if(eq(kind,"--web")){S html="<!doctype html><html lang=ru><meta charset=utf-8><title>Klyx</title><style>body{font:18px system-ui;max-width:48rem;margin:15vh auto;padding:1rem;color:#202130}h1{font-size:4rem;letter-spacing:-.05em}</style><h1>Привет, Klyx!</h1><p>Измените assets/index.html и перезапустите проект.</p></html>";make("assets/index.html",html,strlen(html));}
 if(eq(kind,"--game"))test="physics.map([\"111\",\"1.1\",\"111\"])\nlet hero=Player(1.5,1.5)\nhero.forward(4.0)\nassert(hero.x<2 && hero.x>1.7)\n";
 if(eq(kind,"--library"))test="import \"../src/main.kx\"\nassert(square(9)==81)\n";
 make("klyx.toml",manifest,strlen(manifest));make("src/main.kx",src,strlen(src));make("tests/main.kx",test,strlen(test));puts("OK");
}
static void number(Buffer*b,unsigned n){bytes(b,(S)&n,4);}
static Buffer pack(void){
 Buffer b={0};bytes(&b,"KXB3",4);number(&b,ns);number(&b,nc);number(&b,root);
 for(int i=1;i<=ns;i++)bytes(&b,sym[i],strlen(sym[i])+1);
 bytes(&b,(S)(code+1),nc*sizeof(Inst));return b;
}
static unsigned word(S p){unsigned n;memcpy(&n,p,4);return n;}
static void unpack(S s,size_t n){
 if(n<16||memcmp(s,"KXB3",4))fail("KXB3 required");
 unsigned count=word(s+4),nodes=word(s+8),r=word(s+12);
 if(count>=MAXSYM||nodes>=MAXCODE||!r||r>nodes||n<16+nodes*sizeof(Inst))fail("KXB3 header");
 S end=s+n-nodes*sizeof(Inst);s+=16;
 for(unsigned i=1;i<=count;i++){S p=s;while(s<end&&*s)s++;if(s>=end||id(p)!=(int)i)fail("KXB3 symbols");s++;}
 if(s!=end)fail("KXB3 length");memcpy(code+1,end,nodes*sizeof(Inst));nc=nodes;root=r;
 for(int i=1;i<=nc;i++){Inst t=code[i];
 if(t.op<BLOCK||t.op>AWAIT||(unsigned)t.key>count||(unsigned)t.file>count||(unsigned)t.next>nodes||(t.op!=NUM&&(unsigned)t.a>nodes)||(t.op==NUM&&!t.key)||(unsigned)t.b>nodes+3||(unsigned)t.c>nodes+1)fail("KXB3 opcode");
 if(t.op!=DEF&&t.op!=GET&&(unsigned)t.b>nodes)fail("KXB3 operand");
 if(t.op!=TIMER&&(unsigned)t.c>nodes)fail("KXB3 operand");}
}
static S image;static size_t imageLen;
static int embedded(void){
 image=readf(self,&imageLen);if(!image||imageLen<12)return 0;
 #ifdef KWIN
 if(imageLen>128){
  unsigned header=word(image+60);
  guiErrors=header<imageLen-94&&image[header+92]==2;
 }
#endif
 S tail=image+imageLen-12;if(memcmp(tail+4,"KLYXAPP3",8)){
#ifdef KWIN
 if(guiErrors)fail("Incomplete application. Extract the ZIP and run Play.cmd.");
#endif
 return 0;
 }
 unsigned n=word(tail);if(n>imageLen-12)fail("Invalid app");unpack(tail-n,n);return 1;
}
#include "setup.h"
#include "projects.h"
static void build(S path,int bytecode){
 Buffer b=pack();
 if(bytecode){if(!saveoutput(path,b.p,b.n))fail("Не удалось сохранить байткод");}
 else{
  if(library){
#ifdef KWIN
   for(int p=code[root].a;p;p=code[p].next)if(code[p].op!=FUNC)fail("DLL: только объявления функций");
   image=readf(join(base,"KlyxRuntime.dll"),&imageLen);if(!image)fail("KlyxRuntime.dll missing");
#else
   fail("DLL requires Windows");
#endif
  }
  Buffer out={0};bytes(&out,image,imageLen);
#ifdef KWIN
  if(appicon&&*appicon)seticon(&out);
#endif
  if(gui&&imageLen>94&&!memcmp(out.p,"MZ",2)){
   unsigned pe=word(out.p+60);if(pe<imageLen-94)out.p[pe+92]=2;
  }
  bytes(&out,b.p,b.n);number(&out,b.n);bytes(&out,"KLYXAPP3",8);
  if(installer){
#ifdef KWIN
   packageApp(&out,path);printf("OK  %s\n",path);return;
#else
   fail("Use Windows for --installer");
#endif
  }
  if(!saveoutput(path,out.p,out.n))fail("Выберите другой путь или закройте приложение");
#ifndef KWIN
  chmod(path,0755);
#endif
 }
 printf("OK  %s\n",path);
}
