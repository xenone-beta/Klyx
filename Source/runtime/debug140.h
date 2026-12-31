// Debug and profile builds pass immutable pointers into the emitted image.
static S frames140[97],sources140[16384];
static int lines140[97],mode140,next140,profile140;
static U counts140[16384];
static void print140(S label,V v){
 if(!v)return;
 if(v->kind==4||v->kind==5)printf("%s = %s(%d)\n",label,v->kind==4?"list":"map",(int)v->n);
 else printf("%s = %.144s\n",label,v->text);
}
FN(tracePoint){
 if(ctx()->worker)return 0;
 int depth=ctx()->depth,line=(int)(U)b,flags=(int)(U)c;
 S meta=(S)a;
 if(flags&4){profile140=1;if(line>=0&&line<16384){counts140[line]++;sources140[line]=meta;}return 0;}
 frames140[depth]=meta;lines140[depth]=line;
 if(!mode140)mode140=flags&2?2:1;
 if(!(flags&1)&&(mode140==2||(mode140==3&&depth>next140)))return 0;
 printf("%s:%d  [Enter] step  n next  o out  c continue  p name  bt stack  q quit\n",meta,line);
 for(;;){
 char command[161];int n=0,x;fflush(0);
 while((x=getchar())>=0&&x!=10)if(x!=13&&n<160)command[n++]=x;
 command[n]=0;
 if(x<0||!strcmp(command,"c")){mode140=2;return 0;}
 if(!strcmp(command,"q"))exit(0);
 if(!strcmp(command,"n")||!strcmp(command,"o")){mode140=3;next140=depth-(command[0]=='o');return 0;}
 if(!strcmp(command,"bt")){for(int i=depth;i>=0;i--)if(frames140[i])printf("#%d %s:%d\n",depth-i,frames140[i],lines140[i]);continue;}
 if(!strncmp(command,"p ",2)||!strcmp(command,"locals")){
 S p=meta+strlen(meta)+1;int found=0;
 for(int i=0;i<256&&*p;i++,p+=strlen(p)+1)if(*p!='-'&&(!strcmp(command,"locals")||!strcmp(command+2,p))){print140(p,ctx()->slots[i]);found++;}
 if(!found)puts("No matching locals");continue;}
 mode140=1;return 0;
 }}
static void report140(void){
 if(profile140)for(int i=0;i<16384;i++)if(counts140[i])printf("hits " FMT " %s:%d\n",(I)counts140[i],sources140[i],i);
}
