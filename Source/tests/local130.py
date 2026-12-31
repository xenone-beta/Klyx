from pathlib import Path
from http.client import HTTPConnection
import subprocess,tempfile,socket,threading
with tempfile.TemporaryDirectory() as d:
 def compile(name,src):
  p=Path(d)/name
  f=p.with_suffix('.kx');f.write_text(src)
  for suffix in ('','.exe'):
   subprocess.run(['out/klyx','build','--native',f,'-o',str(p)+suffix],check=True)
  return p
 def echo(sock,tcp):
  if tcp:
   with sock.accept()[0] as c:c.sendall(c.recv(512))
  else:
   data,addr=sock.recvfrom(512);sock.sendto(data,addr)
 for typ in ('tcp','udp'):
  tcp=typ=='tcp'
  with socket.socket(socket.AF_INET,socket.SOCK_STREAM if tcp else socket.SOCK_DGRAM) as sock:
   sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
   if tcp:sock.listen()
   t=threading.Thread(target=echo,args=(sock,tcp),daemon=True);t.start()
   path=compile(typ,f'print({typ}Local({port},"Klyx"))')
   assert subprocess.check_output([path],timeout=6)==b'Klyx\n'
   t.join(1)
 with socket.socket() as sock:
  sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
 src=Path('tests/server130.kx').read_text().replace('8787,handle,0',str(port)+',handle,4')
 server=subprocess.Popen([compile('server',src)],stdout=subprocess.PIPE)
 try:
  assert server.stdout.readline().strip()==f'http://127.0.0.1:{port}'.encode()
  for path,code,body in [('/',200,b'Klyx 1.4.0'),('/status',200,b'{"ok":true,"version":"1.4.0"}'),('/bad',404,b'Not found'),('/wrong',400,b'Bad request')]:
   h=HTTPConnection('127.0.0.1',port,timeout=3)
   h.request('GET',path,headers=({'Host':'invalid'} if path=='/wrong' else {}))
   response=h.getresponse();result=response.read()
   assert (response.status,result)==(code,body),(response.status,result)
   h.close()
  assert server.wait(timeout=3)==0
 finally:
  if server.poll() is None:server.kill()
print('PASS local HTTP/TCP/UDP')
