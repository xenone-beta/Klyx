#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx="$PWD/out/klyx"
for flag in "" --self;do
 for t in memory15 records15 async15;do
  "$kx" run tests/$t.kx $flag --typed
 done
 echo 'struct Same<T>{x:T,y:T} let bad=Same(1,"x")' >"$d/bad.kx"
 if "$kx" check "$d/bad.kx" $flag --typed;then exit 1;fi
 if "$kx" run "$d/bad.kx" $flag;then exit 1;fi
done
"$kx" aot tests/tail15.kx -o "$d/tail"
rc=0
"$d/tail" || rc=$?
test "$rc" = 136
python3 - "$d" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])
(p/'large.kx').write_text('fn main(){var x=0\n'+'x+=1\n'*500+'return x%251}')
PY
"$kx" aot "$d/large.kx" -o "$d/large"
"$kx" aot "$d/large.kx" -o "$d/large.exe"
rc=0
"$d/large" || rc=$?
test "$rc" = 249
echo 'var root=[] repeat 20000 {root=[root]} onComplete(delay(80),fn(t){print(len(root))})' >"$d/deep.kx"
"$kx" run "$d/deep.kx"
gcc -shared -fPIC tests/plugin15.c -o "$d/test.so"
KLYX_PLUGIN="$d/test.so" "$kx" run tests/plugin15.kx
"$kx" ir tests/tail15.kx --release >"$d/ir"
grep FUNC "$d/ir"
echo PASS15
