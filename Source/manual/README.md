# Klyx documentation

Run from the root of the repository on Linux with Python 3, Node.js and the compiler build dependencies installed.

~~~sh
make -C Source
python3 Source/manual/build.py
python3 Source/manual/verify.py
python3 -m http.server 8140 --bind 127.0.0.1 --directory docs
~~~

Edit the chapter definitions in build.py and the CSS and JavaScript beside it. Update both the generator and docs in the same commit. The generator reads actual Klyx samples, runtime/api.def, std.h, extension metadata and the WebAssembly playground. GitHub Pages serves main/docs. The browser test uses Chrome, playwright-core and the local HTTP server.
