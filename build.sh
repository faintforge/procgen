#!/usr/bin/env bash

# Exit if build fails
set -e

CC="clang"
CFLAGS="-std=c99"
SRC="main.c"
IFLAGS="-I."
LFLAGS="-lm"
DFLAGS="-DPROCGEN_IMPLEMENTATION"

build() {
    $CC $CFLAGS $SRC -o procgen $IFLAGS $LFLAGS
}

debug() {
    CFLAGS="$CFLAGS -ggdb -Og -Wall -Wextra -Wpedantic"
    build
}

generate_compile_flags() {
    flags="$CFLAGS $IFLAGS $DFLAGS"
    rm -f compile_flags.txt
    touch compile_flags.txt
    for flag in $flags; do
        echo $flag >> compile_flags.txt
    done
}

debug
generate_compile_flags
