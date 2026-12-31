#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
typedef struct List {void*data;struct List*next,*prev;} List;
static void*lib;
#define lookup(name) dlsym(lib,name)
static int fill(void*p){
 const char*(*type)(void*)=lookup("g_type_name_from_instance");
 if(!strcmp(type(p),"GtkTextView")){
 void*(*buffer)(void*)=lookup("gtk_text_view_get_buffer");
 void(*set)(void*,char*,int)=lookup("gtk_text_buffer_set_text");
 set(buffer(p),"Klyx\nТест 140",-1);return 1;}
 unsigned long(*ct)(void)=lookup("gtk_container_get_type");
 int(*isa)(void*,unsigned long)=lookup("g_type_check_instance_is_a");if(!isa(p,ct()))return 0;
 List*(*children)(void*)=lookup("gtk_container_get_children");List*l=children(p);
 for(List*i=l;i;i=i->next)if(fill(i->data))return 1;
 return 0;
}
static int respond(void*p){
 void(*response)(void*,int)=lookup("gtk_dialog_response");
 response(p,fill(p));return 0;
}
__attribute__((constructor))static void init(void){
 lib=dlopen("libgtk-3.so.0",RTLD_NOW);
 int(*timer)(unsigned,int(*)(void*),void*)=lookup("g_timeout_add");
 (void)timer;
}
static int find(void*unused){
 List*(*windows)(void)=lookup("gtk_window_list_toplevels");List*w=windows();
 char*(*title)(void*)=lookup("gtk_window_get_title");
 for(List*i=w;i;i=i->next){char*t=title(i->data);if(t&&!strcmp(t,"Klyx Write"))return respond(i->data);}
 return 1;
}
__attribute__((constructor(65535)))static void waitDialog(void){
 int(*timer)(unsigned,int(*)(void*),void*)=lookup("g_timeout_add");
 timer(150,find,0);
}
