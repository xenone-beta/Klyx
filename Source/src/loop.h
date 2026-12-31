static int keycode(S s){
 if(*s&&!s[1])return *s>='a'&&*s<='z'?*s-32:(unsigned char)*s;
 static S labels[]={"left","up","right","down","space","shift","escape","enter","mouse1","mouse2"};
 static int ids[]={37,38,39,40,32,16,27,13,1,2};
 for(int i=0;i<10;i++)if(eq(s,labels[i]))return ids[i];
 fail(cat("Unknown key ",s));return 0;
}
static V gameAPI(S module,S k,V*a,int n,V self){
 if(eq(module,"graphics"))return graphicsAPI(k,a,n);
 if(eq(module,"math"))return mathAPI(k,a,n);
 if(eq(module,"physics"))return physicsAPI(k,a,n);
 if(eq(module,"memory")||eq(module,"binary"))return bufferAPI(k,a,n,self);
 if(eq(module,"audio"))return soundAPI(k,a,n);
 if(eq(module,"input")){
  if(F("mouseX"))return integer(gm.dx);if(F("mouseY"))return integer(gm.dy);
  if(F("cursorX"))return integer(gm.mx);if(F("cursorY"))return integer(gm.my);
  NEED(1);if(F("capture")){gm.grab=truth(*a);return nil;}
  int i=keycode(str(*a));if(F("down"))return boolean(gm.keys[i]);
  if(F("pressed"))return boolean(gm.keys[i]&&!gm.prev[i]);if(F("released"))return boolean(!gm.keys[i]&&gm.prev[i]);
  fail(cat("input.",k));
 }
 if(F("Player")){
  NEED(2);V p=point(dec(a[0]),dec(a[1]));p.o->cls=-4;put(p,"angle",real(n>2?dec(a[2]):0));
  put(p,"eye",real(.52));put(p,"pitch",real(0));put(p,"radius",real(.19));return p;
 }
 if(eq(module,"player")){
  NEED(1);double x=dec(*a),angle=prop(self,"angle");
  if(F("rotate"))put(self,"angle",real(fmod(angle+x,2*PI4)));
  else if(F("move")){NEED(2);slide(self,x,dec(a[1]));}
  else if(F("forward"))slide(self,x*cos(angle),x*sin(angle));
  else if(F("strafe"))slide(self,-x*sin(angle),x*cos(angle));
  else fail(cat("Player.",k));return self;
 }
 if(F("Game")||F("create")){
  NEED(3);if(gm.game.t)fail("One game per process");int w=checked(a[1],32,3840),h=checked(a[2],32,2160);
  gm.zoom=n>3?checked(a[3],1,8):1;gm.outputHeight=n>4?checked(a[4],h,8192):h*gm.zoom;gm.screen=(Canvas){w,h,calloc(w*h,4)};scene.depth=calloc(w*h,sizeof(float));
  if(!gm.screen.p||!scene.depth)fail("Game allocation");dst=&gm.screen;
  gm.title=dupstr(str(*a));untrack(gm.title);gm.cap=120;gm.backend="headless";gm.game=object(OBJ);gm.game.o->cls=-3;return gm.game;
 }
 if(F("nativeCalls"))return integer(nativeCalls);
 if(F("fps"))return integer(gm.fps);if(F("frame"))return integer(gm.frame);
 if(F("time"))return real(gm.elapsed);if(F("delta"))return real(gm.dt);if(F("backend"))return text(gm.backend);
 if(F("quit")){gm.running=0;return nil;}
 if(!gm.game.t)fail("Create Game first");
 if(F("run")){if(gm.running||gm.queued)fail("Game already scheduled");gm.queued=1;return nil;}
 NEED(1);if(F("limit")){gm.cap=checked(*a,0,1000);return self;}
 if(a->t!=FN)fail("Callback required");
 if(F("onUpdate"))gm.update=*a;else if(F("onDraw"))gm.draw=*a;else fail(cat("game.",k));return self;
}
static void runGame(void){
 gm.queued=0;gm.running=1;gm.fps=0;gm.active=1;
 S mode=env("KLYX_HEADLESS"),output=gm.capturePath?gm.capturePath:env("KLYX_FRAME_BMP");
 int count=gm.frames?gm.frames:bound(strtoll(env("KLYX_FRAMES"),0,10),0,10000000);
 gm.headless=gm.headless||eq(mode,"1");if(gm.headless&&!count)count=1;
 if(!gm.headless)open4();
 double start=seconds4(),previous=start,period=start;int measured=0;
 while(gm.running&&(!count||gm.frame<count)){
  double begin=seconds4();gm.dt=gm.headless?1.0/60:gm.frame?bound(begin-previous,0,.1):1.0/60;previous=begin;
  memcpy(gm.prev,gm.keys,256);memset(gm.keys,0,256);gm.dx=gm.dy=0;
  if(!gm.headless)process4();
  if(!gm.running||gm.keys[27])break;
  if(!gm.active&&!count){pausems(25);continue;}
  gm.elapsed+=gm.dt;V dt=real(gm.dt);dst=&gm.screen;scene.drawn=0;
  if(gm.update.t)call(gm.update,&dt,1,0,nil);
  if(gm.draw.t)call(gm.draw,0,0,0,nil);
  if(!gm.headless){pumpAudio();present4();}
  else{short samples[1600];mixAudio(samples,800);}
  gm.frame++;measured++;tick();
  if(allocated>=512000){markval(gm.game);mark(output);collect();}
  double now=seconds4();
  if(!gm.headless&&now-period>=.5){gm.fps=measured/(now-period)+.5;period=now;measured=0;}
  if(gm.cap&&!gm.headless){double left=1.0/gm.cap-(now-begin);if(left>.001)pausems(left*1000);while(seconds4()-begin<1.0/gm.cap)pausems(0);}
 }
 double seconds=seconds4()-start;
 if(*output)screenshot(output);if(!gm.headless)close4();
 gm.running=0;
 if(count)printf("Klyx %s | %d frames | %.3f s | %.1f fps\n",gm.backend,gm.frame,seconds,gm.frame/(seconds+.000000001));
}
