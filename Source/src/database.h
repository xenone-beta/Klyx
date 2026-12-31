typedef void* Db;
#ifdef KWIN
#define API(r,f,args) static r (*f)args
#else
#define API(r,f,args) extern r f args
#endif
API(int,sqlite3_open,(S,Db*));
API(int,sqlite3_close,(Db));
API(int,sqlite3_prepare_v2,(Db,S,int,Db*,S*));
API(int,sqlite3_bind_text,(Db,int,S,int,void*));
API(int,sqlite3_step,(Db));
API(int,sqlite3_column_count,(Db));
API(S,sqlite3_column_name,(Db,int));
API(S,sqlite3_column_text,(Db,int));
API(int,sqlite3_finalize,(Db));
API(S,sqlite3_errmsg,(Db));
static V sql(V*a,int n){
#ifdef KWIN
 static H lib;
 if(!lib){
  lib=LoadLibraryW(wide(cat(env("SystemRoot"),"\\System32\\winsqlite3.dll")));
  if(!lib)fail("Windows SQLite required");
#define LOAD(f) f=GetProcAddress(lib,#f);if(!f)fail(#f)
  LOAD(sqlite3_open);LOAD(sqlite3_close);LOAD(sqlite3_prepare_v2);LOAD(sqlite3_bind_text);LOAD(sqlite3_step);LOAD(sqlite3_column_count);LOAD(sqlite3_column_name);LOAD(sqlite3_column_text);LOAD(sqlite3_finalize);LOAD(sqlite3_errmsg);
 }
#endif
 if(n<2||(n>2&&a[2].t!=LIST))fail("sql(file,statement,[values])");
 Db db=0,st=0;V result=object(LIST);
 if(sqlite3_open(str(*a),&db)||sqlite3_prepare_v2(db,str(a[1]),-1,&st,0)||!st)goto bad;
 if(n>2)for(int j=0;j<a[2].o->n;j++)if(sqlite3_bind_text(st,j+1,str(a[2].o->v[j]),-1,0))goto bad;
 int rc;
 while((rc=sqlite3_step(st))==100){
  V row=object(OBJ);
  for(int i=0;i<sqlite3_column_count(st);i++){S p=sqlite3_column_text(st,i);put(row,dupstr(sqlite3_column_name(st,i)),p?text(dupstr(p)):nil);}
  append(result.o,0,row);
 }
 if(rc!=101)goto bad;
 sqlite3_finalize(st);sqlite3_close(db);return result;
 bad:{S e=dupstr(sqlite3_errmsg(db));sqlite3_finalize(st);sqlite3_close(db);fail(e);return nil;}
}
