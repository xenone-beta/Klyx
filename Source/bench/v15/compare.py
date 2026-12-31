"""Python 3. Run with two paths to Klyx 1.4 and 1.5 compilers."""
import sys,statistics,time,subprocess,pathlib,random
rng=random.Random(15)
for test in ['sum','unique','jobs','loop']:
 path=pathlib.Path(__file__).with_name(test+'.kx')
 measurements=[[],[]]
 expected=None
 for i in range(10):
  order=[0,1]
  rng.shuffle(order)
  for slot in order:
   start=time.perf_counter()
   value=subprocess.check_output([sys.argv[1+slot],'run',str(path),'--release'],timeout=60)
   dt=1000*(time.perf_counter()-start)
   if expected is not None and expected!=value: raise RuntimeError('checksum mismatch')
   expected=value
   if i:measurements[slot].append(dt)
 old,new=map(statistics.median,measurements)
 print(f'{test}: {old:.2f} ms / {new:.2f} ms / {old/new:.2f}x, {value.decode().strip()}',flush=True)
