FROM gcr.io/oss-fuzz-base/base-builder:ubuntu-24-04

RUN git clone https://github.com/j-d-r/unlzma_tiny.git /src/unlzma_tiny && \
    cd /src/unlzma_tiny && \
    git checkout 3e911f553feac1c6b337cdfc685eee6472741ed2

COPY build.sh unlzma_tiny_fuzzer.c $SRC/
COPY corpus/ $SRC/corpus/
WORKDIR $SRC/unlzma_tiny
