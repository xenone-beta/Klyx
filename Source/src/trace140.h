static int debugging140,profiling140;
static void emitTrace140(Machine*m,Inst t){
 if((!debugging140&&!profiling140)||t.op==BLOCK||t.op==FUNC||t.op==CLASS)return;
 int flags=profiling140?4:nstops?2:0;
 for(int i=0;i<nstops;i++)if(stops[i]==t.line)flags|=1;
 E("\x48\x8d\x05");word64(m,5);E("\xe9");int pos=hole64(m);
 S label=cat(current130&&code[current130].key?sym[code[current130].key]:"<entry>",cat(" ",sym[t.file]));
 emitBytes(m->g,label,strlen(label)+1);
 if(debugging140)for(int i=0;i<app.count;i++){S s=app.keys[i]?sym[app.keys[i]]:"-";emitBytes(m->g,s,strlen(s)+1);}
 emitBytes(m->g,"",1);fix64(m,pos,HERE);push127(m);
 imm64(m,t.line);push127(m);imm64(m,flags);push127(m);call127(m,api_tracePoint);
}
