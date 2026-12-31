# Klyx 1.4.0 · Foundation

[Downloads](dist/1.4.0) · [Playground](https://xenone-beta.github.io/Klyx/)

Klyx is an experimental language for desktop utilities and local services. The KXC frontend is written in Klyx. The VM, native backend and runtime use C. Prebuilt x64 distributions compile .kx files without an external C compiler. Released under MIT.

## Build on Linux x64

Install GCC, Make, SQLite, libcurl and binutils. Run the following from a checkout.

~~~sh
cd Source
make
./out/klyx doctor
./out/klyx run --native ../Samples/features140.kx
./out/klyx new Demo --native
cd Demo
../out/klyx test
../out/klyx build --release
./build/Demo
~~~

For a local chat, run chat140.kx and visit http://127.0.0.1:8790 in two tabs. SQLite stores messages in the working directory. The single-threaded server accepts one text message per WebSocket connection and uses OpenSSL 3 on Linux. Keep it on loopback. The editor uses GTK 3 on Linux and edits Klyx-Document.txt with one backup. The bot sample contacts Telegram only if KLYX_BOT_TOKEN is set. Never commit credentials.

## Toolchain

Use check --native, run --native and build --native for the new syntax. Try debug --native with --break LINE, then locals, bt, n and c. Use profile --native to count statement hits. The VM and native subsets differ. The native code and literal budget is 256 KiB. Task timers share a polling scheduler. Worker threads copy data and are capped at 32 per context. Types, generic constraints and interface validation are partial. Only run trusted code.

For the KXC bootstrap install Node.js and run make bootstrap in Source. Rebuild runtime templates with make templates before compiling the CLI after runtime changes. Windows cross-builds require LLVM 17 or LLVM_VERSION set to the installed major version and a GNU linker supporting i386pep. Use make win followed by bash Studio/build.sh. For regression tests install Python 3 and run bash tests/release.sh. Use ASAN_OPTIONS=detect_leaks=0 only if LeakSanitizer cannot operate in your environment.

This is a development release. Windows binaries are unsigned. The local Linux test run used a mock Telegram server and disabled leak detection. See README.md for detailed limits and Samples for runnable code.
