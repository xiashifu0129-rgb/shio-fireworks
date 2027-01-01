set -eu
clang++ -std=c++17 --target=wasm32 -O3 -ffast-math -fno-exceptions -fno-rtti -nostdlib -Wl,--export-dynamic -Wl,--allow-undefined -Wl,--no-entry engine.cpp -o art/engine.wasm
node -e 'let a=new WebAssembly.Module(require("fs").readFileSync("art/engine.wasm"));console.log(WebAssembly.Module.imports(a),WebAssembly.Module.exports(a))'
