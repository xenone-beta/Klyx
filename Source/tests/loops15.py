from pathlib import Path
import subprocess,random,tempfile
rng=random.Random(15)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.kx'
 lines=[]
 for i in range(80):
  a=rng.randint(-5000,5000)
  b=rng.randint(2,500000)
  op=rng.choice(['+','-'])
  lines.append(f'var s{i}=7 for j in -200..801 {{s{i}=(s{i}*{a if a>=0 else -a}{op}j)%{b}}} print(s{i})')
 p.write_text('\n'.join(lines))
 a=subprocess.check_output(['out/klyx','run',str(p),'--release'])
 b=subprocess.check_output(['out/klyx','run',str(p),'--no-jit'])
 assert a==b
 print('JIT 80 loops OK')
