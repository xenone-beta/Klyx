 if(F("read_hex")){NEED(1);return text(hexAsset(str(*a)));}
 if(F("byte_at")||F("slice")){
  NEED(2);if(a[0].t!=TEXT)fail("expected UTF-8");
  S p=a[0].s;I i=num(a[1]),end=strlen(p);
  if(F("byte_at"))return integer(i<0||i>=end?-1:(unsigned char)p[i]);
  NEED(3);I j=num(a[2]);if(i<0||j<i||j>end)fail("slice range");return text(cut(p+i,j-i));
 }
 if(F("write_bytes")){
  NEED(2);if(a[1].t!=LIST)fail("expected list");Buffer buf={0};
  for(int i=0;i<a[1].o->n;i++){
   V v=a[1].o->v[i];
   if(v.t==TEXT)pushstr(&buf,v.s);
   else if(v.t==INT&&(U)v.i<256)ch(&buf,(char)v.i);
   else fail("expected byte or string");
  }
  if(n>2){
   if(a[2].t!=LIST)fail("expected 32-bit record list");
   for(int i=0;i<a[2].o->n;i++){
    V record=a[2].o->v[i];if(record.t!=LIST)fail("expected 32-bit record");
    for(int j=0;j<record.o->n;j++){
     V v=record.o->v[j];if(v.t!=INT||(U)v.i>4294967295ULL)fail("expected u32");
     unsigned value=(unsigned)v.i;
     unsigned char data[4]={value,value>>8,value>>16,value>>24};bytes(&buf,(S)data,4);
    }
   }
  }
  if(compilingSelf){captured=buf;return integer(buf.n);}
  S path=str(*a);
  if(!writef(path,buf.p?buf.p:"",buf.n))fail(cat("Cannot write ",path));
  free(buf.p);return integer(buf.n);
 }
