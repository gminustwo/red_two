#!/bin/sh
# Builds the test engine (Windows): run from the repo root.
mkdir -p build && ${CLANGXX:-/c/msys64/ucrt64/bin/clang++} -O2 -march=x86-64-v3 -ffp-contract=off -std=c++20 -shared -static tools/engine/engine.cpp -o build/engine.dll
