#ifdef KWIN
extern int MessageBoxW(H,W*,W*,int);
extern int PlaySoundW(W*,H,unsigned),OpenClipboard(H),CloseClipboard(void),EmptyClipboard(void);
extern H GetClipboardData(unsigned),SetClipboardData(unsigned,H),GlobalAlloc(unsigned,size_t),GlobalLock(H);
extern int GlobalUnlock(H);
extern H GlobalFree(H);
extern int GetSystemTimes(U*,U*,U*);
static V clip(V*a,int n){
 if(!OpenClipboard(0))return nil;
 V r=nil;
 if(n){
  S s=str(*a);int len=MultiByteToWideChar(65001,0,s,-1,0,0);
  H mem=GlobalAlloc(2,len*2);W*p=GlobalLock(mem);
  if(p){
   MultiByteToWideChar(65001,0,s,-1,p,len);GlobalUnlock(mem);
   if(EmptyClipboard()&&SetClipboardData(13,mem)){r=boolean(1);mem=0;}
  }
  if(mem)GlobalFree(mem);
 }else{
  H h=GetClipboardData(13);W*p=GlobalLock(h);
  if(p){r=text(utf(p));GlobalUnlock(h);}
 }
 CloseClipboard();return r;
}
static V cpu(void){
 static U pi=0,pk=0,pu=0;U i,k,u;
 if(!GetSystemTimes(&i,&k,&u))return nil;
 U total=k-pk+u-pu,idle=i-pi;
 V result=(pk&&total)?integer(((total-idle)*100)/total):nil;
 pi=i;pk=k;pu=u;return result;
}
#endif
