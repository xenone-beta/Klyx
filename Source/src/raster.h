static Canvas textures[2049],*dst;
static int textureCount;
static size_t textureBytes;
static Pixel color(V c){
 if(c.t==TEXT){
  S s=c.s;if(*s!='#'||strlen(s)!=7)fail("Color #RRGGBB");
  S end;U value=strtoll(s+1,&end,16);if(*end)fail("Color #RRGGBB");return 0xff000000u|value;
 }
 return 0xff000000u|(num(c)&0xffffff);
}
static Canvas*tex(V v){return &textures[checked(v,1,textureCount)];}
static V texture(int w,int h){
 size_t bytes=(size_t)w*h*4;
 if(textureCount>=2048||bytes>67108864-textureBytes)fail("Texture budget exceeded");
 Pixel*p=calloc(1,bytes);if(!p)fail("Out of memory");textureBytes+=bytes;
 textures[++textureCount]=(Canvas){w,h,p};return integer(textureCount);
}
static inline void pixel(int x,int y,Pixel c){
 if((unsigned)x<(unsigned)dst->w&&(unsigned)y<(unsigned)dst->h)dst->p[y*dst->w+x]=c;
}
static void box(int x,int y,int w,int h,Pixel c){
 int r=x+w,b=y+h;if(r>dst->w)r=dst->w;if(b>dst->h)b=dst->h;if(x<0)x=0;if(y<0)y=0;
 for(;y<b;y++)for(int i=x;i<r;i++)dst->p[y*dst->w+i]=c;
}
static void segment(int x,int y,int u,int v,Pixel c){
 int dx=fabs(u-x),sx=x<u?1:-1,dy=-fabs(v-y),sy=y<v?1:-1,e=dx+dy;
 for(;;){pixel(x,y,c);if(x==u&&y==v)break;int twice=e*2;if(twice>=dy){e+=dy;x+=sx;}if(twice<=dx){e+=dx;y+=sy;}}
}
static void triangle(int x,int y,int u,int v,int a,int b,Pixel c){
 if(y>v){int t=y;y=v;v=t;t=x;x=u;u=t;}if(v>b){int t=v;v=b;b=t;t=u;u=a;a=t;}
 if(y>v){int t=y;y=v;v=t;t=x;x=u;u=t;}
 if(y==b)return;
 for(int j=y<0?0:y;j<b&&j<dst->h;j++){
  int l=x+(I)(a-x)*(j-y)/(b-y);
  int r=j<v?x+(I)(u-x)*(j-y)/(v-y):u+(I)(a-u)*(j-v)/(b-v);
  if(l>r){int t=l;l=r;r=t;}box(l,j,r-l+1,1,c);
 }
}
static void blit(Canvas*s,int x,int y,int w,int h){
 if(w<1||h<1)return;
 for(int j=y<0?-y:0;j<h&&j+y<dst->h;j++){
  int row=(I)j*s->h/h*s->w;
  for(int i=x<0?-x:0;i<w&&i+x<dst->w;i++){
   Pixel c=s->p[row+(I)i*s->w/w];if(c>>24)pixel(x+i,y+j,c);
  }
 }
}
static const unsigned char glyphs[][5]={
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},
 {39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},{54,73,73,73,54},{38,73,73,73,62},
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},
 {127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},
 {127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
 {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},{3,4,120,4,3},
 {97,81,73,69,67},{64,32,16,8,4},{8,8,8,8,8},{0,0,54,0,0},{0,0,96,0,0},{8,8,62,8,8},
 {99,19,8,100,99},{0,0,127,0,0},{0,127,65,65,0},{0,65,65,127,0},{0,0,95,0,0},{0,8,20,34,0},{0,34,20,8,0}
};
static void label(S s,int x,int y,Pixel c,int scale){
 int first=x;S alphabet="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/-:.+%|[]!<>";
 for(;*s;s++){
  if(*s=='\n'){x=first;y+=9*scale;continue;}
  S p=strchr(alphabet,*s>='a'&&*s<='z'?*s-32:*s);
  if(p)for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(glyphs[p-alphabet][i]&(1<<j))box(x+i*scale,y+j*scale,scale,scale,c);
  x+=6*scale;
 }
}
static void screenshot(S path){
 Canvas f=gm.screen;if(!f.p)fail("No game surface");
 unsigned h[10]={40,f.w,-f.h,0x200001,0,f.w*f.h*4};
 unsigned bytesN=54+h[5],offset=54,zero=0;
 FILE*out=openf(path,"wb");if(!out)fail("Cannot create BMP");
 fwrite("BM",1,2,out);fwrite(&bytesN,4,1,out);fwrite(&zero,4,1,out);fwrite(&offset,4,1,out);fwrite(h,40,1,out);
 int ok=fwrite(f.p,1,h[5],out)==h[5];if(fclose(out)||!ok)fail("BMP write failed");
}
static V raster(S k,V*a,int n){
 if(F("texture")){NEED(2);return texture(checked(*a,1,4096),checked(a[1],1,4096));}
 if(F("target")){dst=n&&num(*a)?tex(*a):&gm.screen;return nil;}
 if(F("bmp")){
  NEED(1);Object*b=bufferOf(*a);unsigned char*p=b->data;
  if(b->size<54||memcmp(p,"BM",2))fail("Expected BMP");
  unsigned off,format,compression,header;int w,h;
  memcpy(&off,p+10,4);memcpy(&header,p+14,4);memcpy(&w,p+18,4);memcpy(&h,p+22,4);memcpy(&format,p+26,4);memcpy(&compression,p+30,4);
  if(header<40||off<54||w<1||w>4096||!h||h>4096||h< -4096||compression||(format!=0x180001&&format!=0x200001))fail("Expected RGB24/32 BMP");
  int bytesEach=format>>19,stride=(w*bytesEach+3)&~3,rows=h<0?-h:h;
  if(off>b->size||(size_t)(rows*stride)>b->size-off)fail("BMP truncated");
  V id=texture(w,rows);Pixel*data=tex(id)->p;Pixel key=n>1?color(a[1]):0;
  for(int y=0;y<rows;y++)for(int x=0;x<w;x++){
   unsigned char*q=p+off+(h<0?y:rows-y-1)*stride+bytesEach*x;
   Pixel c=0xff000000u|q[0]|(q[1]<<8)|(q[2]<<16);data[y*w+x]=c==key?0:c;
  }
  return id;
 }
 if(F("rgba")){
  NEED(3);Object*b=bufferOf(*a);int w=checked(a[1],1,4096),h=checked(a[2],1,4096);
  if(b->size!=4*(size_t)w*h)fail("RGBA size");
  V id=texture(w,h);Pixel*p=tex(id)->p;
  for(int i=0;i<w*h;i++){unsigned char*q=b->data+4*i;p[i]=((unsigned)q[3]<<24)|(q[0]<<16)|(q[1]<<8)|q[2];}return id;
 }
 if(!dst||!dst->p)fail("Create a Game or select a texture first");
 if(F("clear")){box(0,0,dst->w,dst->h,n?color(*a):0);return nil;}
 if(F("width"))return integer(dst->w);
 if(F("height"))return integer(dst->h);
 if(F("png")){NEED(1);exportPNG(str(*a),dst->w,dst->h,dst->p);return nil;}
 if(F("capture")){NEED(1);screenshot(str(*a));return nil;}
 if(F("rgb")){NEED(3);return integer((checked(*a,0,255)<<16)|(checked(a[1],0,255)<<8)|checked(a[2],0,255));}
 NEED(2);
 if(F("text")){NEED(4);label(str(*a),whole(a[1]),whole(a[2]),color(a[3]),n>4?checked(a[4],1,32):1);return nil;}
 if(F("sprite")){NEED(3);Canvas*s=tex(*a);blit(s,whole(a[1]),whole(a[2]),n>3?whole(a[3]):s->w,n>4?whole(a[4]):s->h);return nil;}
 int x=whole(*a),y=whole(a[1]);
 if(F("sample")){if(x<0||x>=dst->w||y<0||y>=dst->h)fail("Pixel bounds");return integer(dst->p[y*dst->w+x]&0xffffff);}
 NEED(3);
 if(F("pixel")){pixel(x,y,color(a[2]));return nil;}
 NEED(4);
 if(F("circle")){
  int r=checked(a[2],0,4096);Pixel c=color(a[3]);for(int d=-r;d<=r;d++){int w=sqrt(r*r-d*d);box(x-w,y+d,2*w+1,1,c);}return nil;
 }
 NEED(5);int u=whole(a[2]),v=whole(a[3]);
 if(F("line"))segment(x,y,u,v,color(a[4]));
 else if(F("rect"))box(x,y,u,v,color(a[4]));
 else if(F("triangle")){NEED(7);triangle(x,y,u,v,whole(a[4]),whole(a[5]),color(a[6]));}
 else fail(cat("graphics.",k));return nil;
}
