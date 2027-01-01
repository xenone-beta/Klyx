"""Check static links, documented native functions and executable guide snippets."""
from pathlib import Path
import tempfile,subprocess,re,html,os,shutil
P=Path
docs=P('docs')
files=list(docs.glob('*.html'))
count=0
for f in files:
 s=f.read_text()
 assert s.count('<h1>')==1,f
 for link in re.findall(r'(?:href|src)="(.*?)"',s):
  if link.startswith(('https://','http://')):continue
  name,_,frag=link.partition('#')
  dest=docs/name if name else f
  assert dest.is_file(),(f,dest)
  if frag:assert 'id="'+frag+'"' in dest.read_text(),(f,link)
  count+=1
print(len(files),'pages',count,'validated references')
api=(docs/'api.html').read_text()
names=re.findall(r'X\((\w+),\d\)',P('Source/runtime/api.def').read_text().split('X(listNew')[0])
for n in names[names.index('str'):]:
 if n in ('write','sweep','asFloat','asInt','checkValue','squareRoot','divide','modulo'):continue
 assert '>'+n+'</a>' in api,n
compiler=P('Source/out/klyx')
if not compiler.exists():compiler=P('klyx')
kx=str(compiler.resolve())
with tempfile.TemporaryDirectory() as d:
 d=P(d)
 shutil.copy('Samples/chat140.html',d)
 (d/'packages').mkdir()
 shutil.copy('Registry/units/1.0.0.kxl',d/'packages/units.kxl')
 (d/'math.kxl').write_text('fn twice(n)=>n*2')
 tested=0
 for f in files:
  for i,snippet in enumerate(re.findall('<code class="kx">(.*?)</code>',f.read_text(),re.S)):
   source=html.unescape(snippet)
   (d/'snippet.kx').write_text(source)
   vm=f.stem in ('vm','vmio','game','events','buffers','parallel','desktop','vmweb') or 'or 42' in source
   if f.stem=='wasm':continue
   r=subprocess.run([kx,'check','--vm' if vm else '--native','snippet.kx'],cwd=d,capture_output=True,timeout=12)
   if r.returncode:raise ValueError((f,i,r.stdout.decode(),r.stderr.decode()))
   tested+=1
 print(tested,'Klyx code blocks checked')
