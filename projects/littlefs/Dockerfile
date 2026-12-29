FROM gcr.io/oss-fuzz-base/base-builder

RUN git clone --depth 1 --branch v2.9.1 \
    https://github.com/littlefs-project/littlefs.git /src/littlefs
WORKDIR /src/littlefs

COPY build.sh $SRC/
COPY littlefs_fuzzer.c $SRC/
