// Mono PCM effects mixed into a stereo 48 kHz stream on the frame thread.
typedef struct {short *samples;int count,rate;} Clip;
typedef struct {Clip*c;double offset,left,right,speed;} Voice;
static Clip clips4[129];static Voice voices[32];static int nclips;static size_t samples4;
static double master=.75;
static V soundAPI(S k,V*a,int n){
 if(F("stop")){memset(voices,0,sizeof voices);return nil;}
 NEED(1);
 if(F("volume")){master=bound(dec(*a),0,1);return nil;}
 if(F("pcm")||F("wav")){
  Object*b=bufferOf(*a);unsigned char*p=b->data;size_t bytesN=b->size;int rate=n>1?checked(a[1],8000,96000):48000;
  if(F("wav")){
   if(bytesN<44||memcmp(p,"RIFF",4)||memcmp(p+8,"WAVE",4)||memcmp(p+12,"fmt ",4)||p[20]!=1||p[21]||p[22]!=1||p[23]||p[34]!=16||p[35])fail("Expected mono PCM16 WAV");
   memcpy(&rate,p+24,4);size_t i=12;
   for(;;){
    if(i+8>bytesN)fail("WAV data");unsigned z;memcpy(&z,p+i+4,4);
    if(z>bytesN-i-8)fail("WAV size");
    if(!memcmp(p+i,"data",4)){p+=i+8;bytesN=z;break;}i+=8+(size_t)z+(z&1);
   }
  }
  if(nclips>=128||bytesN%2||!bytesN||bytesN>33554432-samples4||rate<8000||rate>96000)fail("Sample format or capacity");
  short*data=malloc(bytesN);if(!data)fail("PCM allocation");memcpy(data,p,bytesN);samples4+=bytesN;
  clips4[++nclips]=(Clip){data,bytesN/2,rate};return integer(nclips);
 }
 if(F("emit")||F("at")){
  Clip*c=clips4+checked(*a,1,nclips);double gain=n>1&&!F("at")?bound(dec(a[1]),0,1):1,pan=n>2?bound(dec(a[2]),-1,1):0;
  if(F("at")){
   NEED(4);double x=dec(a[2])-prop(a[1],"x"),y=dec(a[3])-prop(a[1],"y"),angle=prop(a[1],"angle"),dist=sqrt(x*x+y*y);
   pan=dist?bound((y*cos(angle)-x*sin(angle))/dist,-1,1):0;gain=(n>4?bound(dec(a[4]),0,1):1)/(1+.15*dist*dist);
  }
  for(int i=0;i<32;i++)if(!voices[i].c){
   voices[i]=(Voice){c,0,gain*sqrt((1-pan)*.5),gain*sqrt((1+pan)*.5),c->rate/48000.0};return boolean(1);
  }return boolean(0);
 }
 fail(cat("audio.",k));return nil;
}
static void mixAudio(short*out,int frames){
 for(int j=0;j<frames;j++){
  double l=0,r=0;
  for(int i=0;i<32;i++){Voice*v=voices+i;if(!v->c)continue;
   int k=v->offset;double s=v->c->samples[k];if(k+1<v->c->count)s+=(v->c->samples[k+1]-s)*(v->offset-k);
   l+=s*v->left;r+=s*v->right;
   v->offset+=v->speed;if(v->offset>=v->c->count)v->c=0;
  }
  out[2*j]=bound(l*master,-32768,32767);out[2*j+1]=bound(r*master,-32768,32767);
 }
}
