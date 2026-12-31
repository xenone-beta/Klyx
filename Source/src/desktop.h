#ifdef KWIN
extern int GetDiskFreeSpaceExW(W*,U*,U*,U*),GetSystemPowerStatus(void*);
extern I SetClassLongPtrW(H,int,I);
extern H ShellExecuteW(H,W*,W*,W*,W*,int);
extern int GlobalMemoryStatusEx(void*),GetWindowTextLengthW(H),GetWindowTextW(H,W*,int),SetWindowTextW(H,W*),GetMessageW(void*,H,int,int),TranslateMessage(void*),ShowWindow(H,int),DestroyWindow(H),MessageBoxW(H,W*,W*,int),SetProcessDPIAware(void),GetDpiForSystem(void);
extern H CreateWindowExW(int,W*,W*,unsigned,int,int,int,int,H,H,H,void*),LoadCursorW(H,W*),LoadIconW(H,W*),GetStockObject(int),CreateSolidBrush(int);
extern I DefWindowProcW(H,unsigned,U,I),DispatchMessageW(void*),SendMessageW(H,unsigned,U,I);
extern unsigned short RegisterClassW(void*);
extern void PostQuitMessage(int);
extern U SetTimer(H,U,unsigned,H);
extern unsigned SetTextColor(H,unsigned),SetBkColor(H,unsigned);
extern int MoveWindow(H,int,int,int,int,int),IsWindowEnabled(H),EnableWindow(H,int);
static int dpi=96,columns=1,col,rowHeight,client,controlY[512],controlH[512],columnCount[512],columnIndex[512];
static int scale(int x){return (x*dpi+48)/96;}
static unsigned background=0x24211f;static H window,controls[512];static int ny,ctrls,ww;static V events[512];static S names[512];
static void arrange(int i){
 int gap=scale(10),count=columnCount[i],width=(client-scale(44)-(count-1)*gap)/count;
 if(width<1)width=1;
 MoveWindow(controls[i],scale(22)+(width+gap)*columnIndex[i],scale(controlY[i]),width,scale(controlH[i]),1);
}
static I windowProc(H h,unsigned m,U w,I l){
 if(m==5&&w!=1){client=l&65535;for(int i=1;i<=ctrls;i++)arrange(i);}
 if(m==2){PostQuitMessage(0);return 0;}
 if(m==312){SetTextColor((H)w,0xeeeeee);SetBkColor((H)w,background);return (I)GetStockObject(5);}
 if(m==275){static int polling;if(polling)return 0;polling=1;tick();polling=0;if(allocated>=512000&&calls==0){for(int i=1;i<=ctrls;i++)mark(names[i]);collect();}return 0;}
 if(m==273&&w<512&&events[w].t==FN){call(events[w],0,0,0,nil);return 0;}
 return DefWindowProcW(h,m,w,l);
}
static V launch(S s){return boolean((I)ShellExecuteW(0,L"open",wide(s),0,0,1)>32);}
static V uiwindow(S k,V*a,int n){
 if(window)fail("Одно окно на процесс");
 SetProcessDPIAware();unsigned(*getDpi)(void)=(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForSystem");if(getDpi)dpi=getDpi();H mod=GetModuleHandleW(0);
 struct{unsigned flags;I(*proc)(H,unsigned,U,I);int cb1,cb2;H mod,icon,cursor,brush;W *menu,*name;}wc={3,windowProc,0,0,mod,LoadIconW(mod,(W*)1),LoadCursorW(0,(W*)32512),CreateSolidBrush(0x24211f),0,L"KlyxApp3"};
 RegisterClassW(&wc);ww=n>1?num(a[1]):720;ny=22;
 window=CreateWindowExW(0,wc.name,wide(str(*a)),0x00cf0000,0x80000000,0x80000000,scale(ww),scale(n>2?num(a[2]):520),0,0,mod,0);
 if(!window)fail("CreateWindowExW failed");
 V r=object(OBJ);r.o->cls=-2;return r;
}
static void control(W*type,S label,S key,int style,int height,V event){
 if(++ctrls>=512)fail("Too many controls");
 int i=ctrls;events[i]=event;names[i]=dupstr(key);
 H h=CreateWindowExW(0,type,wide(label),0x50000000u|style,22,ny,ww-62,height,window,(H)(I)i,GetModuleHandleW(0),0);
 if(!h)fail("Control creation failed");
 controls[i]=h;SendMessageW(h,48,(U)GetStockObject(17),1);
 if(!client)client=scale(ww-16);
 controlY[i]=ny;controlH[i]=height;columnCount[i]=columns;columnIndex[i]=col;arrange(i);
 if(height>rowHeight)rowHeight=height;
 if(++col>=columns){ny+=rowHeight+10;rowHeight=col=0;}
}
static V uimethod(V v,S k,V*a,int n){
 if(F("show")){ShowWindow(window,1);SetTimer(window,1,80,0);I msg[10];while(GetMessageW(msg,0,0,0)>0){TranslateMessage(msg);DispatchMessageW(msg);}return nil;}
 if(F("close")){DestroyWindow(window);return nil;}
 NEED(1);
 if(F("grid")){
  I count=num(*a);if(count<1||count>12)fail("grid columns 1..12");
  if(col){ny+=rowHeight+10;rowHeight=col=0;}columns=count;return v;
 }
 if(F("background")){S s=str(*a);if(*s!='#'||strlen(s)!=7)fail("Use #RRGGBB");unsigned c=strtoll(s+1,0,16);background=(c>>16)|(c&65280)|((c&255)<<16);SetClassLongPtrW(window,-10,(I)CreateSolidBrush(background));return v;}
 if(F("text")||F("title"))control(L"STATIC",str(*a),n>1?str(a[1]):"",0,25,nil);
 else if(F("checkbox")){NEED(2);control(L"BUTTON",str(a[1]),str(*a),65539,30,n>=3?a[2]:nil);}
 else if(F("button")){NEED(2);control(L"BUTTON",str(*a),n>2?str(a[2]):"",65536,36,a[1]);}
 else if(F("input")||F("editor"))control(L"EDIT",n>1?str(a[1]):"",str(*a),0x810000|(F("editor")?0x201044:128),F("editor")?(n>2?num(a[2]):210):30,nil);
 else if(F("notify"))MessageBoxW(window,wide(str(a[n-1])),wide(n>1?str(a[0]):"Klyx"),0);
 else if(F("value")||F("set")||F("enable")||F("checked")){
  for(int i=1;i<=ctrls;i++)if(eq(names[i],str(*a))){
   if(F("enable")){NEED(2);EnableWindow(controls[i],truth(a[1]));return v;}
   if(F("checked")){if(n>1)SendMessageW(controls[i],241,truth(a[1]),0);return boolean(SendMessageW(controls[i],240,0,0)==1);}
   if(F("set")){NEED(2);W*w=wide(str(a[1]));SetWindowTextW(controls[i],w);free(w);return nil;}
   int len=GetWindowTextLengthW(controls[i]);W*w=alloc((len+2)*2);GetWindowTextW(controls[i],w,len+1);S result=utf(w);free(w);return text(result);
  }fail("Unknown control");
 }else fail(cat("Window: ",k));return v;
}
#else
static V launch(S s){fail("Windows only");return nil;}
static V uiwindow(S k,V*a,int n){fail("Windows desktop only");return nil;}
static V uimethod(V v,S k,V*a,int n){return nil;}
#endif
static V stats(){
 V o=object(OBJ);
#ifdef KWIN
 U mem[8]={64};GlobalMemoryStatusEx(mem);
 put(o,"cpu",cpu());
 U available,total,unused;if(GetDiskFreeSpaceExW(0,&available,&total,&unused)){put(o,"disk_free",integer(available));put(o,"disk_total",integer(total));}
 unsigned char power[12];if(GetSystemPowerStatus(power)){put(o,"battery",power[2]>100?nil:integer(power[2]));put(o,"plugged",power[0]==255?nil:boolean(power[0]));}
 put(o,"ram_total",integer(mem[1]));put(o,"ram_free",integer(mem[2]));put(o,"platform",text("Windows"));put(o,"cpus",integer(strtoll(env("NUMBER_OF_PROCESSORS"),0,10)));
#else
 put(o,"ram_total",integer(sysconf(_SC_PHYS_PAGES)*sysconf(_SC_PAGESIZE)));put(o,"ram_free",integer(sysconf(_SC_AVPHYS_PAGES)*sysconf(_SC_PAGESIZE)));put(o,"cpus",integer(sysconf(_SC_NPROCESSORS_ONLN)));put(o,"platform",text("Linux"));
#endif
 return o;
}
