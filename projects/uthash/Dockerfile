FROM gcr.io/oss-fuzz-base/base-builder:ubuntu-24-04

RUN git clone --depth 1 --branch v2.4.0 \
    https://github.com/troydhanson/uthash.git /src/uthash

WORKDIR /src/uthash
COPY build.sh uthash_fuzzer.c $SRC/
