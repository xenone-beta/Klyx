all: out/klyx
out/klyx: src/*
	mkdir -p out
	gcc -std=gnu11 -O2 -Wall -Wno-misleading-indentation -fwrapv src/main.c -lm -l:libsqlite3.so.0 -o out/klyx
win:
	bash tools/win.sh
bootstrap: out/klyx
	node compiler/bootstrap.js
	$(MAKE) out/klyx

templates:
	bash tools/app.sh
