#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "unlzma_tiny.h"

#define MAX_OUTPUT_SIZE (64U * 1024U)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  uint8_t *output = (uint8_t *)malloc(MAX_OUTPUT_SIZE);
  if (output == NULL) {
    return 0;
  }

  (void)lzma_inflate(data, size, output, MAX_OUTPUT_SIZE);

  free(output);
  return 0;
}
