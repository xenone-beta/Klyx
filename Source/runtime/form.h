// Multi-field modal form. All state belongs to the main GUI thread.
#ifdef KWIN
static V formInputs,formResult,formTitle,formButton;
static void setControl(H dialog,int id,S text){
 W*w=wstr(text);if(id)SetDlgItemTextW(dialog,id,w);else SetWindowTextW(dialog,w);free(w);
}
static I formProc(H h,unsigned msg,U w,I l){
 if(msg==272){
 setControl(h,0,formTitle->text);
 for(int i=0;i<formInputs->n;i++){
 setControl(h,100+i,formInputs->keys[i]->text);
 setControl(h,200+i,formInputs->items[i]->text);}
 setControl(h,1,formButton->text);setControl(h,2,"Cancel");return 1;}
 if(msg!=273||((w&65535)!=1&&(w&65535)!=2))return 0;
 if((w&65535)==1){
 W*buf=calloc(65536,2);if(!buf)die("form memory");
 for(int i=0;i<formInputs->n;i++){
 buf[0]=0;GetDlgItemTextW(h,200+i,buf,65536);
 int n=WideCharToMultiByte(65001,0,buf,-1,0,0,0,0);
 if(n<1)die("form encoding");V v=value(0,n-1,n-1);
 WideCharToMultiByte(65001,0,buf,-1,v->text,n,0,0);
 f_storeItem(formResult,formInputs->keys[i],v);}
 free(buf);}
 EndDialog(h,w&65535);return 1;
}
static void control(W**p,int style,int x,int y,int width,int height,int id,int type){
 W fields[]={style,style>>16,0,0,x,y,width,height,id,65535,type,0,0,0};
 memcpy(*p,fields,sizeof fields);*p+=14;
}
#endif
FN(form){
 if(ctx()->worker||b->kind!=5||b->n<1||b->n>10)die("form: main thread and 1..10 named fields required");
 V result=f_mapNew(0,0,0);
#ifdef KWIN
 W layout[384]={0x800,0x80c8,0,0,2*b->n+2,0,0,282,42+b->n*23,0,0,0},*pos=layout+12;
 for(int i=0;i<b->n;i++){
 control(&pos,0x50000000,9,12+i*23,85,14,100+i,130);
 control(&pos,0x50810080,96,9+i*23,176,16,200+i,129);}
 control(&pos,0x50010001,109,14+b->n*23,94,18,1,128);
 control(&pos,0x50010000,208,14+b->n*23,64,18,2,128);
 formInputs=b;formTitle=a;formButton=c;formResult=result;
 if(DialogBoxIndirectParamW(GetModuleHandleW(0),layout,0,formProc,0)<0)die("form creation");
 formInputs=formTitle=formResult=formButton=0;
#else
 void*h=dlopen("libgtk-3.so.0",RTLD_NOW);if(!h)die("Klyx: GTK 3 required");
 GTK(int,init_check,(void*,void*));GTK(void*,dialog_new,(void));GTK(void,window_set_title,(void*,S));
 GTK(void*,dialog_get_content_area,(void*));GTK(void*,label_new,(S));GTK(void*,entry_new,(void));
 GTK(void,entry_set_text,(void*,S));GTK(S,entry_get_text,(void*));GTK(void,container_add,(void*,void*));
 GTK(void,container_set_border_width,(void*,int));GTK(void*,dialog_add_button,(void*,S,int));
 GTK(void,widget_show_all,(void*));GTK(int,dialog_run,(void*));GTK(void,widget_destroy,(void*));
 GTK(int,events_pending,(void));GTK(int,main_iteration,(void));
 GTK(void*,grid_new,(void));GTK(void,grid_attach,(void*,void*,int,int,int,int));GTK(void,grid_set_row_spacing,(void*,int));GTK(void,grid_set_column_spacing,(void*,int));
 GTK(void,widget_set_size_request,(void*,int,int));GTK(void,label_set_xalign,(void*,float));
 if(!init_check(0,0))die("Klyx: GUI requires a display");
 void*d=dialog_new(),*box=dialog_get_content_area(d),*grid=grid_new(),*field[10];
 window_set_title(d,a->text);container_set_border_width(box,20);container_add(box,grid);
 grid_set_row_spacing(grid,10);grid_set_column_spacing(grid,18);
 for(int i=0;i<b->n;i++){
 void*l=label_new(b->keys[i]->text);label_set_xalign(l,0);grid_attach(grid,l,0,i,1,1);
 field[i]=entry_new();entry_set_text(field[i],b->items[i]->text);widget_set_size_request(field[i],240,-1);grid_attach(grid,field[i],1,i,1,1);}
 dialog_add_button(d,"Cancel",0);dialog_add_button(d,c->text,1);widget_show_all(d);
 if(dialog_run(d)==1)for(int i=0;i<b->n;i++)f_storeItem(result,b->keys[i],string(entry_get_text(field[i])));
 widget_destroy(d);while(events_pending())main_iteration();dlclose(h);
#endif
 return result;
}
