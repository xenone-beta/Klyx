// r10 = address, r8d = byte count. No Klyx runtime in the output.
static int target125,imports125[4096],numImports125;
static void import125(Machine*m,int slot){
 if(numImports125>=4096)fail("native: console call limit");
 M("\xff\x15");imports125[numImports125++]=hole64(m)*4+slot;
}
static void write125(Machine*m){
 if(target125==1){
 M("\x4c\x89\xd6\x44\x89\xc2\xbf\x01\0\0\0\xb8\x01\0\0\0\x0f\x05");
 }else{
 // Align stack, reserve shadow space, save buffer and length.
 M("\x48\x89\xe0\x48\x83\xe4\xf0\x48\x83\xec\x50\x48\x89\x44\x24\x48");
 M("\x4c\x89\x54\x24\x38\x4c\x89\x44\x24\x40");
 M("\xb9\xe9\xfd\0\0");import125(m,2);
 M("\xb9\xf5\xff\xff\xff");import125(m,0);
 M("\x48\x89\xc1\x48\x8b\x54\x24\x38\x4c\x8b\x44\x24\x40\x4c\x8d\x4c\x24\x30\x48\xc7\x44\x24\x20\0\0\0\0");
 import125(m,1);M("\x48\x8b\x64\x24\x48");
 }
}
static void literal125(Machine*m,S text){
 int n=strlen(text);if(!n)return;
 M("\x4c\x8d\x15");word64(m,5);M("\xe9");word64(m,n);
 emitBytes(m->g,text,n);M("\x41\xb8");word64(m,n);write125(m);
}
static void decimal125(Machine*m){
 // Unsigned magnitude also handles INT64_MIN.
 M("\x48\x83\xec\x20\x4c\x8d\x54\x24\x20\x45\x31\xc0\x49\x89\xc3\x48\x85\xc0\x79\x03\x48\xf7\xd8\xb9\x0a\0\0\0");
 int start=POS;
 M("\x31\xd2\x48\xf7\xf1\x80\xc2\x30\x49\xff\xca\x41\x88\x12\x41\xff\xc0\x48\x85\xc0\x0f\x85");
 int back=hole64(m);fix64(m,back,start);
 M("\x4d\x85\xdb\x79\x0a\x49\xff\xca\x41\xc6\x02\x2d\x41\xff\xc0");
 write125(m);M("\x48\x83\xc4\x20");
}
