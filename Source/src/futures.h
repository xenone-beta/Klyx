static int isReady14(V v){
 if(v.t!=OBJ||v.o->cls!=-6)fail("expected task");
 if(v.o->size>=2)return 1;
 if(v.o->v[0].t==INT)return ms()>=v.o->v[0].i;
 Future*f=lookupFuture(v.o);
 return f&&__atomic_load_n(&f->done,__ATOMIC_ACQUIRE);
}
static int workerPending16(Object*o){
 Future*f=lookupFuture(o);
 return f&&!__atomic_load_n(&f->done,__ATOMIC_ACQUIRE);
}
// Dispatch at most one ready continuation or observer per turn. Remove
// observers before invocation because their callbacks can await recursively.
static int pump16(Object*skip){
 if(calls>80)return 0;
 for(int i=0;i<pendingCount;i++){
 V t=pending[i];Object*o=t.o;
 if(o==skip||o->size||o->n!=4||!isReady14(o->v[3]))continue;
 awaitTask(t);return 1;
 }
 // FIFO prevents a callback which registers itself from starving older observers.
 for(int i=0;i<watching15;i++){
 V t=watch15[i],cb=callbacks15[i];if(t.o==skip||!isReady14(t))continue;
 watching15--;
 for(int j=i;j<watching15;j++){watch15[j]=watch15[j+1];callbacks15[j]=callbacks15[j+1];}
 call(cb,&t,1,0,nil);return 1;
 }
 return 0;
}
static V waitAny14(V tasks,I limit){
 if(tasks.t!=LIST||!tasks.o->n)fail("awaitAny expects nonempty task list");
 I start=ms();int count=tasks.o->n;
 for(;;){
 if(tasks.o->n!=count)fail("awaitAny list mutated");
 int deferred=-1;
 for(int i=0;i<count;i++){
 V v=tasks.o->v[i];
 if(isReady14(v))return integer(i);
 if(!v.o->size&&v.o->v[0].t==FN&&(v.o->n!=4||isReady14(v.o->v[3]))&&!lookupFuture(v.o))deferred=i;
 if(v.o->size==1)fail("Task cycle");
 }
 if(limit>=0&&ms()-start>=limit)return integer(-1);
 if(pump16(0))continue;
 if(deferred>=0){
 if(limit>=0)fail("Timed wait requires timers or worker tasks");
 awaitTask(tasks.o->v[deferred]);return integer(deferred);
 }
 pausems(1);
 }
}
static V delay14(I interval){
 if(interval<0||interval>86400000)fail("delay expects 0..86400000 ms");
 V t=object(OBJ);t.o->cls=-6;
 put(t,"deadline",integer(ms()+interval));put(t,"arguments",nil);put(t,"result",nil);
 queueTask(t);return t;
}
static V cancel14(V task){
 if(task.t!=OBJ||task.o->cls!=-6)fail("cancelTask expects task");
 Object*o=task.o;
 if(o->size||lookupFuture(o))return boolean(0);
 o->size=3;o->v[2]=text("Task cancelled");return boolean(1);
}
