static void reserve(V v){
 if(v->n<v->capacity)return;
 int cap=v->capacity?2*v->capacity:4;
 if(cap>1048576)die("Klyx: collection limit");
 size_t delta=(cap-v->capacity)*sizeof(V)*(v->kind==5?2:1);budget(delta);v->bytes+=delta;
 v->items=realloc(v->items,cap*sizeof(V));if(!v->items)die("list memory");
 if(v->kind==5){v->keys=realloc(v->keys,cap*sizeof(V));if(!v->keys)die("map memory");}
 v->capacity=cap;
}
static int lookup(V a,V b){
 if(a->kind==4){I i=integer(b);return i>=0&&i<a->n?(int)i:-1;}
 if(a->kind!=5||b->kind)die("Klyx: expected list index or string key");
 for(int i=0;i<a->n;i++)if(!strcmp(a->keys[i]->text,b->text))return i;
 return -1;
}
FN(listNew){return value(4,0,0);}
FN(mapNew){return value(5,0,0);}
FN(push){if(a->kind!=4||a->frozen)die("Klyx: expected writable list");reserve(a);a->items[a->n++]=b;return a;}
FN(pop){if(a->kind!=4||a->frozen||!a->n)die("Klyx: cannot pop");return a->items[--a->n];}
FN(freeze){if(a->kind<4)die("Klyx: expected collection");a->frozen=1;return a;}
FN(isFrozen){return flag(a->frozen);}
FN(getOr){int i=lookup(a,b);return i<0?c:a->items[i];}
FN(loadItem){int i=lookup(a,b);if(i<0)die("Klyx: array index out of bounds or missing key");return a->items[i];}
FN(storeItem){
 if(a->frozen)die("Klyx: frozen collection");
 int i=lookup(a,b);if(i<0){
 if(a->kind!=5)die("Klyx: array index out of bounds");
 reserve(a);i=a->n++;a->keys[i]=b;
 }
 a->items[i]=c;return a;
}
FN(keys){if(a->kind!=5)die("keys expects map");V out=f_listNew(0,0,0);for(int i=0;i<a->n;i++)f_push(out,a->keys[i],0);return out;}
FN(sum){if(a->kind!=4)die("sum expects list");U n=0;double x=0;int real=0;for(int i=0;i<a->n;i++){V item=a->items[i];if(!real&&item->kind==7){real=1;x=(I)n;}if(real)x+=decimal(item);else n+=integer(item);}return real?real130(x):num(n);}
FN(join){if(a->kind!=4||b->kind)die("join(list,separator)");size_t n=0;
 for(int i=0;i<a->n;i++){n+=strlen(a->items[i]->text)+(i?strlen(b->text):0);if(n>LIMIT)die("join limit");}
 V out=value(0,n,n);S p=out->text;for(int i=0;i<a->n;i++){if(i){strcpy(p,b->text);p+=strlen(p);}strcpy(p,a->items[i]->text);p+=strlen(p);}return out;}
FN(split){S s=a->text,t=b->text;size_t len=strlen(t);if(!len)die("split: empty delimiter");
 V out=f_listNew(0,0,0);for(;;){S p=strstr(s,t);if(!p){f_push(out,string(s),0);break;}
 V part=value(0,p-s,p-s);memcpy(part->text,s,p-s);f_push(out,part,0);s=p+len;}return out;}
FN(divide){if(a->kind==7||b->kind==7){if(decimal(b)==0)die("Klyx: division by zero");return real130(decimal(a)/decimal(b));}I x=integer(a),y=integer(b);if(!y||(y==-1&&x==INT64_MIN))die("Klyx: invalid integer division");return num(x/y);}
FN(modulo){I x=integer(a),y=integer(b);if(!y||(y==-1&&x==INT64_MIN))die("Klyx: invalid remainder");return num(x%y);}
FN(checkValue){if(!a->n)die("Klyx: assertion failed");return a;}
FN(asInt){if(a->kind==7){if(a->real< -0x1p63||a->real>=0x1p63)die("Klyx: integer overflow");return num((I)a->real);}char*end=0;I v=strtoll(a->text,&end,10);if(!*a->text||*end)die("Klyx: invalid integer");return num(v);}
FN(heapBytes){return num(ctx()->bytes);}
FN(noValue){V v=string("null");v->kind=6;v->n=0;return v;}

// Lower .length separately so an object field named length stays accessible.
FN(memberLength){
 if(a->kind==4||!a->kind)return f_len(a,0,0);
 if(a->kind==5)return f_loadItem(a,string("length"),0);
 die("length expects text, a list or an object");return 0;
}
FN(listClear){
 if(a->kind!=4||a->frozen)die("clear expects a writable list");
 while(a->n)a->items[--a->n]=0;
 return f_noValue(0,0,0);
}
FN(listRemove){
 if(a->kind!=4||a->frozen)die("remove expects a writable list");
 for(I i=0;i<a->n;i++){
  V v=a->items[i];
  int same=v==b;
  if(!same&&numeric(v)&&numeric(b)&&(v->kind==7||b->kind==7))same=decimal(v)==decimal(b);
  else if(!same&&v->kind==b->kind&&(v->kind<3||v->kind==6))same=!strcmp(v->text,b->text);
  if(!same)continue;
  for(I j=i+1;j<a->n;j++)a->items[j-1]=a->items[j];
  a->items[--a->n]=0;return flag(1);
 }
 return flag(0);
}
// The worker owns its heap exclusively. No callbacks, allocations or sweeps
// during the traversal. Use the intrusive GC links to avoid recursive DFS.
FN(deepFreeze){
 if(a->kind!=4&&a->kind!=5)die("deepFreeze expects a list or map");
 V pending=a,seen=0;
 a->gray=0;a->mark=2;
 while(pending){
  V v=pending;pending=v->gray;v->gray=seen;seen=v;
  for(I i=0;i<v->n;i++){
   V item=v->items[i];
   if(item->kind==4||item->kind==5){
    if(item->mark==2)continue;
    item->mark=2;item->gray=pending;pending=item;
   }else if(item->kind==3)die("deepFreeze cannot freeze runtime handles");
  }
 }
 while(seen){V v=seen;seen=v->gray;v->gray=0;v->mark=0;v->frozen=1;}
 return a;
}
