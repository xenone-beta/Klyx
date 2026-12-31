// Klyx 3 • structured bytecode. Operands and symbols are indices, never addresses.
enum Op {BLOCK=1,STR,NUM,REF,ARR,MAP,FUNC,CLASS,GET,INDEX,CALL,UNARY,BINARY,COND,DEF,SET,IF,LOOP,WHILE,RETURN,BREAK,CONTINUE,TRY,TIMER,MEASURE,IMPORT,EXPR,SAFE,WATCH,RETRY,UNPACK,BLOB,MATCH,DEFER,AWAIT};
typedef struct {int op,key,a,b,c,next,line,file;} Inst;
#define MAXCODE 250000
#define MAXSYM 65536
static Inst code[MAXCODE];
static S sym[MAXSYM];
static int nc,ns,root,active,depth,hashes[131072];
static S errtext;
static void *guard;
#ifdef KWIN
extern int MessageBoxW(H,W*,W*,int);
static int guiErrors;
#endif
static void fail(S message){
 errtext=message;
 if(guard)__builtin_longjmp(guard,1);
 Inst n=code[active];printf("Klyx: %s:%d:1: %s\n",n.file?sym[n.file]:"project",n.line?n.line:1,message);fflush(0);
#ifdef KWIN
 if(guiErrors)MessageBoxW(0,wide(cat(n.file?sym[n.file]:"Klyx",cat("\n",message))),L"Klyx",16);
#endif
 exit(1);
}
// Encode binary assets in the zero-terminated KXB symbol table.
static S hexAsset(S path){
 size_t length=0;S p=readf(path,&length);if(!p)fail(cat("Cannot read asset ",path));
 if(length>16777216)fail("Embedded asset exceeds 16 MiB");
 S encoded=alloc(length*2+1),digits="0123456789abcdef";
 for(size_t i=0;i<length;i++){
  unsigned c=(unsigned char)p[i];encoded[2*i]=digits[c>>4];encoded[2*i+1]=digits[c&15];
 }
 free(p);return encoded;
}
static int id(S name){
 unsigned h=2166136261u;for(unsigned char*p=(unsigned char*)name;*p;p++)h=(h^*p)*16777619u;
 for(;;h++){int *slot=&hashes[h&131071];if(!*slot){if(ns>=MAXSYM-1)fail("too many symbols");sym[++ns]=dupstr(name);return *slot=ns;}if(eq(sym[*slot],name))return *slot;}
}
static int digit(int c){return c>='0'&&c<='9';}
static int alpha(unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c>127;}
typedef struct {S at,t;int line,file,start,kind;} Parser;
static Parser P;
static int node(int op,int key,int a,int b,int c){
 if(nc>=MAXCODE-1)fail("program too large");
 code[++nc]=(Inst){op,key,a,b,c,0,P.start,P.file};return nc;
}
static void syntax(S s){active=node(BLOCK,0,0,0,0);fail(cat(s,cat(" возле ",P.t?P.t:"EOF")));}
static int pair(S s){
 switch(*s){
 case '.':return s[1]=='.';
 case '=':return s[1]=='>'||s[1]=='=';
 case ':':case '!':case '<':case '>':case '*':case '/':case '%':return s[1]=='=';
 case '-':case '+':return s[1]=='='||s[1]==*s||(*s=='-'&&s[1]=='>');
 case '&':return s[1]=='&';
 case '|':return s[1]=='|'||s[1]=='>';
 case '?':return s[1]=='?'||s[1]=='.';
 default:return 0;
 }
}
// Tokens never outlive this parsing pass. Allocate small ones in chunks.
static S chunk;static size_t left;
static S tokenCopy(S p,size_t n){
 if(n>=8192)return cut(p,n);
 if(left<=n){left=32768;chunk=alloc(left);}
 S t=chunk;memcpy(t,p,n);chunk+=n+1;left-=n+1;return t;
}
static void lex(void){
 S s=P.at;
 for(;;){
  if(*s&&((unsigned char)*s<=32)){P.line+=*s++=='\n';continue;}
  if(*s=='#'||!strncmp(s,"//",2)){while(*s&&*s!='\n')s++;continue;}
  if(!strncmp(s,"/*",2)){s+=2;while(*s&&strncmp(s,"*/",2))P.line+=*s++=='\n';if(!*s)syntax("Незакрытый комментарий");s+=2;continue;}
  break;
 }
 S p=s;P.start=P.line;P.kind=0;
 if(!*s){P.at=s;P.t="<EOF>";return;}
 if(alpha(*s)){P.kind=REF;while(alpha(*s)||digit(*s))s++;}
 else if(digit(*s)){P.kind=NUM;while(digit(*s)||*s=='_')s++;if(*s=='.'&&digit(s[1])){s++;while(digit(*s))s++;}while(alpha(*s))s++;}
 else if(*s=='"'){
  int triple=!strncmp(s,"\"\"\"",3);int n=triple?3:1;s+=n;p=s;
  while(*s&&strncmp(s,"\"\"\"",n)){if(!triple&&*s=='\\'&&s[1])s++;P.line+=*s++=='\n';}
  if(!*s)syntax("Незакрытая строка");
  P.t=tokenCopy(p,s-p);P.kind=triple?101:STR;P.at=s+n;return;
 }else s+=pair(s)?2:1;
 P.t=tokenCopy(p,s-p);P.at=s;
}
static int is(S t){return !P.kind?eq(P.t,t):P.kind==REF&&eq(P.t,t);}
static int take(S t){if(is(t)){lex();return 1;}return 0;}
static void need(S t){if(!take(t))syntax(cat("Ожидается ",t));}
static int name(void){if(P.kind!=REF)syntax("Ожидается имя");int n=id(P.t);lex();return n;}
static void type(void){if(take("[")){type();need("]");}else name();take("?");}
static void add(int *first,int *tail,int x){if(!*first)*first=x;else code[*tail].next=x;*tail=x;}
static int expr(int),statement(void),block(void),loadfile(S);
static int prec(void){
 if(is("in"))return 6;if(is("or"))return 2;if(P.kind)return 0;
 if(is("|>"))return 1;if(is("??"))return 2;if(is("||"))return 3;if(is("&&"))return 4;
 if(is("==")||is("!="))return 5;if(is("<")||is(">")||is("<=")||is(">="))return 6;
 if(is("+")||is("-"))return 7;if(is("*")||is("/")||is("%"))return 8;return 0;
}
static int typedHint(int);
static int list(S end,int params){
 int first=0,tail=0;
 while(!take(end)){
  int x;
  if(params){int k=name(),h=0;if(take(":")){h=typedHint(0);if(take("?"))h=0;}int d=take("=")?expr(1):0;x=node(DEF,k,d,0,h);}
  else{x=expr(1);if((is("=")||is(":"))&&code[x].op==REF){lex();x=node(DEF,code[x].key,expr(1),0,0);}}
  add(&first,&tail,x);
  if(!take(",")){need(end);break;}
 }
 return first;
}
static int function(int k){
 need("(");int p=list(")",1);
 int result=0;if(take("->")){result=typedHint(0);if(take("?"))result=0;}
 int b=take("=>")?node(RETURN,0,expr(1),0,0):block();
 return node(FUNC,k,p,b,result?node(ARR,id("typed"),0,result,0):0);
}
static int stringexpr(void){
 int triple=P.kind==101;S src=P.t;lex();if(triple)return node(STR,id(src),0,0,0);
 S buf=alloc(strlen(src)+1);int i=0,x=0;
 for(S p=src;*p;){
  if(*p=='\\'&&p[1]){p++;buf[i++]=*p=='n'?'\n':*p=='t'?'\t':*p=='r'?'\r':*p;p++;continue;}
  if(*p=='{'&&alpha(p[1])&&strchr(p+1,'}')){
   buf[i]=0;int y=node(STR,id(buf),0,0,0);x=x?node(BINARY,id("+"),x,y,0):y;i=0;
   Parser save=P;S end=strchr(p+1,'}');P.at=cut(p+1,end-p-1);lex();int z=expr(1);if(!is("<EOF>"))syntax("Интерполяция");P=save;
   x=node(BINARY,id("+"),x,z,0);p=end+1;continue;
  }
  buf[i++]=*p++;
 }
 buf[i]=0;int y=node(STR,id(buf),0,0,0);return x?node(BINARY,id("+"),x,y,0):y;
}
static int expr(int level){
 if(++depth>256)syntax("Слишком глубокое выражение");
 int line=P.start,x=0;
 if(P.kind==STR||P.kind==101)x=stringexpr();
 else if(P.kind==NUM){
  S p=P.t,q=p;for(S r=p;*r;r++)if(*r!='_')*q++=*r;*q=0;
  S e;strtod(p,&e);int mul=1;
  if(*e){mul=eq(e,"ms")?1:eq(e,"s")?1000:eq(e,"min")?60000:eq(e,"KB")?1024:eq(e,"MB")?1048576:eq(e,"GB")?1073741824:0;if(!mul)syntax("Единица измерения");*e=0;}
  x=node(NUM,id(p),mul,0,0);lex();
 }else if(take("(")){
  x=expr(1);
  if(take(",")){code[x].next=list(")",0);x=node(ARR,0,x,0,0);}
  else need(")");
 }
 else if(take("[")){x=node(ARR,0,list("]",0),0,0);}
 else if(take("{")){
  int first=0,tail=0;while(!take("}")){
   if(P.kind!=REF&&P.kind!=STR)syntax("Ключ объекта");int k=id(P.t);lex();need(":");int v=expr(1);
   add(&first,&tail,node(DEF,k,v,0,0));if(!take(",")){need("}");break;}
  }x=node(MAP,0,first,0,0);
 }else if(is("!")||is("-")){int k=id(P.t);lex();int e=expr(9);if(eq(sym[k],"-")&&code[e].op==NUM&&eq(sym[code[e].key],"9223372036854775808")){code[e].key=id("-9223372036854775808");x=e;}else x=node(UNARY,k,e,0,0);}
 else if(take("try")){int value=expr(3);need("??");x=node(SAFE,0,value,expr(1),0);}
 else if(take("assetBytes")){
  need("(");if(P.kind!=STR)syntax("assetBytes requires a path literal");
  S encoded=hexAsset(join(dir(sym[P.file]),P.t));int key=id(encoded);free(encoded);
  lex();need(")");x=node(BLOB,key,0,0,0);
 }
 else if(take("asset")){
  need("(");if(P.kind!=STR)syntax("asset requires a path literal");
  S path=join(dir(sym[P.file]),P.t);size_t n;S data=readf(path,&n);
  if(!data||strlen(data)!=n)syntax("asset: expected a text file");
  lex();need(")");x=node(STR,id(data),0,0,0);
 }
 else if(take("await"))x=node(AWAIT,0,expr(9),0,0);
 else if(take("match")){
  int selected=expr(1),first=0,tail=0,fallback=0;
  need("{");
  while(!is("}")){
   int head=0,last=0;
   if(take("_")){
    need("=>");fallback=expr(1);take(",");
    if(!is("}"))syntax("После _ не должно быть веток");
    break;
   }
   do{
    if(P.kind==REF&&!is("true")&&!is("false")&&!is("null")){int k=name();need(".");int prop=name();add(&head,&last,node(GET,prop,node(REF,k,0,0,0),0,0));}
    else if(P.kind==STR||P.kind==101||P.kind==NUM||is("-"))add(&head,&last,expr(9));
    else if(is("true")||is("false")||is("null")){int key=name();add(&head,&last,node(REF,key,0,0,0));}
    else syntax("match: нужен литерал или _");
   }while(take(","));
   need("=>");int value=expr(1);
   add(&first,&tail,node(DEF,0,head,value,0));
   if(!take(","))break;
  }
  if(!fallback)syntax("match: добавьте последнюю ветку _ => значение");
  need("}");x=node(MATCH,0,selected,first,fallback);
 }
 else if(take("fn"))x=function(0);
 else if(P.kind==REF){
  int k=name();x=node(REF,k,0,0,0);
  if(take("=>"))x=node(FUNC,0,node(DEF,k,0,0,0),node(RETURN,0,expr(1),0,0),0);
 }else syntax("Ожидается выражение");
 for(;;){
  if(take("(")){int a=list(")",0);x=node(CALL,0,x,a,0);}
  else if(is(".")||is("?.")){int opt=is("?.");lex();int k=name();x=node(GET,k,x,opt,0);}
  else if(take("[")){int y=expr(1);need("]");x=node(INDEX,0,x,y,0);}
  else if(level==1&&take("?")){int y=expr(1);need(":");int z=expr(1);x=node(COND,0,x,y,z);}
  else if(prec()>=level){
   int l=prec(),op=id(P.t);lex();int y=expr(l+1);
   if(l==1){if(code[y].op!=CALL)syntax("После |> нужен вызов");code[x].next=code[y].b;code[y].b=x;x=y;}
   else if(eq(sym[op],"or"))x=node(SAFE,0,x,y,0);else x=node(BINARY,op,x,y,0);
  }else break;
 }
 depth--;code[x].line=line;return x;
}
static int body(void){return take("=>")?statement():block();}
static int widgets(int win){
 need("{");int first=0,tail=0;
 while(!take("}")){
  if(take("Column")){add(&first,&tail,widgets(win));continue;}
  int k=name();S label=sym[k];
  if(eq(label,"background")){need("=");int color=expr(1);add(&first,&tail,node(EXPR,0,node(CALL,0,node(GET,id("background"),win,0,0),color,0),0,0));continue;}
  need("(");int p=list(")",0);
  if(eq(label,"Button")){
   if(!p||code[p].next)syntax("Button(label)");
   need("{");need("onClick");need("=>");int callback=is("{")?block():statement();need("}");
   code[p].next=node(FUNC,0,0,callback,0);
  }else if(!eq(label,"Text")&&!eq(label,"Input")&&!eq(label,"Editor"))syntax("Неизвестный виджет");
  S method=dupstr(label);*method+=32;
  int f=node(GET,id(method),win,0,0);
  add(&first,&tail,node(EXPR,0,node(CALL,0,f,p,0),0,0));take(";");
 }
 return node(BLOCK,0,first,0,0);
}
static int block(void){
 need("{");int first=0,tail=0;
 while(!take("}")){if(take(";"))continue;add(&first,&tail,statement());}
 return node(BLOCK,0,first,0,0);
}
static int typedHint(int d){
 if(d>12)syntax("Type nesting limit");
 if(take("[")){int child=typedHint(d+1);need("]");return node(REF,id(cat("[",cat(sym[code[child].key],"]"))),child,0,0);}
 return node(REF,name(),0,0,0);
}
static int contractFn(int k,int generic){
 need("(");int head=0,tail=0;
 while(!take(")")){
  int field=name();need(":");int hint=typedHint(0);
  add(&head,&tail,node(DEF,field,0,0,hint));
  if(!take(",")){need(")");break;}
 }
 need("->");int result=typedHint(0);
 int body=take("=>")?node(RETURN,0,expr(1),0,0):block();
 return node(FUNC,k,head,body,node(ARR,id("strict"),generic,result,0));
}
static int generics15(void){int g=node(REF,name(),0,0,0),tail=g,count=1;while(take(",")){int k=name();if(++count>8)syntax("8 generic parameters maximum");for(int v=g;v;v=code[v].next)if(code[v].key==k)syntax("Duplicate generic");code[tail].next=node(REF,k,0,0,0);tail=code[tail].next;}need(">");return g;}
static int stmt(void){
 if(take("strict")){need("fn");return contractFn(name(),0);}
 if(take("defer"))return node(DEFER,0,block(),0,0);
 if(take("async")){need("fn");int f=function(name());if(code[f].c)code[code[f].c].key=id("async");else code[f].c=node(ARR,id("async"),0,0,0);return f;}
 if(is("enum")||is("interface")){
  int iface=is("interface");lex();int k=name(),first=0,tail=0;need("{");
  while(!take("}")){
   if(iface)need("fn");int field=name();
   for(int p=first;p;p=code[p].next)if(code[p].key==field)syntax("Duplicate member");
   int value;
   if(iface){
    need("(");int params=list(")",1),count=0;for(int p=params;p;p=code[p].next)count++;
    if(take("->"))type();char buf[32];snprintf(buf,32,"%d",count);value=node(NUM,id(buf),1,0,0);
   }else value=node(STR,id(cat(sym[k],cat(".",sym[field]))),0,0,0);
   add(&first,&tail,node(DEF,field,value,0,0));
   if(iface)take(";");else if(!take(",")){need("}");break;}
  }
  return node(DEF,k,node(MAP,0,first,0,0),0,0);
 }
 if(take("import")){
  if(P.kind==STR){S path=P.t;lex();return node(IMPORT,0,loadfile(join(dir(sym[P.file]),path)),0,0);}
  int k=name();while(take("."))name();S mod=join("packages",cat(sym[k],".kxl"));if(exists(mod))return node(IMPORT,k,loadfile(mod),0,0);if(!eq(sym[k],"std")&&!eq(sym[k],"ui")&&!eq(sym[k],"web"))syntax(cat("Не найден модуль ",sym[k]));return node(IMPORT,k,0,0,0);
 }
 if(take("@")){
  int spec=0;
  if(take("cache"))spec=node(ARR,0,0,0,0);
  else if(take("native"))spec=node(ARR,id("native"),0,0,0);
  else if(take("limit")){
   need("(");int count=expr(1);need(",");int period=expr(1);need(")");
   if(code[count].op!=NUM||code[period].op!=NUM)syntax("@limit(число, время)");
   spec=node(ARR,0,count,period,0);
  }else syntax("Неизвестный декоратор");
  need("fn");int f=function(name());code[f].c=spec;return f;
 }
 if(take("fn")){
  int k=name();if(!take("<"))return function(k);
  int g=generics15();return contractFn(k,g);
 }
 if(is("class")||is("struct")){
  lex();int k=name(),fields=0,tail=0,methods=0,last=0;int gen=take("<")?generics15():0;
  need("{");while(!take("}")){
   if(take("fn"))add(&methods,&last,function(name()));
   else if(take("init")){if(gen)syntax("Generic record uses field constructor");add(&methods,&last,function(id("init")));}
   else{int f=name();need(":");int hint=0;if(gen)hint=typedHint(0);else type();add(&fields,&tail,node(DEF,f,0,0,hint));}
   take(",");take(";");
  }return node(CLASS,k,fields,methods,gen?node(ARR,id("record"),gen,0,0):0);
 }
 int persistent=take("persistent");
 if(is("var")||is("const")||is("let")||is("computed")){
  int mode=persistent?3:is("computed")?2:is("var")?1:0;lex();
  if(take("(")){
   if(mode>1)syntax("Ожидается let или var");int first=0,last=0;
   do{int k=name();add(&first,&last,node(DEF,k,0,0,0));}while(take(","));
   need(")");need("=");int value=expr(1);return node(UNPACK,0,first,value,mode);
  }
  int k=name(),hint=0;if(take(":")){hint=typedHint(0);if(take("?"))hint=0;}need("=");int v=expr(1);
  return node(DEF,k,v,mode,hint);
 }
 if(take("if")){int cond=expr(1),yes=body(),no=0;if(take("else"))no=is("if")?statement():body();return node(IF,0,cond,yes,no);}
 if(take("while")){int x=expr(1);return node(WHILE,0,x,block(),0);}
 if(take("for")){int k=name(),second=take(",")?name():0;if(k==second)syntax("Имена переменных цикла должны отличаться");need("in");int a=expr(1),b=take("..")?expr(1):0;int step=b&&take("step")?expr(1):0;if(second&&b)syntax("Для диапазона укажите одну переменную");int body=block();code[body].b=step;code[body].key=second;return node(LOOP,k,a,b,body);}
 if(is("repeat")&&*P.at!='('){lex();int b=expr(1);return node(LOOP,0,0,b,block());}
 if(take("return"))return node(RETURN,0,is("}")||is(";")||is("<EOF>")?0:expr(1),0,0);
 if(take("break"))return node(BREAK,0,0,0,0);
 if(take("continue"))return node(CONTINUE,0,0,0,0);
 if(take("try")){int a=block();need("catch");int k=name();return node(TRY,k,a,block(),0);}
 if(is("after")||is("every")){int repeat=is("every");lex();int a=expr(1);return node(TIMER,0,a,block(),repeat);}
 if(take("watch")){int k=name();return node(WATCH,k,block(),0,0);}
 if(take("retry")){int count=expr(1);need("delay");int delay=expr(1);return node(RETRY,0,count,delay,block());}
 if(take("measure")){int a=expr(1);return node(MEASURE,0,a,block(),0);}
 int x=expr(1);
 if(code[x].op==CALL&&code[code[x].a].op==REF&&(eq(sym[code[code[x].a].key],"Window")||eq(sym[code[code[x].a].key],"App"))&&is("{")){
  int k=id("$window"),win=node(REF,k,0,0,0);int def=node(DEF,k,x,0,0);int children=widgets(win);code[def].next=children;code[children].next=node(EXPR,0,node(CALL,0,node(GET,id("show"),win,0,0),0,0),0,0);return node(BLOCK,0,def,0,0);
 }
 if(take(":=")){if(code[x].op!=REF)syntax("Ожидается имя");return node(DEF,code[x].key,expr(1),1,0);}
 if(is("=")||is("+=")||is("-=")||is("*=")||is("/=")||is("%=")||is("++")||is("--")){
  int op=id(P.t),inc=is("++")||is("--");lex();int rhs=inc?node(NUM,id("1"),1,0,0):expr(1);
  return node(SET,op,x,rhs,0);
 }
 return node(EXPR,0,x,0,0);
}
static int statement(void){if(++depth>256)syntax("Вложенность");int l=P.start,x=stmt();code[x].line=l;depth--;take(";");return x;}
static S stdinSource;
static int imported[512],ni;
static int loadfile(S path){
 int k=id(path);
 for(int i=0;i<ni;i++)if(imported[i]==k)return node(BLOCK,0,0,0,0);
 if(ni==512)fail("Too many imports");imported[ni++]=k;
 S s=(ni==1&&stdinSource)?stdinSource:readf(path,0);if(!s)fail(cat("Не удалось открыть ",path));
 if(!strncmp(s,"\xef\xbb\xbf",3))s+=3;
 Parser save=P;P=(Parser){s,0,1,k,1,0};lex();int first=0,tail=0;
 while(!is("<EOF>")){if(take(";"))continue;add(&first,&tail,statement());}
 int b=node(BLOCK,0,first,0,0);P=save;return b;
}
