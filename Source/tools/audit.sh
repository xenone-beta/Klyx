#!/bin/bash
set -eu -o pipefail
for exe in "$@";do
 objdump --no-show-raw-insn -d "$exe" | awk '
  /[[:space:]]v?mov(aps|apd|dqa)[[:space:]]/ && /\(%rip\)/ {
   n++
   if($NF !~ /0$/){print "Misaligned SIMD access:",$0; bad++}
  }
  END{printf "%d RIP-relative aligned moves, %d misaligned\n",n,bad;exit(bad || !n)}'
done
