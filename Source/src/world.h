typedef struct {double x,y,angle,dx,dy,proj,eye,mid;} View;
static View view4;
static struct {
 int w,h,tiles[256][256];Canvas*walls[36],*ground,*sky,*ceiling;
 double heights[36],fov;float *depth;int drawn;
} scene;
static int cell(int x,int y){return x<0||x>=scene.w||y<0||y>=scene.h?1:scene.tiles[y][x];}
static int tileAt(double x,double y){
 if(!(x>=0&&x<scene.w&&y>=0&&y<scene.h))return 1;return cell(x,y);
}
static int solid(double x,double y,double r){
 if(!(x>=r&&x<scene.w-r&&y>=r&&y<scene.h-r))return 1;
 for(int j=y-r;j<=y+r;j++)for(int i=x-r;i<=x+r;i++)if(cell(i,j)){
  double dx=x-bound(x,i,i+1),dy=y-bound(y,j,j+1);if(dx*dx+dy*dy<=r*r)return 1;
 }return 0;
}
static void slide(V p,double dx,double dy){
 double x=prop(p,"x"),y=prop(p,"y"),r=bound(prop(p,"radius"),.01,.49);
 if(!(fabs(dx)<=128&&fabs(dy)<=128))fail("Move range");
 int count=1+(int)((fabs(dx)+fabs(dy))/.05);
 for(int i=0;i<count;i++){
  if(!scene.w||!solid(x+dx/count,y,r))x+=dx/count;
  if(!scene.w||!solid(x,y+dy/count,r))y+=dy/count;
 }
 put(p,"x",real(x));put(p,"y",real(y));
}
typedef struct {int i,j,sx,sy,side;double tx,ty,ax,ay,d;} Trace;
static Trace startRay(double x,double y,double dx,double dy){
 Trace r={0};r.i=floor(x);r.j=floor(y);r.sx=dx<0?-1:1;r.sy=dy<0?-1:1;
 r.ax=fabs(dx)<1e-12?1e30:fabs(1/dx);r.ay=fabs(dy)<1e-12?1e30:fabs(1/dy);
 r.tx=(dx<0?x-r.i:r.i+1-x)*r.ax;r.ty=(dy<0?y-r.j:r.j+1-y)*r.ay;return r;
}
static int march(Trace*r){
 r->side=r->tx>=r->ty;
 if(r->side){r->d=r->ty;r->ty+=r->ay;r->j+=r->sy;}
 else{r->d=r->tx;r->tx+=r->ax;r->i+=r->sx;}
 return cell(r->i,r->j);
}
static V physicsAPI(S k,V*a,int n){
 NEED(1);
 if(F("map")){
  if(a->t!=LIST||!a->o->n||a->o->n>256)fail("map rows 1..256");
  int w=0;
  for(int y=0;y<a->o->n;y++){
   V row=a->o->v[y];if(row.t!=TEXT)fail("map rows must be strings");
   if(!y)w=strlen(row.s);if(w<1||w>256||strlen(row.s)!=(size_t)w)fail("map width");
   for(int x=0;x<w;x++){
    char c=row.s[x];int v=c=='.'||c==' '?0:c=='#'?1:digit(c)?c-'0':c>='A'&&c<='Z'?c-'A'+10:-1;
    if(v<0)fail("map tile");scene.tiles[y][x]=v;
   }
  }scene.w=w;scene.h=a->o->n;return nil;
 }
 NEED(2);double x=dec(*a),y=dec(a[1]);
 if(F("tile"))return integer(tileAt(x,y));
 if(F("setTile")){NEED(3);int i=checked(*a,0,scene.w-1),j=checked(a[1],0,scene.h-1);scene.tiles[j][i]=checked(a[2],0,35);return nil;}
 if(F("blocked"))return boolean(solid(x,y,n>2?bound(dec(a[2]),0,8):0));
 if(F("overlap")){NEED(6);double dx=x-dec(a[3]),dy=y-dec(a[4]),r=dec(a[2])+dec(a[5]);return boolean(dx*dx+dy*dy<=r*r);}
 if(F("raycast")){
  NEED(3);if(tileAt(x,y))fail("Ray origin inside wall");
  double angle=dec(a[2]),limit=n>3?bound(dec(a[3]),0,1024):512,dx=cos(angle),dy=sin(angle);
  Trace r=startRay(x,y,dx,dy);int tile;
  do{tile=march(&r);}while(!tile&&r.d<limit);
  if(r.d>limit)return nil;
  V hit=point(x+dx*r.d,y+dy*r.d);put(hit,"distance",real(r.d));put(hit,"tile",integer(tile));
  put(hit,"side",integer(r.side));put(hit,"cellX",integer(r.i));put(hit,"cellY",integer(r.j));return hit;
 }
 fail(cat("physics.",k));return nil;
}
static inline Pixel shade4(Pixel p,int light){
 unsigned rb=(((p&0xff00ffu)*light)>>8)&0xff00ffu,g=(((p&0xff00)*light)>>8)&0xff00;
 return 0xff000000|rb|g;
}
static inline Pixel sample4(Canvas*t,double x,double y){
 int u=(int)((x-floor(x))*t->w),v=(int)((y-floor(y))*t->h);
 return t->p[(v>=t->h?0:v)*t->w+(u>=t->w?0:u)];
}
static void worldDraw(V p){
 if(!scene.w||!gm.screen.p||dst!=&gm.screen)fail("renderWorld requires map and screen");
 int w=dst->w,h=dst->h;double x=prop(p,"x"),y=prop(p,"y"),angle=prop(p,"angle");
 if(tileAt(x,y))fail("Camera inside a wall");
 double dx=cos(angle),dy=sin(angle),fov=scene.fov?scene.fov:.82,proj=w/(2*fov);
 double eye=bound(prop(p,"eye"),.1,.95),mid=h*.5+bound(prop(p,"pitch"),-.45,.45)*h;
 view4=(View){x,y,angle,dx,dy,proj,eye,mid};scene.drawn=1;
 for(int j=0;j<h;j++){
  int top=j+.5<mid;Canvas*t=top?scene.ceiling:scene.ground;
  double dist=proj*(top?1.35-eye:eye)/bound(fabs(j+.5-mid),.0001,h);
  int bright=bound(243-dist*15,60,240);
  double sx=x+dist*(dx+dy*fov),sy=y+dist*(dy-dx*fov),ux=-dy*dist/proj,uy=dx*dist/proj;
  Pixel*row=dst->p+j*w;
  for(int i=0;i<w;i++,sx+=ux,sy+=uy){
   scene.depth[j*w+i]=10000;
   row[i]=t?shade4(sample4(t,sx,sy),bright):top?0xff50768a:shade4(0xff657381,bright);
  }
 }
 for(int i=0;i<w;i++){
  double plane=(i+.5-w*.5)/proj,rx=dx-dy*plane,ry=dy+dx*plane;
  if(scene.sky&&!scene.ceiling){
   Canvas*s=scene.sky;double u=(angle+atan2(plane,1))/(2*PI4);
   int col=bound((u-floor(u))*s->w,0,s->w-1);
   for(int j=0;j<mid&&j<h;j++){
    int v=bound((1+(j-mid)/(h*.62))*s->h,0,s->h-1);dst->p[j*w+i]=s->p[v*s->w+col];
   }
  }
  Trace ray=startRay(x,y,rx,ry);int clip=h;
  for(int pass=0;pass<512&&clip>0;pass++){
   int tile=march(&ray);if(!tile)continue;
   double d=bound(ray.d,.002,1000),height=scene.heights[tile]?scene.heights[tile]:1.35;
   double start=mid+(eye-height)*proj/d,finish=mid+eye*proj/d;
   int top=bound(start,0,clip),bottom=bound(finish+1,0,clip);
   double u=ray.side?x+rx*d:y+ry*d;u-=floor(u);if((ray.side&&ry>0)||(!ray.side&&rx<0))u=1-u;
   Canvas*t=scene.walls[tile];int col=t?bound(u*t->w,0,t->w-1):0;
   int bright=bound((ray.side?218:270)-d*13,62,256);
   for(int j=top;j<bottom;j++){
    int v=t?bound((j+.5-start)*t->h/(finish-start),0,t->h-1):0;
    Pixel c=t?t->p[v*t->w+col]:0xff647782u;
    dst->p[j*w+i]=shade4(c,bright);scene.depth[j*w+i]=d;
   }
   if(top<clip)clip=top;
   if(height>=1.35||ray.i<0||ray.i>=scene.w||ray.j<0||ray.j>=scene.h)break;
  }
 }
}
static void billboard(Canvas*t,double x,double y,double size,double base){
 if(!scene.drawn||dst!=&gm.screen)fail("Call renderWorld before billboard");
 View v=view4;x-=v.x;y-=v.y;double z=x*v.dx+y*v.dy;if(!(z>.025&&z<512&&size>0&&size<64))return;
 double h=size*v.proj/z,w=h*t->w/t->h;
 double left=dst->w*.5+(y*v.dx-x*v.dy)*v.proj/z-w*.5,top=v.mid+(v.eye-base)*v.proj/z-h;
 for(int j=bound(top,0,dst->h);j<top+h&&j<dst->h;j++){
  int row=(int)bound((j+.5-top)*t->h/h,0,t->h-1)*t->w;
  for(int i=bound(left,0,dst->w);i<left+w&&i<dst->w;i++){
   int p=j*dst->w+i;if(z>=scene.depth[p])continue;
   Pixel c=t->p[row+(int)bound((i+.5-left)*t->w/w,0,t->w-1)];
   if(c>>24){dst->p[p]=shade4(c,bound(275-z*7,128,256));scene.depth[p]=z;}
  }
 }
}
#include "tri3.h"
static V graphicsAPI(S k,V*a,int n){
 if(F("camera")||F("quad3")||F("tri3"))return draw3(k,a,n);
 if(F("wall")){NEED(2);int tile=checked(*a,1,35);scene.walls[tile]=tex(a[1]);scene.heights[tile]=n>2?bound(dec(a[2]),.05,8):1.35;return nil;}
 if(F("floor")||F("sky")||F("ceiling")){
  Canvas*t=n&&num(*a)?tex(*a):0;if(F("floor"))scene.ground=t;else if(F("sky"))scene.sky=t;else scene.ceiling=t;return nil;
 }
 if(F("fov")){NEED(1);scene.fov=tan(bound(dec(*a),30,120)*PI4/360);return nil;}
 if(F("renderWorld")){NEED(1);worldDraw(*a);return nil;}
 if(F("billboard")){NEED(4);billboard(tex(*a),dec(a[1]),dec(a[2]),dec(a[3]),n>4?dec(a[4]):0);return nil;}
 return raster(k,a,n);
}
