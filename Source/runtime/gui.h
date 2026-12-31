#ifdef KWIN
static W*wstr(S s){int n=MultiByteToWideChar(65001,0,s,-1,0,0);W*w=calloc(n+1,2);if(!w)die("UTF-16");MultiByteToWideChar(65001,0,s,-1,w,n);return w;}
extern int MessageBoxW(H,W*,W*,int),EndDialog(H,I),SetDlgItemTextW(H,int,W*),GetDlgItemTextW(H,int,W*,int);
extern I DialogBoxIndirectParamW(H,void*,H,I(*)(H,unsigned,U,I),I);
static W *caption,*label,*initial,*answer;
extern int SetWindowTextW(H,W*);
static I dialog(H h,unsigned msg,U w,I l){
 if(msg==272){SetWindowTextW(h,caption);SetDlgItemTextW(h,100,label);SetDlgItemTextW(h,101,initial);return 1;}
 if(msg==273&&((w&65535)==1||(w&65535)==2)){
 if((w&65535)==1)GetDlgItemTextW(h,101,answer,65536);
 EndDialog(h,w&65535);return 1;}
 return 0;
}
static V gui(int mode,S title,S text,S preset){if(ctx()->worker)die("GUI requires main thread");
 caption=wstr(title);label=wstr(text);V v=0;
 if(mode<2){int result=MessageBoxW(0,label,caption,mode?36:64);v=flag(mode?result==6:result==1);}
 else{
 // DLGTEMPLATE, DWORD-aligned controls in dialog units.
 static unsigned short tpl[]={
 0x800,0x80c8,0,0,4,0,0,240,90,0,0,0,
 0,0x5000,0,0,8,7,222,22,100,65535,130,0,0,0,
 0x80,0x5081,0,0,8,33,222,15,101,65535,129,0,0,0,
 1,0x5001,0,0,118,61,54,18,1,65535,128,'O','K',0,0,0,
 0,0x5001,0,0,176,61,54,18,2,65535,128,'C','a','n','c','e','l',0,0};
 initial=wstr(preset);answer=calloc(65536,2);if(!answer)die("dialog memory");
 if(DialogBoxIndirectParamW(GetModuleHandleW(0),tpl,0,dialog,0)<0)die("Klyx: dialog failed");
 int n=WideCharToMultiByte(65001,0,answer,-1,0,0,0,0);if(n<1)die("dialog encoding");
 v=value(0,n-1,n-1);WideCharToMultiByte(65001,0,answer,-1,v->text,n,0,0);free(initial);free(answer);
 }
 free(caption);free(label);return v;
}
#else
#include <dlfcn.h>
static V gui(int mode,S title,S text,S preset){if(ctx()->worker)die("GUI requires main thread");
 void*h=dlopen("libgtk-3.so.0",RTLD_NOW);if(!h)die("Klyx: GTK 3 required");
#define GTK(t,n,args) t(*n)args=dlsym(h,"gtk_" #n);if(!n)die("GTK symbol")
 GTK(int,init_check,(void*,void*));GTK(void*,dialog_new,(void));GTK(void,window_set_title,(void*,S));
 GTK(void*,dialog_get_content_area,(void*));GTK(void*,label_new,(S));GTK(void*,entry_new,(void));
 GTK(void,entry_set_text,(void*,S));GTK(S,entry_get_text,(void*));GTK(void,container_add,(void*,void*));
 GTK(void,container_set_border_width,(void*,int));GTK(void*,dialog_add_button,(void*,S,int));
 GTK(void,widget_show_all,(void*));GTK(int,dialog_run,(void*));GTK(void,widget_destroy,(void*));
 GTK(int,events_pending,(void));GTK(int,main_iteration,(void));
 if(!init_check(0,0))die("Klyx: GUI requires a display");
 void*d=dialog_new(),*box=dialog_get_content_area(d),*field=0;
 window_set_title(d,title);container_set_border_width(box,18);container_add(box,label_new(text));
 if(mode==2){field=entry_new();entry_set_text(field,preset);container_add(box,field);}
 if(mode)dialog_add_button(d,"Cancel",0);
 dialog_add_button(d,"OK",1);widget_show_all(d);int yes=dialog_run(d)==1;
 V v=field?string(yes?entry_get_text(field):""):flag(yes);
 widget_destroy(d);while(events_pending())main_iteration();return v;
}
#endif
FN(alert){return gui(0,a->text,b->text,"");}
FN(confirm){return gui(1,a->text,b->text,"");}
FN(prompt){return gui(2,a->text,b->text,c->text);}
