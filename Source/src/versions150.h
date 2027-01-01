// Local KPM ranges select a stable numeric release at install time.
// klyx.lock always stores the concrete version.
typedef struct {int part[3];} Version150;
static int version150(S p,Version150*v){
 if(!p)return 0;
 for(int i=0;i<3;i++){
  if(!digit(*p)||(*p=='0'&&digit(p[1])))return 0;
  int n=0;while(digit(*p)){
   if(n>99999999)return 0;
   n=n*10+(*p++-'0');
  }
  v->part[i]=n;
  if(i<2&&*p++!='.')return 0;
 }
 return !*p;
}
static int compare150(Version150 a,Version150 b){
 for(int i=0;i<3;i++)if(a.part[i]!=b.part[i])return a.part[i]-b.part[i];
 return 0;
}
static S versions150(S dir){
 S path=join(dir,"versions"),raw=readf(path,0);
 if(!raw&&exists(path))fail("Cannot read KPM version index");
 if(raw&&strlen(raw)>1048576)fail("KPM version index limit");
 return raw?raw:"";
}
static S range150(S dir,S req){
 Version150 base={0},best={0};int found=0;
 if(!version150(req+1,&base))fail("Expected ^x.y.z or ~x.y.z");
 int fixed=*req=='~'?2:base.part[0]?1:base.part[1]?2:3;
 S raw=versions150(dir),match=0;
 while(*raw){
  S end=strchr(raw,'\n');if(!end)fail("Invalid KPM version index");
  S entry=cut(raw,end-raw);raw=end+1;Version150 here={0};
  if(!version150(entry,&here))fail("Invalid KPM version entry");
  if(compare150(here,base)<0||(found&&compare150(here,best)<=0))continue;
  if(memcmp(here.part,base.part,fixed*sizeof(int)))continue;
  match=entry;found=1;best=here;
 }
 if(!found)fail("No matching locally published version");
 return match;
}
static void index150(S dir,S ver){
 Version150 next={0},old={0};
 S latest=join(dir,"latest"),prev=readf(latest,0);
 if(version150(ver,&next)){
  S index=versions150(dir);
  if(!*index&&version150(prev,&old))index=cat(prev,"\n");
  index=cat(index,cat(ver,"\n"));
  if(!writef(join(dir,"versions"),index,strlen(index)))fail("KPM version index write failed");
  if(version150(prev,&old)&&compare150(old,next)>0)return;
 }
 if(!writef(latest,ver,strlen(ver)))fail("Cannot update registry");
}
