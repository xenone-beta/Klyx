all: out/klyx
out/klyx: src/*
	mkdir -p out
	gcc -std=gnu11 -O2 -Wall -Wno-misleading-indentation -fwrapv src/main.c -lm -l:libsqlite3.so.0 -o out/klyx
win:
	bash tools/win.sh
bootstrap: out/klyx
	rm -f out/stage1.kxb
	out/klyx self compiler/kxc.kx -o out/stage1.kxb
	out/klyx run out/stage1.kxb -- compiler/kxc.kx out/stage2.kxb
	out/klyx run out/stage2.kxb -- compiler/kxc.kx out/stage3.kxb
	cmp out/stage1.kxb out/stage2.kxb
	cmp out/stage2.kxb out/stage3.kxb
	out/klyx run compiler/seed.kx -- out/stage3.kxb out/seed.h
	mv out/seed.h src/seed.h
	$(MAKE) out/klyx

templates:
	bash tools/app.sh
