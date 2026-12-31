FN(editText){
 if(ctx()->worker||a->kind||b->kind||strlen(b->text)>30000)die("editText: main thread, title, up to 30000 bytes");
#ifdef KWIN
 W layout[128]={0x800,0x80c8,0,0,4,0,0,380,265,0,0,0},*pos=layout+12;
 control(&pos,0x50000000,10,7,320,12,100,130);
 control(&pos,0x50a11044,10,21,360,206,200,129);
 control(&pos,0x50010001,205,235,78,19,1,128);
 control(&pos,0x50010000,292,235,78,19,2,128);
 formInputs=f_mapNew(0,0,0);pair140(formInputs,"Text",b);
 formTitle=a;formButton=string("Save");formResult=f_mapNew(0,0,0);
 if(DialogBoxIndirectParamW(GetModuleHandleW(0),layout,0,formProc,0)<0)die("editor creation");
 V out=formResult->n?formResult->items[0]:f_noValue(0,0,0);
 formInputs=formTitle=formResult=formButton=0;
#else
 void*h=dlopen("libgtk-3.so.0",RTLD_NOW);if(!h)die("GTK 3 required");
 GTK(int,init_check,(void*,void*));GTK(void*,dialog_new,(void));GTK(void,window_set_title,(void*,S));
 GTK(void*,dialog_get_content_area,(void*));GTK(void*,text_view_new,(void));GTK(void*,text_view_get_buffer,(void*));
 GTK(void,text_buffer_set_text,(void*,S,int));GTK(void,text_buffer_get_bounds,(void*,void*,void*));
 GTK(S,text_buffer_get_text,(void*,void*,void*,int));GTK(void,container_add,(void*,void*));
 GTK(void,container_set_border_width,(void*,int));GTK(void*,dialog_add_button,(void*,S,int));
 GTK(void,widget_show_all,(void*));GTK(int,dialog_run,(void*));GTK(void,widget_destroy,(void*));
 GTK(int,events_pending,(void));GTK(int,main_iteration,(void));GTK(void,widget_set_size_request,(void*,int,int));
 GTK(void*,scrolled_window_new,(void*,void*));GTK(void,widget_set_vexpand,(void*,int));
 void(*release)(void*)=dlsym(h,"g_free");
 if(!release||!init_check(0,0))die("GUI unavailable");
 void*d=dialog_new(),*box=dialog_get_content_area(d),*view=text_view_new(),*scroll=scrolled_window_new(0,0),*buf=text_view_get_buffer(view);
 window_set_title(d,a->text);container_set_border_width(box,16);container_add(box,scroll);container_add(scroll,view);
 widget_set_size_request(scroll,640,400);widget_set_vexpand(scroll,1);text_buffer_set_text(buf,b->text,-1);
 dialog_add_button(d,"Cancel",0);dialog_add_button(d,"Save",1);widget_show_all(d);
 V out=f_noValue(0,0,0);
 if(dialog_run(d)==1){U start[32],end[32];text_buffer_get_bounds(buf,start,end);S s=text_buffer_get_text(buf,start,end,1);out=string(s);release(s);}
 widget_destroy(d);while(events_pending())main_iteration();dlclose(h);
#endif
 if(strlen(out->text)>30000)die("editText: text exceeds 30000 bytes");return out;
}
