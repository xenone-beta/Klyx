#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx=out/klyx
"$kx" doctor
"$kx" check tests/window.kx
for t in basic types14 tasks16 memory15 work io14 async15; do
 "$kx" run --vm --no-jit tests/$t.kx
done
"$kx" build --native --target linux-arm64 tests/arm150.kx -o "$d/arm"
"$kx" native tests/arith.kx -o "$d/math.arm64.o"
"$kx" native tests/arith.kx -o "$d/math.arm64.obj"
readelf -h "$d/arm" |grep AArch64
readelf -h "$d/math.arm64.o" |grep AArch64
test "$(od -An -tx1 -N2 "$d/math.arm64.obj"|tr -d ' ')" = 64aa
echo 'print([1,2])' >"$d/bad.kx"
if "$kx" build --native --target linux-arm64 "$d/bad.kx" -o "$d/bad"; then exit 1;fi
test ! -e "$d/bad"
"$kx" build --native --target linux-arm64 tests/loops150.kx -o "$d/loops"
"$kx" run --vm tests/loops150.kx > "$d/reference"
printf '108\n99\n' | diff - "$d/reference"
for bad in 'for i in 0..5 {i+=1}' 'if 1 {let a=3} print(a)' 'for i in 0..3 step 2 {print(i)}';do
 echo "$bad" > "$d/reject.kx"
 if "$kx" build --native --target linux-arm64 "$d/reject.kx" -o "$d/reject";then exit 1;fi
 test ! -e "$d/reject"
done
if [[ $(uname -m) == aarch64 ]];then
 timeout 10 "$d/loops" > "$d/result"
 diff -u "$d/reference" "$d/result"
 "$kx" build --vm --target linux-arm64 tests/tasks16.kx -o "$d/vm"
 "$d/vm" |grep done
 cat >"$d/want" <<'OUT'
Привет, ARM64!
45
3628800
36
-8
-3
0
-9223372036854775808
OUT
 timeout 10 "$d/arm" >"$d/got"
 diff -u "$d/want" "$d/got"
 echo 'extern long score(long,long,long,long),subtract(long,long),aVeryLongFunction(long),answer(void);
 int main(){return !(score(3,5,7,9)==-117 && subtract(1,4)==-3 && aVeryLongFunction(2)==-2469134 && answer()==42);}' >"$d/test.c"
 gcc "$d/test.c" "$d/math.arm64.o" -o "$d/test"
 "$d/test"
 for expression in '4/0' '(-9223372036854775807-1)/(-1)';do
  echo "print($expression)" >"$d/div.kx"
  "$kx" build --native --target linux-arm64 "$d/div.kx" -o "$d/div"
  rc=0; "$d/div" || rc=$?
  test "$rc" = 70
  rm "$d/div"
 done
fi
"$kx" run --strict tests/strictTasks150.kx
"$kx" run tests/safety150.kx
for bad in 'let n=1 let n=2' 'let n:int=await delay(2)' 'async fn same<T>(x:T,y:T)->T=>x let a=await same(1,"bad")' 'fn bad(x:int,x:int)->int=>x' 'let s=awaitAll([42])';do
 echo "$bad" >"$d/types.kx"
 if "$kx" check --strict "$d/types.kx";then exit 1;fi
done
if [[ $(uname -m) == aarch64 ]];then
 "$kx" check --native tests/arm150.kx
 "$kx" run --native tests/arm150.kx >"$d/run"
 diff -u "$d/want" "$d/run"
fi
python3 tests/http150.py
