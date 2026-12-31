// Optional Klyx graphics primitives. Camera space uses +z forward.
// Triangle inputs are xyz,uv in world and texel units. No map or game state here.
typedef struct {double x,y,z,u,v;} GVertex;
static struct {double x,y,z,c,s,f,h,cp,sp,cr,sr;} cam3;
static GVertex cameraVertex(V*a){
 double dx=dec(a[0])-cam3.x,dy=dec(a[1])-cam3.y;
 double across=dx*cam3.s-dy*cam3.c,down=cam3.z-dec(a[2]),forward=dx*cam3.c+dy*cam3.s;
 double q=down*cam3.cp+forward*cam3.sp;
 return (GVertex){across*cam3.cr-q*cam3.sr,q*cam3.cr+across*cam3.sr,forward*cam3.cp-down*cam3.sp,dec(a[3]),dec(a[4])};
}
static GVertex interpolate3(GVertex a,GVertex b,double t){
 return (GVertex){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t};
}
static void raster3(Canvas*tex3,int light,GVertex*points,int count){
 int width=dst->w,height=dst->h;
 GVertex projected[8];double top=height,bottom=0;
 for(int i=0;i<count;i++){
  GVertex a=points[i];double w=1.0/a.z;
  a.x=width*.5+a.x*cam3.f*w;a.y=cam3.h+a.y*cam3.f*w;
  a.z=w;a.u*=w;a.v*=w;projected[i]=a;
  if(a.y<top)top=a.y;if(a.y>bottom)bottom=a.y;
 }
 int y0=bound(-floor(.5-top),0,height),y1=bound(-floor(.5-bottom),0,height);
 int tw=tex3->w,th=tex3->h;
 for(int y=y0;y<y1;y++){
  double scan=y+.5;GVertex l={.x=1e25},r={.x=-1e25};
  for(int i=0,j=count-1;i<count;j=i++){
   GVertex a=projected[j],b=projected[i];
   if((a.y>scan)==(b.y>scan))continue;
   GVertex p=interpolate3(a,b,(scan-a.y)/(b.y-a.y));
   if(p.x<l.x)l=p;if(p.x>r.x)r=p;
  }
  if(!(r.x>l.x))continue;
  int x0=bound(-floor(.5-l.x),0,width),x1=bound(-floor(.5-r.x),0,width);
  double step=1/(r.x-l.x),du=(r.u-l.u)*step,dv=(r.v-l.v)*step,dz=(r.z-l.z)*step;
  double d=x0+.5-l.x,u=l.u+d*du,v=l.v+d*dv,w=l.z+d*dz;
  for(int x=x0;x<x1;x++,u+=du,v+=dv,w+=dz){
   int k=y*width+x;if(w<=scene.depth[k]||w<1e-8)continue;
   double z=1/w;int tx=(int)bound(floor(u*z),-1e8,1e8)%tw,ty=(int)bound(floor(v*z),-1e8,1e8)%th;
   Pixel color=tex3->p[(ty<0?ty+th:ty)*tw+(tx<0?tx+tw:tx)];
   if(!(color>>24))continue;
   int b=light>=300?256:(int)bound(light*800/(650+z),34,256);
   dst->p[k]=shade4(color,b);scene.depth[k]=(float)w;
  }
 }
}
static V draw3(S k,V*a,int n){
 if(!gm.screen.p||dst!=&gm.screen)fail("3D requires the screen target");
 if(F("camera")){
  NEED(6);double t=dec(a[3]),pitch=n>6?dec(a[6]):0,roll=n>7?dec(a[7]):0;
  cam3=(typeof(cam3)){dec(*a),dec(a[1]),dec(a[2]),cos(t),sin(t),bound(dec(a[4]),1,10000),dec(a[5]),cos(pitch),sin(pitch),cos(roll),sin(roll)};
  memset(scene.depth,0,sizeof(float)*dst->w*dst->h);return nil;
 }
 int count=F("quad3")?4:3;NEED(2+5*count);
 Canvas*t=tex(*a);int light=whole(a[1]);GVertex input[4],clipped[8];int m=0;
 for(int i=0;i<count;i++)input[i]=cameraVertex(a+2+i*5);
 for(int i=0,j=count-1;i<count;j=i++){
  GVertex p=input[j],q=input[i];
  if((p.z>=1)!=(q.z>=1))clipped[m++]=interpolate3(p,q,(1-p.z)/(q.z-p.z));
  if(q.z>=1)clipped[m++]=q;
 }
 if(m>=3)raster3(t,light,clipped,m);return nil;
}
