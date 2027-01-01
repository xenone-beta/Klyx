#!/bin/bash
set -euo pipefail
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
kx=$PWD/out/klyx
export KLYX_REGISTRY=$d/cache
mkdir "$KLYX_REGISTRY"
cd "$d"
for v in 0.2.1 0.3.0 0.2.5 0.0.1 0.0.2 1.0.0 1.9.9 1.10.0 2.0.0 1.1.3;do
 echo "fn version() => \"$v\"" >demo.kxl
 "$kx" publish demo.kxl "$v"
done
testRange(){
 "$kx" add "demo@$1"
 grep -F "$2" klyx.lock
 grep -F "$2" packages/demo.kxl
}
testRange '^1.0.0' 1.10.0
testRange '~1.1.0' 1.1.3
testRange '^0.2.1' 0.2.5
testRange '^0.0.1' 0.0.1
if "$kx" add 'demo@^3.0.0';then exit 1;fi
grep -F 0.0.1 klyx.lock
"$kx" update demo
grep -F 2.0.0 klyx.lock
