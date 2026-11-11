#!/bin/sh
# Compila e roda os testes. Saida curta: so erros e o resultado dos testes.
set -e
cd "$(dirname "$0")"
CMAKE="${CMAKE:-/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe}"
[ -d build ] || "$CMAKE" -S . -B build > build.log 2>&1 || { tail -20 build.log; exit 1; }
"$CMAKE" --build build --config Release > build.log 2>&1 || { grep -E "error|erro" build.log | head -20; exit 1; }
./build/Release/testes.exe
