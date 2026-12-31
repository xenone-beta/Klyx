#define main cli
#include "../src/main.c"
#undef main
int main(int argc,char**argv){
 self=argv[1];I x=21,y=0;
 for(int i=0;i<200;i++)if(KlyxCall("twice",&x,1,&y)||y!=42)return 1;
 puts("KlyxCall 42");return 0;
}
