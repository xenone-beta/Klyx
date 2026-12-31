// Stable bottom-up mergesort. Do not change the caller's collection.
static V sorted(V source){
 if(source.t!=LIST)fail("Ожидается массив");
 V result=object(LIST);Object*o=result.o;int n=source.o->n;
 if(!n)return result;
 o->n=o->cap=n;o->v=alloc(n*sizeof(V));memcpy(o->v,source.o->v,n*sizeof(V));
 V*temp=alloc(n*sizeof(V));
 for(int step=1;step<n;step*=2){
  for(int lo=0;lo<n;lo+=step*2){
   int mid=lo+step<n?lo+step:n,hi=mid+step<n?mid+step:n,i=lo,j=mid;
   for(int p=lo;p<hi;p++){
    if(i==mid||(j<hi&&truth(mathop(">",o->v[i],o->v[j]))))temp[p]=o->v[j++];
    else temp[p]=o->v[i++];
   }
  }
  V*swap=o->v;o->v=temp;temp=swap;
 }
 free(temp);return result;
}
