#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx="$PWD/out/klyx"
export KLYX_REGISTRY="$d/cache" KLYX_MIRROR="${KLYX_MIRROR:-$PWD/../Registry}"
mkdir "$d/cache"
if [ ! -d "$KLYX_MIRROR" ];then export KLYX_MIRROR="$PWD/Registry";fi
gcc -fPIC -shared tests/plugin16.c -o "$d/demo.so"
for mode in "" --self;do
 for test in pump16 tasks16;do "$kx" run tests/$test.kx $mode --typed --release;done
 KLYX_PLUGIN="$d/demo.so" "$kx" run tests/plugin16.kx $mode
 "$kx" check tests/arrays16.kx $mode --strict
 "$kx" run tests/types14.kx $mode --strict
 for bad in 'fn f(x:int)->int {if x>0 {return 1}}' 'fn bad(x)=>x' 'let x=missing(1)' 'if 2 {print(1)}' 'let x=[1,false]' 'let x=getOr([1],0,false)' 'let x=true+true' 'let x=unknown';do
 echo "$bad" >"$d/bad.kx"
 if "$kx" check "$d/bad.kx" $mode --strict >"$d/log" 2>&1;then echo "MISSED $bad";exit 1;fi
 done
done
"$kx" ir tests/arrays16.kx >"$d/raw"
"$kx" ir tests/arrays16.kx --release >"$d/opt"
grep -q ' COND ' "$d/raw"
! grep -q ' COND ' "$d/opt" || exit 1
"$kx" aot tests/arrays16.kx -o "$d/test"
"$kx" aot tests/arrays16.kx -o "$d/test.exe"
rc=0
"$d/test" || rc=$?
test "$rc" = 43
echo 'fn main(){let xs=[0] return xs[1]}' >"$d/oob.kx"
if "$kx" aot "$d/oob.kx" -o "$d/fail";then exit 1;fi
cd "$d"
for pkg in units prices kstats;do "$kx" fetch "$pkg@1.0.0";done
cat >main.kx <<'KX'
import units
import prices
import kstats
assert(secondsToMs(2)==2000)
assert(discounted(1000,25)==750)
assert(distanceSquared(3,4)==25)
KX
"$kx" run main.kx --typed
"$kx" run main.kx --typed --self
echo '// local' >>packages/units.kxl
if "$kx" fetch units@1.0.0;then exit 1;fi
grep -q local packages/units.kxl
mkdir -p mirror/prices
echo 'bad' >mirror/prices/1.0.0.kxl
if KLYX_MIRROR="$d/mirror" "$kx" fetch prices@1.0.0;then exit 1;fi
echo PASS16
