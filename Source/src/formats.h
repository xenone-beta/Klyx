// Portable ZIP (STORE) and PNG encoders. Use standard checksums for interoperability.
static unsigned fileCRC(S bytes,size_t n){
 unsigned value=~0u;
 for(size_t i=0;i<n;i++){
  value^=(unsigned char)bytes[i];
  for(int j=0;j<8;j++)value=(value>>1)^(0xedb88320u&-(value&1));
 }
 return ~value;
}
static void le16(Buffer*b,unsigned v){ch(b,v);ch(b,v>>8);}
static void le32(Buffer*b,unsigned v){le16(b,v);le16(b,v>>16);}
static void be32(Buffer*b,unsigned v){ch(b,v>>24);ch(b,v>>16);ch(b,v>>8);ch(b,v);}
static void chunkPNG(Buffer*b,S type,S data,size_t len){
 be32(b,len);size_t start=b->n;bytes(b,type,4);if(len)bytes(b,data,len);
 be32(b,fileCRC(b->p+start,len+4));
}
static void exportPNG(S file,int width,int height,unsigned*rgba){
 Buffer output={0},header={0},raw={0},stream={0};
 bytes(&output,"\211PNG\r\n\032\n",8);be32(&header,width);be32(&header,height);bytes(&header,"\10\6\0\0\0",5);
 chunkPNG(&output,"IHDR",header.p,header.n);
 for(int y=0;y<height;y++){
  ch(&raw,0);
  for(int x=0;x<width;x++){unsigned p=rgba[y*width+x];be32(&raw,(p<<8)|(p>>24));}
 }
 ch(&stream,120);ch(&stream,1);
 unsigned a=1,c=0;
 for(size_t i=0;i<raw.n;){
  unsigned n=raw.n-i>65535?65535:raw.n-i;
  ch(&stream,i+n==raw.n);le16(&stream,n);le16(&stream,~n);bytes(&stream,raw.p+i,n);
  for(size_t end=i+n;i<end;i++){a=(a+(unsigned char)raw.p[i])%65521;c=(c+a)%65521;}
 }
 be32(&stream,c*65536+a);chunkPNG(&output,"IDAT",stream.p,stream.n);chunkPNG(&output,"IEND",0,0);
 int ok=writef(file,output.p,output.n);
 free(output.p);free(raw.p);free(header.p);free(stream.p);if(!ok)fail("PNG write");
}
static V zipStore(S file,V files){
 if(files.t!=OBJ||files.o->cls||files.o->n>65534)fail("zipStore(path,{name:sourcePath})");
 if(exists(file))fail("ZIP already exists");
 Buffer out={0},dir={0};
 for(int i=0;i<files.o->n;i++){
  S name=files.o->keys[i];size_t n=strlen(name),z=0;
  if(!n||n>255||strchr(name,'/')||strchr(name,'\\')||strchr(name,':')||eq(name,".")||eq(name,".."))fail("Expected a simple filename");
  S data=readf(str(files.o->v[i]),&z);if(!data)fail(cat("Cannot read ",name));
  unsigned crc=fileCRC(data,z),offset=out.n;
  for(int j=0;j<2;j++){
   Buffer*b=j?&dir:&out;le32(b,j?0x02014b50:0x04034b50);if(j)le16(b,20);
   le16(b,20);le16(b,2048);le16(b,0);le16(b,0);le16(b,33);
   le32(b,crc);le32(b,z);le32(b,z);le16(b,n);le16(b,0);
   if(j){le16(b,0);le16(b,0);le16(b,0);le32(b,0);le32(b,offset);}
   bytes(b,name,n);
  }
  bytes(&out,data,z);free(data);
 }
 unsigned start=out.n;if(dir.n)bytes(&out,dir.p,dir.n);le32(&out,0x06054b50);
 le32(&out,0);le16(&out,files.o->n);le16(&out,files.o->n);le32(&out,dir.n);le32(&out,start);le16(&out,0);
 int ok=writef(file,out.p,out.n);free(dir.p);free(out.p);if(!ok)fail("ZIP write");return integer(files.o->n);
}
static V csvRead(S s){
 V result=object(LIST);
 while(*s){
  V row=object(LIST);
  for(;;){
   Buffer field={0};
   if(*s=='"'){
    s++;for(;;){
     if(!*s)fail("CSV missing quote");
     if(*s=='"'){s++;if(*s!='"')break;}
     ch(&field,*s++);
    }
    if(*s&&*s!=','&&*s!='\r'&&*s!='\n')fail("CSV trailing data");
   }else while(*s&&*s!=','&&*s!='\r'&&*s!='\n')ch(&field,*s++);
   append(row.o,0,text(field.p?field.p:""));if(*s!=',')break;s++;
  }
  append(result.o,0,row);if(*s=='\r')s++;if(*s=='\n')s++;
 }
 return result;
}
static V csvWrite(V data){
 if(data.t!=LIST)fail("CSV rows");Buffer b={0};
 for(int i=0;i<data.o->n;i++){
  V row=data.o->v[i];if(row.t!=LIST)fail("CSV row");
  for(int j=0;j<row.o->n;j++){
   if(j)ch(&b,',');ch(&b,'"');
   for(S s=str(row.o->v[j]);*s;s++){if(*s=='"')ch(&b,*s);ch(&b,*s);}
   ch(&b,'"');
  }
  pushstr(&b,"\r\n");
 }
 return text(b.p?b.p:"");
}
