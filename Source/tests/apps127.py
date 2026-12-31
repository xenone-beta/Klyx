from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
from pathlib import Path
import subprocess,threading,tempfile,time,os
gate=threading.Event()
class Handler(BaseHTTPRequestHandler):
 def do_GET(self):
  if self.path=='/slow':gate.wait(4)
  self.send_response(404 if self.path=='/missing' else 200)
  self.end_headers()
  self.wfile.write("Мир".encode())
 def do_POST(self):
  gate.set()
  self.send_response(201)
  self.end_headers()
  self.wfile.write(self.rfile.read(int(self.headers['Content-length'])))
os.environ['NO_PROXY']='127.0.0.1'
server=ThreadingHTTPServer(('127.0.0.1',0),Handler)
threading.Thread(target=server.serve_forever,daemon=True).start()
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 def run(name,src,stdin=''):
  f=p/(name+'.kx')
  f.write_text(src)
  for suffix in ('','.exe'):
   subprocess.run(['out/klyx','aot',str(f),'--app','-o',str(p/(name+suffix))],check=True)
  return subprocess.check_output([p/name],text=True,input=stdin,timeout=10)
 assert run('strings',Path('tests/text127.kx').read_text(),'Мир\n')=='Name: Привет, Мир!\n12 21 Привет\ntrue 8\nABC def яяя\nrow 9999\n'
 source='''
 let host="http://127.0.0.1:PORT"
 let one=httpGetAsync(host+"/slow")
 let two=httpPostAsync(host+"/echo","value=42")
 let timer=delay(20)
 print(await two,status(two))
 print(await one,status(one))
 print(await timer,ready(timer))
 let miss=httpGetAsync(host+"/missing")
 print(status(miss),await miss)
 print(httpGet(host+"/ok"))
 '''.replace('PORT',str(server.server_port))
 result=run('network',source)
 print(result)
 assert result=="value=42 201\nМир 200\ntrue true\n404 Мир\nМир\n"
server.shutdown()
