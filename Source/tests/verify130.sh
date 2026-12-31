#!/bin/bash
set -eu
root=$(pwd)
kx=$root/out/klyx
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for mode in "" "--self"; do
 "$kx" run tests/work.kx --typed $mode
 for s in 'let a:int = false' 'strict fn f(a:int)->str => a' 'fn f<T,U>(a:T,b:U,c:T)->U => b print(f(2,"str",false))' 'fn f<T,T>(x:T)->T => x' 'var a=42 a="bad"';do
 echo "$s" >"$d/bad.kx"
 if "$kx" check "$d/bad.kx" $mode --typed;then exit 1;fi
 done
done
"$kx" aot tests/aot.kx -o "$d/test"
"$kx" aot tests/aot.kx -o "$d/test.exe"
"$d/test" || test $? = 35
cd "$d"
mkdir repo;export KLYX_REGISTRY=$PWD/repo
echo 'fn twice(v) => v*2' >demo.kxl
"$kx" publish demo.kxl 1.0.0
"$kx" add demo
rm packages/demo.kxl
"$kx" restore
cmp demo.kxl packages/demo.kxl
"$kx" packages
echo 'import demo print(twice(12))' >run.kx
"$kx" run run.kx --self --typed
echo '// changed' >>packages/demo.kxl
if "$kx" restore;then exit 1;fi
cat >jobs.kx <<'KX'
fn score(i)=>i%17
let jobs=[]
for i in 0..8 {jobs.add(spawnSum(score,0,90000000))}
let values=awaitAll(jobs)
for v in values {assert(v==values[0])}
print(values)
KX
"$kx" run jobs.kx --self &
pid=$!
sleep .08
grep Threads /proc/$pid/status || true
wait "$pid"
echo PASS
