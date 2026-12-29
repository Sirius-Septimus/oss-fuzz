#!/bin/bash -eu

"$CC" $CFLAGS -std=c11 \
  -I"$SRC/uthash/src" \
  "$SRC/uthash_fuzzer.c" \
  $LIB_FUZZING_ENGINE \
  -o "$OUT/uthash_fuzzer"
