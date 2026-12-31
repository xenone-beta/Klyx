#ifdef KWIN
extern int FreeLibrary(H);
extern I _time64(I*);
extern int GlobalMemoryStatusEx(void*),GetSystemTimes(U*,U*,U*);
extern void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
extern double sin(double),cos(double);
extern H LoadLibraryExW(W*,H,unsigned);
#else
#include <sys/sysinfo.h>
#endif
static void pair140(V m,S key,V v){f_storeItem(m,string(key),v);}
FN(environment){
 if(a->kind||strchr(a->text,'='))die("environment: expected name");
#ifdef KWIN
 W*key=wstr(a->text);unsigned n=GetEnvironmentVariableW(key,0,0);
 if(!n||n>32768){free(key);return string("");}
 W*buf=calloc(n,2);if(!buf)die("environment memory");
 unsigned used=GetEnvironmentVariableW(key,buf,n);free(key);
 if(used>=n)die("environment changed");
 int len=WideCharToMultiByte(65001,0,buf,-1,0,0,0,0);if(len<1)die("environment encoding");
 V v=value(0,len-1,len-1);WideCharToMultiByte(65001,0,buf,-1,v->text,len,0,0);free(buf);return v;
#else
 S v=getenv(a->text);return string(v?v:"");
#endif
}
FN(clockMs){return num(ticks());}
FN(unixTime){
#ifdef KWIN
 return num(_time64(0));
#else
 return num(time(0));
#endif
}
FN(ram){
 V out=f_mapNew(0,0,0);U total=0,available=0;
#ifdef KWIN
 struct {unsigned len,load;U total,avail,rest[5];} s={sizeof s};
 if(!GlobalMemoryStatusEx(&s))die("memory status");total=s.total;available=s.avail;
#else
 struct sysinfo s;if(sysinfo(&s))die("memory status");total=(U)s.totalram*s.mem_unit;available=(U)s.freeram*s.mem_unit;
 FILE*f=fopen("/proc/meminfo","r");if(f){char line[256];U v;while(fgets(line,sizeof line,f))if(sscanf(line,"MemAvailable: %llu",&v)==1){available=v*1024;break;}fclose(f);}
#endif
 pair140(out,"total",num(total));pair140(out,"available",num(available));return out;
}
FN(cpuTime){
 U total=0,idle=0;V out=f_mapNew(0,0,0);
#ifdef KWIN
 U kernel,user;if(!GetSystemTimes(&idle,&kernel,&user))die("cpu status");total=kernel+user;
#else
 U q[8];FILE*f=fopen("/proc/stat","r");if(!f||fscanf(f,"cpu %llu %llu %llu %llu %llu %llu %llu %llu",q,q+1,q+2,q+3,q+4,q+5,q+6,q+7)!=8)die("cpu status");fclose(f);
 for(int i=0;i<8;i++)total+=q[i];idle=q[3]+q[4];
#endif
 pair140(out,"total",num(total));pair140(out,"idle",num(idle));return out;
}
FN(urlEncode){
 S hex="0123456789ABCDEF";if(strlen(a->text)>LIMIT/3)die("urlEncode limit");V out=value(0,0,strlen(a->text)*3);
 for(unsigned char*p=(unsigned char*)a->text;*p;p++){unsigned k=*p;if((k>='a'&&k<='z')||(k>='A'&&k<='Z')||(k>='0'&&k<='9')||strchr("-._~",k))out->text[out->n++]=k;
 else{out->text[out->n++]='%';out->text[out->n++]=hex[k>>4];out->text[out->n++]=hex[k&15];}}return out;
}
FN(checkedAdd){I x;if(__builtin_add_overflow(integer(a),integer(b),&x))die("integer overflow");return num(x);}
FN(checkedSub){I x;if(__builtin_sub_overflow(integer(a),integer(b),&x))die("integer overflow");return num(x);}
FN(checkedMul){I x;if(__builtin_mul_overflow(integer(a),integer(b),&x))die("integer overflow");return num(x);}
FN(startsWith){return flag(!strncmp(a->text,b->text,strlen(b->text)));}
FN(endsWith){size_t n=strlen(a->text),m=strlen(b->text);return flag(n>=m&&!strcmp(a->text+n-m,b->text));}
FN(min){return f_less(a,b,0)->n?a:b;}
FN(max){return f_less(a,b,0)->n?b:a;}
FN(clamp){if(f_less(c,b,0)->n)die("clamp bounds");return f_min(f_max(a,b,0),c,0);}
FN(abs){if(a->kind==7)return real130(__builtin_fabs(a->real));return integer(a)<0?f_checkedSub(num(0),a,0):a;}
FN(pow){return real130(pow(decimal(a),decimal(b)));}
FN(floor){return real130(floor(decimal(a)));}
FN(sin){return real130(sin(decimal(a)));}
FN(cos){return real130(cos(decimal(a)));}
static int compare140(const void*x,const void*y){
 V a=*(V*)x,b=*(V*)y;if(a->kind==0)return strcmp(a->text,b->text);if(a->kind==1)return (a->n>b->n)-(a->n<b->n);
 return (a->real>b->real)-(a->real<b->real);
}
FN(reversed){if(a->kind!=4)die("expected list");V r=f_listNew(0,0,0);for(int i=a->n;i>0;i--)f_push(r,a->items[i-1],0);return r;}
FN(sorted){V r=f_reversed(a,0,0);for(int i=0;i<r->n;i++){V v=r->items[i];if(v->kind!=r->items[0]->kind||(v->kind&&!numeric(v)))die("sorted: expected uniform numbers or strings");}
 if(r->n>1)qsort(r->items,r->n,sizeof(V),compare140);return r;}
#ifdef KWIN
#define SQLFN(ret,n,args) ret(*n)args=(void*)GetProcAddress(lib,"sqlite3_" #n);if(!n)die("SQLite API missing")
#else
#define SQLFN(ret,n,args) ret(*n)args=dlsym(lib,"sqlite3_" #n);if(!n)die("SQLite API missing")
#endif
FN(sql){
 if(a->kind||b->kind||c->kind!=4)die("sql(path, statement, params)");
#ifdef KWIN
 H lib=LoadLibraryExW(L"winsqlite3.dll",0,2048);
#else
 void*lib=dlopen("libsqlite3.so.0",RTLD_NOW);
#endif
 if(!lib)die("SQLite unavailable");
 SQLFN(int,open,(S,void**));SQLFN(int,close,(void*));SQLFN(int,prepare_v2,(void*,S,int,void**,S*));
 SQLFN(int,bind_parameter_count,(void*));SQLFN(int,bind_int64,(void*,int,I));SQLFN(int,bind_text,(void*,int,S,int,void*));
 SQLFN(int,bind_null,(void*,int));SQLFN(int,bind_double,(void*,int,double));SQLFN(int,step,(void*));SQLFN(int,finalize,(void*));
 SQLFN(int,column_count,(void*));SQLFN(int,column_type,(void*,int));SQLFN(I,column_int64,(void*,int));SQLFN(double,column_double,(void*,int));
 SQLFN(S,column_text,(void*,int));SQLFN(int,column_bytes,(void*,int));SQLFN(S,column_name,(void*,int));
 SQLFN(S,errmsg,(void*));SQLFN(int,busy_timeout,(void*,int));
 void*db=0,*stmt=0;S tail=0;
 if(open(a->text,&db))die("sql: open failed");busy_timeout(db,3000);
 if(prepare_v2(db,b->text,-1,&stmt,&tail)||!stmt)die(errmsg(db));
 while(*tail&&strchr(" \r\n\t",*tail))tail++;
 if(*tail||bind_parameter_count(stmt)!=c->n)die("sql: expected one statement and matching parameters");
 for(int i=0;i<c->n;i++){V v=c->items[i];int j=i+1;
 if(v->kind==0?bind_text(stmt,j,v->text,-1,0):v->kind==6?bind_null(stmt,j):v->kind==7?bind_double(stmt,j,v->real):v->kind<=2?bind_int64(stmt,j,v->n):1)die("sql: unsupported parameter");}
 V rows=f_listNew(0,0,0);int rc;
 while((rc=step(stmt))==100){
 V row=f_mapNew(0,0,0);for(int i=0;i<column_count(stmt);i++){
 int t=column_type(stmt,i);V v;
 if(t==1)v=num(column_int64(stmt,i));else if(t==2)v=real130(column_double(stmt,i));else if(t==5)v=f_noValue(0,0,0);
 else if(t==3){S s=column_text(stmt,i);if(!s||strlen(s)!=(size_t)column_bytes(stmt,i))die("sql: invalid text");v=string(s);}else die("sql: BLOB unsupported");
 S k=column_name(stmt,i);if(!k)die("sql column");pair140(row,k,v);}
 f_push(rows,row,0);}
 if(rc!=101)die(errmsg(db));finalize(stmt);close(db);
#ifdef KWIN
 FreeLibrary(lib);
#else
 dlclose(lib);
#endif
 return rows;
}
