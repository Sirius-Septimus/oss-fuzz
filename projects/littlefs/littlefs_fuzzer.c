/* Littlefs harness: one fresh RAM filesystem per libFuzzer testcase. */
#include "lfs.h"
#include "bd/lfs_rambd.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LIMIT 16384

static int run_case(const uint8_t *data, size_t size) {
    if (size > INPUT_LIMIT) return 1;
    if (!data && size) return -1;

    lfs_rambd_t bd = {0};
    struct lfs_rambd_config bdcfg = {
        .read_size = 16, .prog_size = 16, .erase_size = 512, .erase_count = 256
    };
    struct lfs_config cfg = {
        .context = &bd, .read = lfs_rambd_read, .prog = lfs_rambd_prog,
        .erase = lfs_rambd_erase, .sync = lfs_rambd_sync,
        .read_size = 16, .prog_size = 16, .block_size = 512,
        .block_count = 256, .block_cycles = 500, .cache_size = 64,
        .lookahead_size = 32
    };
    lfs_t fs = {0};
    lfs_file_t file = {0};
    uint8_t out[INPUT_LIMIT];
    uint8_t empty = 0;
    const char *name = "input";
    int created = 0, mounted = 0, opened = 0, result = -1;

    if (lfs_rambd_create(&cfg, &bdcfg) < 0) goto cleanup;
    created = 1;
    if (lfs_format(&fs, &cfg) < 0) goto cleanup;
    if (lfs_mount(&fs, &cfg) < 0) goto cleanup;
    mounted = 1;

    if (lfs_file_open(&fs, &file, name, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC) < 0) goto cleanup;
    opened = 1;
    size_t split = size ? data[0] % (size + 1) : 0;
    if (lfs_file_write(&fs, &file, data ? data : &empty, (lfs_size_t)split) != (lfs_ssize_t)split) goto cleanup;
    if (lfs_file_write(&fs, &file, data ? data + split : &empty, (lfs_size_t)(size - split)) != (lfs_ssize_t)(size - split)) goto cleanup;
    if (lfs_file_close(&fs, &file) < 0) { opened = 0; goto cleanup; }
    opened = 0;

    if (size && (data[0] & 1)) {
        if (lfs_rename(&fs, name, "renamed") < 0) goto cleanup;
        name = "renamed";
    }
    if (size && (data[0] & 2)) {
        if (lfs_unmount(&fs) < 0) { mounted = 0; goto cleanup; }
        mounted = 0;
        if (lfs_mount(&fs, &cfg) < 0) goto cleanup;
        mounted = 1;
    }

    struct lfs_info info;
    if (lfs_stat(&fs, name, &info) < 0 || info.type != LFS_TYPE_REG || info.size != size) goto cleanup;
    if (lfs_file_open(&fs, &file, name, LFS_O_RDONLY) < 0) goto cleanup;
    opened = 1;
    if (lfs_file_read(&fs, &file, out, (lfs_size_t)size) != (lfs_ssize_t)size) goto cleanup;
    if (size && memcmp(data, out, size)) goto cleanup;
    if (lfs_file_read(&fs, &file, out, 1) != 0) goto cleanup;
    if (lfs_file_close(&fs, &file) < 0) { opened = 0; goto cleanup; }
    opened = 0;
    if (lfs_remove(&fs, name) < 0) goto cleanup;
    if (lfs_stat(&fs, name, &info) != LFS_ERR_NOENT) goto cleanup;
    result = 0;

cleanup:
    if (opened && lfs_file_close(&fs, &file) < 0) result = -1;
    if (mounted && lfs_unmount(&fs) < 0) result = -1;
    if (created && lfs_rambd_destroy(&cfg) < 0) result = -1;
    return result;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    int result = run_case(data, size);
    if (result < 0) abort();
    return 0;
}

#ifdef LITTLEFS_STANDALONE
static int replay(const char *path) {
    uint8_t data[INPUT_LIMIT + 1];
    FILE *in = fopen(path, "rb");
    if (!in) { perror(path); return 2; }
    size_t size = fread(data, 1, sizeof(data), in);
    int failed = ferror(in);
    if (fclose(in) || failed) return 2;
    return LLVMFuzzerTestOneInput(data, size);
}

int main(int argc, char **argv) {
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) if (replay(argv[i])) return 2;
        return 0;
    }
    fprintf(stderr, "usage: %s input-file [input-file ...]\n", argv[0]);
    return 2;
}
#endif
