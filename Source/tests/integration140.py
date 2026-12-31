from pathlib import Path
from http.client import HTTPConnection
from http.server import BaseHTTPRequestHandler,HTTPServer
import tempfile,subprocess as sp,threading,socket,os,json,sqlite3,urllib.parse,base64,hashlib
with tempfile.TemporaryDirectory() as d:
 root=Path(d)
 def build(name,src):
  path=root/name
  path.with_suffix('.kx').write_text(src)
  for ext in ['', '.exe']:
   sp.run(['out/klyx','build','--release','--native',str(path)+'.kx','-o',str(path)+ext],check=True)
  return path
 (root/'chat140.html').write_bytes(Path('tests/chat140.html').read_bytes())
 with socket.socket() as s:
  s.bind(('127.0.0.1',0));port=s.getsockname()[1]
 host=f'127.0.0.1:{port}'
 chat=build('chat',Path('tests/chat140.kx').read_text().replace('8790,handle,0',f'{port},handle,5'))
 server=sp.Popen([chat],cwd=d,stdout=sp.PIPE)
 try:
  assert server.stdout.readline().strip()==('http://'+host).encode()
  def fetch(route,body=None):
   h=HTTPConnection(host,timeout=4)
   h.request('GET' if body is None else 'POST',route,body,{'Origin':'http://'+host})
   response=h.getresponse();data=response.read();h.close()
   return response.status,data
  assert fetch('/')[1]==Path('tests/chat140.html').read_bytes()
  assert fetch('/none')[0]==404
  assert json.loads(fetch('/send',"x'y".encode())[1])['ok']
  with socket.create_connection(('127.0.0.1',port),timeout=4) as s:
   key=base64.b64encode(os.urandom(16))
   s.sendall((f'GET /send HTTP/1.1\r\nHost: {host}\r\nOrigin: http://{host}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: ').encode()+key+b'\r\n\r\n')
   f=s.makefile('rb')
   assert b'101 Switching' in f.readline()
   assert base64.b64encode(hashlib.sha1(key+b'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest()) in b''.join(iter(f.readline,b'\r\n'))
   mask=os.urandom(4);message='Привет!';data=message.encode()
   s.sendall(bytes([129,128+len(data)])+mask+bytes(x^mask[i%4] for i,x in enumerate(data)))
   op,n=f.read(2);assert op==129 and json.loads(f.read(n))['ok']
   f.close()
  assert [v['body'] for v in json.loads(fetch('/messages')[1])]==["x'y",message]
  assert server.wait(4)==0
 finally:
  if server.poll() is None:server.kill()
 replies=[]
 class Handler(BaseHTTPRequestHandler):
  def respond(self,body):
   self.send_response(200);self.end_headers();self.wfile.write(json.dumps(body).encode())
  def do_GET(self):
   self.respond({'result':[{'update_id':17,'message':{'chat':{'id':21},'text':'/start'}},{'update_id':18}]})
  def do_POST(self):
   replies.append(urllib.parse.parse_qs(self.rfile.read(int(self.headers['Content-Length'])).decode()))
   self.respond({'ok':True})
 with HTTPServer(('127.0.0.1',0),Handler) as api:
  threading.Thread(target=api.serve_forever,daemon=True).start()
  bot=build('bot',Path('tests/bot140.kx').read_text().replace('https://api.telegram.org',f'http://127.0.0.1:{api.server_port}').replace('while true','while offset<19'))
  sp.run([bot],cwd=d,timeout=10,check=True,env=dict(os.environ,KLYX_BOT_TOKEN='demo',NO_PROXY='127.0.0.1'))
  api.shutdown()
  assert replies==[{'chat_id':['21'],'text':['Привет! Я бот на Klyx.']}],replies
  with sqlite3.connect(root/'KlyxBot.sqlite') as db:assert db.execute('select count(*) from events').fetchone()==(2,)
print('HTTP + WebSocket + SQLite + simulated Telegram OK')
