#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
logs=$(mktemp -d)
export HOME="$logs/home"
mkdir "$HOME"
check(){
 name=$(basename "$2")
 if "$@" >"$logs/$name" 2>&1;then echo "PASS $name";else
 echo "FAIL $name";tail -18 "$logs/$name" |cut -c1-180
 failed=1
 fi
}
failed=0
for f in foundation140 dist130 verify125 verify126 verify130 verify140 verify150 verify160 native121;do check bash tests/$f.sh;done
for f in integration140 apps127 local130 loops15 div15 sanitize130;do check python3 tests/$f.py;done
for f in smoke tools121 verify31;do check node tests/$f.js;done
echo "Logs $logs"
exit $failed
