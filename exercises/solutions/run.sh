#!/bin/sh
# Build and run one exercise:   sh run.sh t1    or    sh run.sh s1
set -e
cd "$(dirname "$0")"
name="${1:?usage: sh run.sh NAME   (t1 to t7 = terminal, s1 to s7 = SDL)}"
mkdir -p build
case "$name" in
    s*) sdl_c=$(pkg-config --cflags sdl2); sdl_l=$(pkg-config --libs sdl2) ;;
    *)  sdl_c=""; sdl_l="" ;;
esac
cc -std=c99 -Wall -Wextra -g $sdl_c "$name.c" -o "build/$name" $sdl_l -lm
exec "./build/$name"
