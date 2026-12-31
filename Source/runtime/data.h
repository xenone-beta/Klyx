static FILE*file130(S path,S mode){
#ifdef KWIN
 W*p=wstr(path),*m=wstr(mode);FILE*f=_wfopen(p,m);free(p);free(m);return f;
#else
 return fopen(path,mode);
#endif
}
FN(read){FILE*f=file130(a->text,"rb");if(!f)die("read: cannot open file");
 if(fseek(f,0,2))die("read: seek");I n=ftell(f);if(n<0||n>LIMIT||fseek(f,0,0))die("read: max 8 MiB");
 V v=value(0,n,n);size_t got=fread(v->text,1,n,f);fclose(f);if(got!=n||strlen(v->text)!=n)die("read: expected complete text file without NUL");return v;}
FN(exists){FILE*f=file130(a->text,"rb");if(f)fclose(f);return flag(f!=0);}
static V store130(V a,V b,S mode){
 if(b->kind)die("writeText: string required");FILE*f=file130(a->text,mode);if(!f)return flag(0);
 size_t n=strlen(b->text),w=fwrite(b->text,1,n,f);return flag(!fclose(f)&&n==w);}
FN(writeText){return store130(a,b,"wb");}
FN(appendText){return store130(a,b,"ab");}
typedef struct {S data;size_t n,cap;} Buf;
static void addBytes(Buf*b,S s,size_t n){
 if(n>LIMIT-b->n)die("Klyx: buffer over 8 MiB");
 if(b->n+n>=b->cap){b->cap=2*(b->n+n+32);b->data=realloc(b->data,b->cap);if(!b->data)die("buffer");}
 memcpy(b->data+b->n,s,n);b->n+=n;b->data[b->n]=0;}
static void addText(Buf*b,S s){addBytes(b,s,strlen(s));}
static void quote(Buf*b,S s){
 addText(b,"\"");for(;*s;s++){
 unsigned char c=*s;if(c<32){char esc[12];snprintf(esc,12,"\\u%04x",c);addText(b,esc);}
 else{if(c=='"'||c=='\\')addText(b,"\\");addBytes(b,s,1);}
 }addText(b,"\"");
}
static void encode130(Buf*b,V a,int depth){
 if(depth>64)die("json: depth limit or cycle");
 if(a->kind==0)quote(b,a->text);
 else if(a->kind==1||a->kind==2)addText(b,a->text);
 else if(a->kind==7){addText(b,a->text);if(!strchr(a->text,'.')&&!strchr(a->text,'e'))addText(b,".0");}
 else if(a->kind==6)addText(b,"null");
 else if(a->kind==3)die("json: task");
 else{addText(b,a->kind==4?"[":"{");
 for(int i=0;i<a->n;i++){
 if(i)addText(b,",");if(a->kind==5){quote(b,a->keys[i]->text);addText(b,":");}
 encode130(b,a->items[i],depth+1);}
 addText(b,a->kind==4?"]":"}");}
}
FN(json){Buf out={0};encode130(&out,a,0);V result=string(out.data);free(out.data);return result;}
static S skip130(S p){while(*p==' '||*p==10||*p==13||*p==9)p++;return p;}
static unsigned hex130(S*ptr){
 unsigned v=0;for(int i=0;i<4;i++){
 int ch=*(*ptr)++;if(ch>='0'&&ch<='9')ch-='0';else if((ch|32)>='a'&&(ch|32)<='f')ch=(ch|32)-87;else die("JSON: bad escape");
 v=v*16+ch;}return v;
}
static void scalar130(Buf*b,unsigned v){
 if(!v||v>0x10ffff||(v>=0xd800&&v<=0xdfff))die("JSON: unsupported Unicode scalar");
 char s[4];int n=v<128?1:v<2048?2:v<65536?3:4;
 for(int i=n-1;i;i--){s[i]=128+(v&63);v>>=6;}s[0]=(n==1?0:n==2?192:n==3?224:240)+v;
 addBytes(b,s,n);
}
static V jsonString(S*ptr){
 S p=*ptr;if(*p++!='"')die("JSON: string required");Buf b={0};
 while(*p!='"'){
 if((unsigned char)*p<32)die("JSON: control character");
 if(*p!='\\'){addBytes(&b,p++,1);continue;}
 p++;if(*p=='u'){p++;unsigned n=hex130(&p);
 if(n>=0xd800&&n<=0xdbff){
 if(p[0]!='\\'||p[1]!='u')die("JSON: missing low surrogate");p+=2;
 unsigned low=hex130(&p);if(low<0xdc00||low>0xdfff)die("JSON: invalid surrogate");
 n=65536+((n-0xd800)<<10)+(low-0xdc00);}
 scalar130(&b,n);
 }else{
 S escapes="\"\\/bfnrt",q=strchr(escapes,*p);if(!*p||!q)die("JSON: invalid escape");
 addBytes(&b,"\"\\/\b\f\n\r\t"+(q-escapes),1);p++;}
 }
 *ptr=p+1;V v=string(b.data?b.data:"");free(b.data);return v;
}
static V parse130(S*ptr,int depth){
 if(depth>64)die("JSON: nesting limit");
 S p=skip130(*ptr);V v=0;
 if(*p=='"')v=jsonString(&p);
 else if(*p=='['||*p=='{'){
 int map=*p=='{';char end=map?'}':']';v=map?f_mapNew(0,0,0):f_listNew(0,0,0);p=skip130(p+1);
 if(*p!=end)for(;;){
 V key=0;if(map){key=jsonString(&p);p=skip130(p);if(*p++!=':')die("JSON: expected colon");}
 V item=parse130(&p,depth+1);
 if(map)f_storeItem(v,key,item);else f_push(v,item,0);
 p=skip130(p);if(*p==end)break;if(*p++!=',')die("JSON: expected comma");p=skip130(p);}
 p++;
 }else if(!strncmp(p,"true",4)){v=flag(1);p+=4;}
 else if(!strncmp(p,"false",5)){v=flag(0);p+=5;}
 else if(!strncmp(p,"null",4)){v=f_noValue(0,0,0);p+=4;}
 else{
 S begin=p;int neg=*p=='-';if(neg)p++;if(*p<'0'||*p>'9')die("JSON: expected value");
 if(*p=='0'&&p[1]>='0'&&p[1]<='9')die("JSON: leading zero");
 U n=0,max=(U)INT64_MAX+neg;int overflow=0,real=0;
 while(*p>='0'&&*p<='9'){int d=*p++-'0';if(n>(max-d)/10)overflow=1;n=n*10+d;}
 if(*p=='.'){real=1;p++;if(*p<'0'||*p>'9')die("JSON: fraction");while(*p>='0'&&*p<='9')p++;}
 if(*p=='e'||*p=='E'){real=1;p++;if(*p=='+'||*p=='-')p++;if(*p<'0'||*p>'9')die("JSON: exponent");while(*p>='0'&&*p<='9')p++;}
 if(real)v=real130(strtod(begin,0));
 else {if(overflow)die("JSON: int64 overflow");v=num(neg?0-n:n);}}

 *ptr=p;return v;
}
FN(parseJson){S p=a->text;V v=parse130(&p,0);if(*skip130(p))die("JSON: trailing data");return v;}
