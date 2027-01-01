from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
import subprocess,threading,tempfile,pathlib
class Handler(BaseHTTPRequestHandler):
 def do_GET(self):
  data={'/binary':b'a\x00b','/empty':b''}.get(self.path,b'hello')
  self.send_response(404 if self.path=='/404' else 200)
  self.send_header('Content-Length',str(len(data)))
  self.end_headers()
  self.wfile.write(data)
with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server,tempfile.TemporaryDirectory() as work:
 threading.Thread(target=server.serve_forever,daemon=True).start()
 src=pathlib.Path(work)/'client.kx'
 src.write_text('let url="http://127.0.0.1:'+str(server.server_port)+'"\n'+'''
assert(http.get(url+"/")=="hello")
assert(http.get(url+"/empty")=="")
assert((http.get(url+"/404") or "error")=="error")
assert((http.get(url+"/binary") or "binary")=="binary")
assert(http.download(url+"/binary","bytes.dat")==3)
var events=0
var loaded=0
http.getAsync(url+"/",fn(r){assert(r.ok && r.body=="hello" && r.bytes==5) events+=1},fn(n){loaded=n})
http.getAsync(url+"/404",fn(r){assert(!r.ok && r.status==404) events+=1})
http.getAsync(url+"/empty",fn(r){assert(r.ok && r.bytes==0 && r.body=="") events+=1})
http.getAsync(url+"/binary",fn(r){assert(!r.ok && r.body==null) events+=1})
after 10ms {print("timer")}
fn check(){if events==4 && loaded==5 { print("received") }}
every 10ms { if events==4 { check() exit(0) } }
''')
 out=subprocess.check_output([pathlib.Path('out/klyx').resolve(),'run','--vm',src],cwd=work,timeout=12)
 assert b'received' in out,out
 assert (pathlib.Path(work)/'bytes.dat').read_bytes()==b'a\x00b'
 server.shutdown()
