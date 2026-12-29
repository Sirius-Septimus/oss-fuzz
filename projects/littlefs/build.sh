#!/bin/bash -eu

# The Dockerfile and Buttercup source extraction both use /src/littlefs.
# OSS-Fuzz sets CC to AFL++'s instrumenting compiler for this engine.
# The target reads one testcase from stdin, so AFL starts a fresh process
# for each testcase instead of using an in-process driver.
"$CC" $CFLAGS -std=c99 \
  -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR \
  -I"$SRC/littlefs" \
  "$SRC/littlefs_fuzzer.c" \
  "$SRC/littlefs/lfs.c" \
  "$SRC/littlefs/lfs_util.c" \
  "$SRC/littlefs/bd/lfs_rambd.c" \
  -o "$OUT/littlefs_fuzzer"
