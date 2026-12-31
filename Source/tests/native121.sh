#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
compiler="$PWD/out/klyx"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for suffix in o obj a lib arm64.a arm64.o;do
 "$compiler" native tests/arith.kx -o "$d/arith.$suffix"
done
cd "$d"
cat > check.c <<'C'
#include <stdint.h>
#include <assert.h>
typedef int64_t I;
extern I score(I,I,I,I), subtract(I,I), aVeryLongFunction(I), answer(void);
int main(void){
 for(I a=-200;a<200;a++){
   I b=a+3,c=a-10,d=17;
   assert(score(a,b,c,d)==a*b-(c+d)*d+12);
   assert(subtract(a,b)==a-b);
   assert(aVeryLongFunction(a)==-a*1234567);
 }
 assert(answer()==42);
}
C
gcc check.c arith.a -o check
./check
objcopy -O elf64-x86-64 arith.obj abi.o
sed "s/^extern I/extern __attribute__((ms_abi)) I/" check.c > wincheck.c
gcc -Wl,-z,noexecstack wincheck.c abi.o -o checkabi
./checkabi
ld -mi386pep --dll -e 0 -u score -o check.dll arith.lib
objdump -t check.dll | grep 'score'
readelf -h arith.arm64.o | grep AArch64
ar t arith.arm64.a
echo 'Native OK'
