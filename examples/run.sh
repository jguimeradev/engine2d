#!/bin/sh
# Build and run one example:   sh examples/run.sh hello
# It compiles examples/<name>.c together with the engine (not Mossbrook).
set -e
cd "$(dirname "$0")/.."        # project folder, so "assets/..." is found
name="${1:?usage: sh examples/run.sh NAME   (for example: hello, coins)}"
mkdir -p build
cc -std=c99 -Wall -Wextra -g -Isrc -Ivendor $(pkg-config --cflags sdl2) \
   "examples/$name.c" src/engine/*.c -o "build/$name" \
   $(pkg-config --libs sdl2) -lGL -lm
exec "./build/$name"
