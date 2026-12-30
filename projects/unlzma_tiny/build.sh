#!/bin/bash -eu

$CC $CFLAGS -I"$SRC/unlzma_tiny" \
  "$SRC/unlzma_tiny_fuzzer.c" \
  "$SRC/unlzma_tiny/unlzma_tiny.c" \
  -o "$OUT/unlzma_tiny_fuzzer" \
  $LIB_FUZZING_ENGINE

mkdir -p "$OUT/unlzma_tiny_fuzzer_seed_corpus"
cp "$SRC/corpus/"* "$OUT/unlzma_tiny_fuzzer_seed_corpus/"
