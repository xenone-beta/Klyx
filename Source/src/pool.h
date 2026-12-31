// Only the VM thread submits jobs. Completion is acquired before reuse.
#ifdef KWIN
extern int QueueUserWorkItem(unsigned(*)(H),H,unsigned),SetEvent(H);
extern H CreateEventW(H,int,int,W*);
static unsigned poolEntry(H data){
 Future*f=data;H event=f->thread;
 computeRange(f);SetEvent(event);return 0;
}
static int submit15(Future*f){
 f->thread=CreateEventW(0,0,0,0);
 if(!f->thread)return 0;
 if(QueueUserWorkItem(poolEntry,f,0))return 1;
 CloseHandle(f->thread);return 0;
}
static void wait15(Future*f){if(WaitForSingleObject(f->thread,~0u)!=0)exit(92);CloseHandle(f->thread);}
#else
static pthread_mutex_t poolLock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t workAvailable=PTHREAD_COND_INITIALIZER,finished=PTHREAD_COND_INITIALIZER;
static Future*queue15[64];static int head15,count15,threads15,busy15;
static void*poolEntry(void*unused){
 pthread_mutex_lock(&poolLock);
 for(;;){
  while(!count15)pthread_cond_wait(&workAvailable,&poolLock);
  Future*f=queue15[head15];head15=(head15+1)%64;count15--;busy15++;
  pthread_mutex_unlock(&poolLock);
  computeRange(f);
  pthread_mutex_lock(&poolLock);busy15--;pthread_cond_broadcast(&finished);
 }
 return 0;
}
static int submit15(Future*f){
 pthread_mutex_lock(&poolLock);
 if(threads15<8&&count15+busy15>=threads15){
  pthread_t thread;if(!pthread_create(&thread,0,poolEntry,0)){pthread_detach(thread);threads15++;}
 }
 if(!threads15||count15>=64){pthread_mutex_unlock(&poolLock);return 0;}
 queue15[(head15+count15)%64]=f;count15++;
 pthread_cond_signal(&workAvailable);pthread_mutex_unlock(&poolLock);return 1;
}
static void wait15(Future*f){
 pthread_mutex_lock(&poolLock);
 while(!__atomic_load_n(&f->done,__ATOMIC_ACQUIRE))pthread_cond_wait(&finished,&poolLock);
 pthread_mutex_unlock(&poolLock);
}
#endif
