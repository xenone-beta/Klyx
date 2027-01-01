// Gradual static pass. Unknown types remain dynamic at VM boundaries.
static S hints[MAXSYM];static int signatures[MAXSYM];
static S inner14(S a){return a&&*a=='['&&strlen(a)>2?cut(a+1,strlen(a)-2):0;}
static S list14(S a){return a?cat("[",cat(a,"]")):"list";}
static void compatible(int x,S want,S actual){
 if(want&&actual&&((*want=='['&&eq(actual,"list"))||(*actual=='['&&eq(want,"list"))))return;
 if(want&&actual&&*want=='['&&*actual=='['){compatible(x,inner14(want),inner14(actual));return;}
 if(want&&actual&&!eq(want,"any")&&!eq(actual,"any")&&!eq(want,actual)){
 active=x;fail(cat("Type mismatch: expected ",cat(want,cat(", got ",actual))));}
}
static S resolve14(int x,int hint,Inst spec,S*types,S actual,int checking){
 Inst h=code[hint];
 if(h.a){
 if(checking)compatible(x,"list",actual);
 return list14(resolve14(x,h.a,spec,types,inner14(actual),checking));
 }
 int j=0;S want=sym[h.key];
 for(int v=spec.a;v&&j<8;v=code[v].next,j++)if(code[v].key==h.key){
 if(checking&&!types[j])types[j]=actual;want=types[j];break;}
 if(checking)compatible(x,want,actual);return want;
}
#include "check130.h"
static int strict16,checkingNative130;
static S inferRaw(int,int);
static S infer(int x,int depth){
 S t=inferRaw(x,depth);
 if(strict16&&x&&(!t||!*t||eq(t,"any")||eq(t,"list")||eq(t,"object")||strstr(t,"mixed"))){
 active=x;fail("strict: unknown or ambiguous type");}
 return t;
}
// Empty literals inherit only explicit, concrete list types.
// Preserve strict inference for non-literals and unannotated bindings.
static S contextual150(int x,S expected,int depth){
 if(depth>96){active=x;fail("strict: nesting limit");}
 if(strict16&&x&&code[x].op==ARR&&expected&&*expected=='['){
  S item=inner14(expected);
  if(!item||eq(item,"any")||eq(item,"object")||eq(item,"list"))fail("strict: expected concrete element type");
  for(int p=code[x].a;p;p=code[p].next)compatible(p,item,contextual150(p,item,depth+1));
  return expected;
 }
 return infer(x,depth);
}
static S inferRaw(int x,int depth){
 if(!x||depth>96)return 0;Inst t=code[x];S k=sym[t.key];
 switch(t.op){
 case NUM:return strchr(k,'.')?"float":"int";
 case STR:return "str";
 case MAP:return "object";
 case ARR:{
 S item=0;int unknown=0;
 for(int p=t.a;p;p=code[p].next){S a=infer(p,depth+1);if(!a)unknown=1;else if(!item)item=a;else if(!eq(item,a))item="mixed";}
 return list14(unknown?0:item);}
 case AWAIT:{S source=infer(t.a,depth+1);
 if(source&&!strncmp(source,"task:",5))return source+5;
 if(strict16){active=x;fail("await requires a typed task");}return 0;}
 case INDEX:{S a=infer(t.a,depth+1);S i=infer(t.b,depth+1);if(inner14(a))compatible(x,"int",i);return inner14(a);}
 case COND:{S test=infer(t.a,depth+1);if(strict16)compatible(x,"bool",test);S u=infer(t.b,depth+1),v=infer(t.c,depth+1);return eq(u,v)?u:0;}
 case REF:return eq(k,"true")||eq(k,"false")?"bool":eq(k,"null")?"null":hints[t.key];
 case UNARY:{S a=infer(t.a,depth+1);if(strict16&&(!eq(a,"float")||eq(k,"!")))compatible(x,eq(k,"!")?"bool":"int",a);return eq(k,"!")?"bool":a;}
 case BINARY:{
 S a=infer(t.a,depth+1),b=infer(t.b,depth+1);
 if(strict16){
 if(eq(k,"&&")||eq(k,"||")){compatible(x,"bool",a);compatible(x,"bool",b);return "bool";}
 if(eq(k,"==")||eq(k,"!="))compatible(x,a,b);
 else if(!(eq(k,"+")&&eq(a,"str")&&eq(b,"str"))){
 if(!(eq(a,"int")||eq(a,"float"))||!(eq(b,"int")||eq(b,"float"))){active=x;fail("strict: expected numeric operands");}
 }}
 if(eq(k,"==")||eq(k,"!=")||eq(k,"<")||eq(k,">")||eq(k,">=")||eq(k,"<="))return "bool";
 if(!a||!b||!strchr("+-*/%",*k))return 0;
 if(eq(a,"str")&&eq(k,"+"))return "str";
 if((eq(a,"int")||eq(a,"float"))&&(eq(b,"float")||eq(b,"int")))return eq(a,"float")||eq(b,"float")?"float":"int";
 compatible(x,a,b);return a;}
 case GET:{
  if(strict16&&eq(k,"length")){
   S base=infer(t.a,depth+1);
   if(inner14(base)||eq(base,"str"))return "int";
  }
  return 0;
 }
 case CALL:{
 if(strict16&&code[t.a].op==GET){
  Inst access=code[t.a];S method=sym[access.key];
  S base=infer(access.a,depth+1),item=inner14(base);
  if(item){
   int append=eq(method,"add")||eq(method,"push"),remove=eq(method,"remove");
   if(append||remove){
    if(!t.b||code[t.b].next||code[t.b].op==DEF){active=x;fail("strict: list method expects one value");}
    compatible(x,item,contextual150(t.b,item,depth+1));
    return remove?"bool":base;
   }
   if(eq(method,"pop")||eq(method,"clear")){
    if(t.b){active=x;fail("strict: list method takes no arguments");}
    return eq(method,"pop")?item:"null";
   }
  }
 }
 Inst f=code[code[t.a].op==REF?signatures[code[t.a].key]:0],spec=code[f.c];
 int typed=f.op==FUNC||(f.op==CLASS&&f.c),p=f.a,seen[32],used=0;S types[8]={0},args130[3]={0};int n130=0;
 if(code[t.a].op==GET&&eq(sym[code[t.a].key],"add")&&t.b){
 S item=inner14(infer(code[t.a].a,depth+1));if(item)compatible(x,item,infer(t.b,depth+1));}
 for(int i=t.b;i;i=code[i].next){
 int named=code[i].op==DEF;S a=infer(named?code[i].a:i,depth+1);
 if(n130<3)args130[n130]=a;n130++;
 if(!typed)continue;
 int field=p;if(named){field=f.a;while(field&&code[field].key!=code[i].key)field=code[field].next;}else p=code[p].next;
 active=x;if(!field||used>=32)fail("Unexpected argument");
 for(int j=0;j<used;j++)if(seen[j]==field)fail("Duplicate argument");
 seen[used++]=field;if(code[field].c)resolve14(x,code[field].c,spec,types,a,1);}
 if(!typed&&checkingNative130&&code[t.a].op==REF){
 S known=standard130(x,sym[code[t.a].key],args130,n130);if(known)return known;}
 if(!typed&&strict16&&code[t.a].op==REF){
 S name=sym[code[t.a].key];int f1=t.b,f2=code[f1].next,f3=code[f2].next;
 if(eq(name,"deepFreeze")||eq(name,"freeze")||eq(name,"isFrozen")){active=x;if(n130!=1||!inner14(args130[0]))fail("expected one typed list");return eq(name,"isFrozen")?"bool":args130[0];}
 if(!checkingNative130){
 if(eq(name,"delay")||eq(name,"readAsync")||eq(name,"ready")||eq(name,"cancelTask")||eq(name,"awaitAll")){
  active=x;if(n130!=1)fail("expected one argument");
  S first=args130[0];
  if(eq(name,"delay")){compatible(x,"int",first);return "task:bool";}
  if(eq(name,"readAsync")){compatible(x,"str",first);return "task:str";}
  if(eq(name,"awaitAll")){
   S task=inner14(first);if(!task||strncmp(task,"task:",5))fail("awaitAll requires list of tasks");
   return list14(task+5);
  }
  if(!first||strncmp(first,"task:",5))fail("expected task");return "bool";
 }
 if(eq(name,"awaitAny")){
  active=x;if(n130<1||n130>2)fail("awaitAny(tasks[, timeout])");
  S task=inner14(args130[0]);if(!task||strncmp(task,"task:",5))fail("awaitAny requires list of tasks");
  if(n130==2)compatible(x,"int",args130[1]);return "int";
 }
 }
 if(eq(name,"str")&&f1&&!f2)return "str";
 if(eq(name,"print"))return "null";
 if(eq(name,"assert")&&f1&&!f2){compatible(x,"bool",infer(f1,depth+1));return "null";}
 if(eq(name,"len")&&f1&&!f2){S v=infer(f1,depth+1);if(inner14(v)||eq(v,"str"))return "int";}
 if(eq(name,"getOr")&&f3&&!code[f3].next){
 S v=inner14(infer(f1,depth+1));compatible(x,"int",infer(f2,depth+1));compatible(x,v,infer(f3,depth+1));return v;}
 }
 if(!typed)return 0;
 for(int j=f.a;j;j=code[j].next){
 int present=0;for(int a=0;a<used;a++)if(seen[a]==j)present=1;
 if(!present&&!code[j].a){active=x;fail("Missing argument");}}
 if(f.op==CLASS)return sym[f.key];
 if(eq(sym[spec.key],"async")){
 S result=spec.b?resolve14(x,spec.b,spec,types,0,0):0;
 return result?cat("task:",result):0;
 }
 if(!eq(sym[spec.key],"strict")&&!eq(sym[spec.key],"typed"))return 0;
 return resolve14(x,spec.b,spec,types,0,0);}
 }return 0;
}
static int changes[MAXCODE],topHint;static S oldHint[MAXCODE];
static unsigned char writable150[MAXSYM],prior150[MAXCODE];
static void restore150(int base){
 while(topHint>base){
  int slot=--topHint,key=changes[slot];
  hints[key]=oldHint[slot];writable150[key]=prior150[slot];
 }
}
static void hint(int k,S v,int writable){if(topHint>=MAXCODE)fail("Type scope too large");prior150[topHint]=writable150[k];writable150[k]=writable;changes[topHint]=k;oldHint[topHint++]=hints[k];hints[k]=v;}
static int returns16(int x,int d){
 if(d>100)fail("strict: nesting limit");
 for(;x;x=code[x].next){Inst t=code[x];
 if(t.op==RETURN&&t.a)return 1;
 if(t.op==BLOCK&&returns16(t.a,d+1))return 1;
 if(t.op==IF&&t.c&&returns16(t.b,d+1)&&returns16(t.c,d+1))return 1;
 }return 0;
}
static void visitTypes(int x,S retType,int dep){
 if(dep>100)fail("Static nesting limit");
 int saved=topHint;
 // Track declared names in this scope without changing function signatures.
 for(;x;x=code[x].next){Inst t=code[x];
 switch(t.op){
 case IMPORT:case BLOCK:visitTypes(t.a,retType,dep+1);break;
 case FUNC:{
 if(strict16&&t.key){
  for(int j=saved;j<topHint;j++)if(changes[j]==t.key){active=x;fail("strict: duplicate binding");}
  hint(t.key,0,0);
 }
 Inst spec=code[t.c];int baseHint=topHint;
 if(strict16){
 active=x;
 if(!spec.b||(!eq(sym[spec.key],"strict")&&!eq(sym[spec.key],"typed")&&!eq(sym[spec.key],"async"))||!returns16(t.b,0))fail("strict: typed signature and return on every path required");
 for(int p=t.a;p;p=code[p].next){
 for(int q=t.a;q!=p;q=code[q].next)if(code[q].key==code[p].key)fail("strict: duplicate parameter");
 if(!code[p].c)fail("strict: parameter type required");
 if(code[p].a)compatible(p,sym[code[code[p].c].key],infer(code[p].a,0));}
 }
 for(int p=t.a;p;p=code[p].next)hint(code[p].key,code[p].c?sym[code[code[p].c].key]:0,1);
 visitTypes(t.b,(spec.b&&(eq(sym[spec.key],"strict")||eq(sym[spec.key],"typed")||eq(sym[spec.key],"async")))?sym[code[spec.b].key]:0,dep+1);
 restore150(baseHint);break;}
 case DEF:{if(strict16)for(int j=saved;j<topHint;j++)if(changes[j]==t.key){active=x;fail("strict: duplicate binding");}S expected=t.c?sym[code[t.c].key]:0,a=contextual150(t.a,expected,0);compatible(x,expected,a);hint(t.key,expected?expected:a,t.b==1||t.b==3);break;}
 case SET:{
 Inst target=code[t.a];
 if(strict16&&target.op==REF&&hints[target.key]&&!writable150[target.key]){
  active=x;fail(cat("strict: cannot reassign immutable binding ",cat(sym[target.key],". Use var for a mutable binding")));
 }
 if(strict16&&target.op!=REF&&target.op!=INDEX&&target.op!=GET){active=x;fail("strict: invalid assignment target");}
 if(strict16&&target.op==GET&&eq(sym[target.key],"length")){active=x;fail("strict: length is read-only");}
 S lhs=infer(t.a,0),rhs=contextual150(t.b,lhs,0);compatible(x,lhs,rhs);
 if(strict16&&!eq(sym[t.key],"=")&&!(eq(lhs,"int")||eq(lhs,"float")||(eq(lhs,"str")&&eq(sym[t.key],"+=")))){active=x;fail("strict: bad compound assignment");}break;}
 case LOOP:{int base=topHint;S source=infer(t.a,0);S end=infer(t.b,0);if(strict16&&t.b){compatible(x,"int",source);compatible(x,"int",end);}if(t.key)hint(t.key,t.b?"int":inner14(source),0);visitTypes(t.c,retType,dep+1);restore150(base);break;}
 case TRY:visitTypes(t.a,retType,dep+1);visitTypes(t.b,retType,dep+1);break;
 case DEFER:visitTypes(t.a,retType,dep+1);break;
 case IF:compatible(x,strict16?"bool":0,infer(t.a,0));visitTypes(t.b,retType,dep+1);visitTypes(t.c,retType,dep+1);break;
 case WHILE:compatible(x,strict16?"bool":0,infer(t.a,0));visitTypes(t.b,retType,dep+1);break;
 case RETURN:if(strict16&&(!retType||!t.a)){active=x;fail("strict: missing return type or value");}compatible(x,retType,contextual150(t.a,retType,0));break;
 case EXPR:infer(t.a,0);break;
 default:if(strict16){active=x;fail("strict: statement outside checked subset");}
 }}
 restore150(saved);
}
static void staticPass(void){
 for(int x=1;x<=nc;x++)if((code[x].op==FUNC||(code[x].op==CLASS&&code[x].c))&&code[x].key){int k=code[x].key;signatures[k]=signatures[k]?-1:x;}
 for(int k=1;k<=ns;k++)if(signatures[k]<0)signatures[k]=0;
 visitTypes(root,0,0);active=0;
}
