// Optional GTK 3 backend. Keep the CLI usable on headless systems without GTK.
typedef void *Gtk150;
typedef struct {Gtk150 widget;S key;int kind;V action;} Control150;
static struct {Gtk150 lib,win,box,row;int columns,col,count,showing;Control150 items[512];} desk150;
static void *gtkSymbol150(S name){
 void*f=dlsym(desk150.lib,name);if(!f)fail(cat("GTK missing ",name));return f;
}
#define GTK150(name,ret,...) ((ret(*)(__VA_ARGS__))gtkSymbol150(#name))
#define CALL150(name,widget) GTK150(name,void,Gtk150)(widget)
static void clicked150(Gtk150 widget,void*data){
 Control150*c=data;if(c->action.t==FN)call(c->action,0,0,0,nil);
}
static void destroyed150(Gtk150 widget,void*data){desk150.win=0;}
static void signal150(Gtk150 widget,S event,void(*callback)(Gtk150,void*),void*data){
 GTK150(g_signal_connect_data,unsigned long,Gtk150,S,void(*)(Gtk150,void*),void*,void*,int)(widget,event,callback,data,0,0);
}
static V uiwindow(S k,V*a,int n){
 if(desk150.lib)fail("One window per process");
 void*lib=dlopen("libgtk-3.so.0",RTLD_NOW|RTLD_LOCAL);
 if(!lib)fail("Window requires GTK 3 on Linux");
 desk150.lib=lib;
 if(!GTK150(gtk_init_check,int,int*,char***)(0,0)){desk150.lib=0;dlclose(lib);fail("GTK requires a graphical session");}
 Gtk150 win=desk150.win=GTK150(gtk_window_new,Gtk150,int)(0);
 GTK150(gtk_window_set_title,void,Gtk150,S)(win,str(a[0]));
 GTK150(gtk_window_set_default_size,void,Gtk150,int,int)(win,n>1?num(a[1]):720,n>2?num(a[2]):520);
 GTK150(gtk_container_set_border_width,void,Gtk150,unsigned)(win,18);
 desk150.box=GTK150(gtk_box_new,Gtk150,int,int)(1,10);
 GTK150(gtk_container_add,void,Gtk150,Gtk150)(win,desk150.box);
 desk150.columns=1;signal150(win,"destroy",destroyed150,0);
 V result=object(OBJ);result.o->cls=-2;return result;
}
static void pack150(Gtk150 box,Gtk150 child,int grow){
 GTK150(gtk_box_pack_start,void,Gtk150,Gtk150,int,int,unsigned)(box,child,grow,1,0);
}
static void setText150(Control150*c,S textValue){
 if(c->kind==1)GTK150(gtk_entry_set_text,void,Gtk150,S)(c->widget,textValue);
 else if(c->kind==2){
  Gtk150 buf=GTK150(gtk_text_view_get_buffer,Gtk150,Gtk150)(c->widget);
  GTK150(gtk_text_buffer_set_text,void,Gtk150,S,int)(buf,textValue,-1);
 }else if(c->kind==3||c->kind==4)GTK150(gtk_button_set_label,void,Gtk150,S)(c->widget,textValue);
 else GTK150(gtk_label_set_text,void,Gtk150,S)(c->widget,textValue);
}
static V readText150(Control150*c){
 if(c->kind==2){
  Gtk150 buf=GTK150(gtk_text_view_get_buffer,Gtk150,Gtk150)(c->widget);
  // GtkTextIter is opaque. Reserve aligned storage, never access its fields.
  U begin[32],end[32];GTK150(gtk_text_buffer_get_bounds,void,Gtk150,void*,void*)(buf,begin,end);
  S raw=GTK150(gtk_text_buffer_get_text,S,Gtk150,void*,void*,int)(buf,begin,end,1);
  S copy=dupstr(raw);CALL150(g_free,raw);return text(copy);
 }
 S value=c->kind==1?GTK150(gtk_entry_get_text,S,Gtk150)(c->widget):
  c->kind==0?GTK150(gtk_label_get_text,S,Gtk150)(c->widget):GTK150(gtk_button_get_label,S,Gtk150)(c->widget);
 return text(dupstr(value?value:""));
}
static V uimethod(V v,S k,V*a,int n){
 Gtk150 win=desk150.win;if(!win)fail("Window is closed");
 if(F("close")){CALL150(gtk_widget_destroy,win);return nil;}
 if(F("show")){
  if(desk150.showing)fail("Window already shown");
  desk150.showing=1;CALL150(gtk_widget_show_all,win);
  while(desk150.win){
   for(int i=0;i<32&&desk150.win&&GTK150(gtk_events_pending,int,void)();i++)
    GTK150(gtk_main_iteration_do,int,int)(0);
   if(!desk150.win)break;
   tick();
   if(allocated>=512000&&!calls){
    for(int i=0;i<desk150.count;i++)mark(desk150.items[i].key);
    collect();
   }
   pausems(10);
  }
  return nil;
 }
 NEED(1);S key=str(a[0]);
 if(F("grid")){
  I cols=num(a[0]);if(cols<1||cols>12)fail("grid columns 1..12");
  desk150.columns=cols;desk150.col=0;return v;
 }
 if(F("background")){
  if(strlen(key)!=7||*key!='#')fail("Use #RRGGBB");
  double color[4];if(!GTK150(gdk_rgba_parse,int,void*,S)(color,key))fail("Invalid color");
  GTK150(gtk_widget_override_background_color,void,Gtk150,int,void*)(win,0,color);return v;
 }
 if(F("notify")){
  Gtk150 dialog=GTK150(gtk_message_dialog_new,Gtk150,Gtk150,int,int,int,S,...)(win,3,0,1,"%s",str(a[n-1]));
  GTK150(gtk_window_set_title,void,Gtk150,S)(dialog,n>1?key:"Klyx");
  GTK150(gtk_dialog_run,int,Gtk150)(dialog);CALL150(gtk_widget_destroy,dialog);return nil;
 }
 if(F("set")||F("value")||F("enable")||F("checked")){
  for(int i=0;i<desk150.count;i++){
   Control150*c=desk150.items+i;if(!eq(c->key,key))continue;
   if(F("value"))return readText150(c);
   if(F("checked")){
    if(c->kind!=4)fail("Expected checkbox");
    if(n>1)GTK150(gtk_toggle_button_set_active,void,Gtk150,int)(c->widget,truth(a[1]));
    return boolean(GTK150(gtk_toggle_button_get_active,int,Gtk150)(c->widget));
   }
   NEED(2);if(F("enable")){GTK150(gtk_widget_set_sensitive,void,Gtk150,int)(c->widget,truth(a[1]));return v;}
   setText150(c,str(a[1]));return nil;
  }
  fail("Unknown control");
 }
 if(desk150.count>=512)fail("Too many controls");
 Control150*c=desk150.items+desk150.count;Gtk150 child=0;
 if(F("text")||F("title")){
  c->widget=GTK150(gtk_label_new,Gtk150,S)(key);
  GTK150(gtk_label_set_xalign,void,Gtk150,float)(c->widget,0);
  key=n>1?str(a[1]):"";
 }else if(F("input")||F("editor")){
  c->kind=F("editor")?2:1;
  c->widget=c->kind==2?GTK150(gtk_text_view_new,Gtk150,void)():GTK150(gtk_entry_new,Gtk150,void)();
  if(n>1)setText150(c,str(a[1]));
  if(c->kind==2){
   child=GTK150(gtk_scrolled_window_new,Gtk150,void*,void*)(0,0);
   GTK150(gtk_container_add,void,Gtk150,Gtk150)(child,c->widget);
   GTK150(gtk_widget_set_size_request,void,Gtk150,int,int)(child,-1,n>2?num(a[2]):210);
  }
 }else if(F("checkbox")||F("button")){
  NEED(2);
  if(F("checkbox")){
   c->kind=4;c->widget=GTK150(gtk_check_button_new_with_label,Gtk150,S)(str(a[1]));
   if(n>2)c->action=a[2];
  }else{
   c->kind=3;c->widget=GTK150(gtk_button_new_with_label,Gtk150,S)(key);
   key=n>2?str(a[2]):"";c->action=a[1];
  }
  if(c->action.t==FN)signal150(c->widget,"clicked",clicked150,c);
 }else fail(cat("Window: ",k));
 c->key=dupstr(key);desk150.count++;
 if(!desk150.col){
  desk150.row=GTK150(gtk_box_new,Gtk150,int,int)(0,10);
  GTK150(gtk_box_set_homogeneous,void,Gtk150,int)(desk150.row,1);
  pack150(desk150.box,desk150.row,c->kind==2);
 }
 pack150(desk150.row,child?child:c->widget,1);
 desk150.col=(desk150.col+1)%desk150.columns;
 if(desk150.showing)CALL150(gtk_widget_show_all,desk150.row);
 return v;
}
#undef GTK150
#undef CALL150
