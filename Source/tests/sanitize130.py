# Run the generated ELF code in an instrumented native runtime.
import subprocess as sp,tempfile,pathlib as pl,os
P=pl.Path
with tempfile.TemporaryDirectory() as d:
 p=P(d)
 sp.run(['gcc','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-maccumulate-outgoing-args','-no-pie','runtime/app.c','-l:libcurl.so.4','-lm','-o',p/'template'],check=True)
 data=(p/'template').read_bytes()
 offset=data.index(b'KLYX127NATIVE')-3
 start=int(P('src/templates127.h').read_text().split('#define start_linux ')[1].split()[0])
 for name in ['release130','workers130','strict130','heap130','text127','load130','lists130','report126','types14','money130','contracts140','features140','collections150','freezeGraph150','syntax140','monitor140']:
  obj=p/name
  sp.run(['out/klyx','build','--native','tests/'+name+'.kx','-o',obj],check=True)
  orig=obj.read_bytes()
  obj.write_bytes(data[:offset]+orig[start:start+262144]+data[offset+262144:])
  sp.run([obj],input=b'example\n',timeout=15,check=True,env={**os.environ,'ASAN_OPTIONS':os.getenv('ASAN_OPTIONS','detect_leaks=1'),'UBSAN_OPTIONS':'halt_on_error=1'})
