// Accept only audited exact source bytes from the first catalog.
#ifndef KWIN
static size_t receive16(char*p,size_t size,size_t n,void*ctx){
 Buffer*b=ctx;if(!size||n>65536/size||b->n+size*n>65536)return 0;
 bytes(b,p,size*n);return size*n;
}
static S fetchHttps16(S url){
 void*h=dlopen("libcurl.so.4",RTLD_NOW|RTLD_LOCAL);
 if(!h)fail("KPM HTTPS needs libcurl.so.4 or KLYX_MIRROR");
 void*(*init)(void)=dlsym(h,"curl_easy_init");
 int(*opt)(void*,int,...)=dlsym(h,"curl_easy_setopt");
 int(*perform)(void*)=dlsym(h,"curl_easy_perform");
 void(*cleanup)(void*)=dlsym(h,"curl_easy_cleanup");
 if(!init||!opt||!perform||!cleanup)fail("libcurl API unavailable");
 void*c=init();Buffer b={0};
 if(!c)fail("curl init");
 int bad=opt(c,10002,url)||opt(c,20011,receive16)||opt(c,10001,&b)||opt(c,45,1L)||opt(c,13,20L)||perform(c);
 cleanup(c);dlclose(h);
 if(bad||!b.n||strlen(b.p)!=b.n)fail("KPM download failed, set KLYX_MIRROR to Registry for offline use");
 return b.p;
}
#endif
static void fetch16(S req){
 S name=dupstr(req),version=strchr(name,'@'),expected=0;
 if(!version||!eq(version,"@1.0.0"))fail("Expected name@1.0.0");
 *version=0;
 if(eq(name,"kstats"))expected="fn distanceSquared(x:int,y:int)->int { return x*x+y*y }\n";
 if(eq(name,"units"))expected="fn secondsToMs(s:int)->int { return s*1000 }\n";
 if(eq(name,"prices"))expected="fn discounted(cents:int,percent:int)->int { return cents-cents*percent/100 }\n";
 if(!expected)fail("Available packages: kstats, units, prices");
 S mirror=env("KLYX_MIRROR"),rel=cat(name,"/1.0.0.kxl"),data;
 size_t length=0;
 if(*mirror)data=readf(join(mirror,rel),&length);
 else{
 S url=cat("https://klyx-kpm-xn16.vercel.app/",rel);
#ifdef KWIN
 data=download(url,0).s;
#else
 data=fetchHttps16(url);
#endif
 length=strlen(data);
 }
 if(!data||length!=strlen(expected)||!eq(data,expected))fail("KPM: missing or changed package");
 S dir=join(registryRoot(),name);md(dir);S dst=join(dir,"1.0.0.kxl");
 if(!make(dst,data,length)){
 size_t n=0;S previous=readf(dst,&n);if(!previous||n!=length||!eq(previous,data))fail("KPM cache conflict");
 }
 managePkg("add",req);
}
