#!/bin/bash -eu

# The Dockerfile and Buttercup source extraction both use /src/littlefs.
# The fuzz driver is copied into $SRC because it is part of fuzz tooling.
"$CC" $CFLAGS -std=c99 \
  -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR \
  -I"$SRC/littlefs" \
  "$SRC/littlefs_fuzzer.c" \
  "$SRC/littlefs/lfs.c" \
  "$SRC/littlefs/lfs_util.c" \
  "$SRC/littlefs/bd/lfs_rambd.c" \
  $LIB_FUZZING_ENGINE \
  -o "$OUT/littlefs_fuzzer"
