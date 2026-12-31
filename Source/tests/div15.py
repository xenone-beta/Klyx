import subprocess,tempfile,pathlib,random
rng=random.Random(150)
with tempfile.TemporaryDirectory() as d:
 path=pathlib.Path(d)/'compare.kx'
 for batch in range(6):
  ds=[1,2,3,7,11,97,251,1000003,2**62+1,2**63-1]+[rng.randrange(1,2**63) for _ in range(20)]
  lines=[]
  for j,y in enumerate(ds):
   lines.extend([f'fn m{j}(i) => i%{y}',f'fn q{j}(i) => i/{y}'])
   for x in [-2**63,-y,-y+1,-1,0,1,y-1,y,2**63-2,rng.randrange(-2**63,2**63-1)]:
    if x==2**63-1:continue
    q=(abs(x)//y)*(-1 if x<0 else 1)
    lines.append(f'assert(sumRange(m{j},{x},{x+1})=={x-q*y})')
    lines.append(f'assert(sumRange(q{j},{x},{x+1})=={q})')
  path.write_text(chr(10).join(lines))
  subprocess.run(['out/klyx','run',str(path)],check=True)
 print('Signed division and modulo OK')
