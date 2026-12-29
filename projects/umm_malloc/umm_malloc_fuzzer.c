#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "umm_malloc.h"

#define HEAP_SIZE 8192
#define INPUT_LIMIT 4096
#define SLOT_COUNT 32

static union {
    long double alignment;
    uint8_t bytes[HEAP_SIZE];
} heap;

/* These satisfy the allocator's optional link-time initialization interface. */
void *UMM_MALLOC_CFG_HEAP_ADDR = heap.bytes;
uint32_t UMM_MALLOC_CFG_HEAP_SIZE = HEAP_SIZE;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    void *slots[SLOT_COUNT] = {0};
    size_t slot_sizes[SLOT_COUNT] = {0};

    if (size > INPUT_LIMIT) {
        return 0;
    }

    /* Reset allocator state so every testcase starts with the same heap. */
    umm_init_heap(heap.bytes, sizeof(heap.bytes));

    /* Four-byte records: opcode, slot, and a little-endian 16-bit size. */
    for (size_t pos = 0; pos + 3 < size; pos += 4) {
        unsigned int opcode = data[pos] % 5;
        unsigned int slot = data[pos + 1] % SLOT_COUNT;
        size_t requested = (size_t)data[pos + 2] |
                           ((size_t)data[pos + 3] << 8);

        if (opcode == 0 || opcode == 1) {
            if (slots[slot] != NULL) {
                umm_free(slots[slot]);
            }
            slots[slot] = opcode == 0
                              ? umm_malloc(requested)
                              : umm_calloc(1, requested);
            slot_sizes[slot] = slots[slot] != NULL ? requested : 0;
        } else if (opcode == 2) {
            void *resized = umm_realloc(slots[slot], requested);
            if (resized != NULL || requested == 0) {
                slots[slot] = resized;
                slot_sizes[slot] = resized != NULL ? requested : 0;
            }
        } else if (opcode == 3) {
            umm_free(slots[slot]);
            slots[slot] = NULL;
            slot_sizes[slot] = 0;
        } else if (slots[slot] != NULL && slot_sizes[slot] != 0) {
            memset(slots[slot], data[pos + 3], slot_sizes[slot]);
            volatile uint8_t observed =
                ((const uint8_t *)slots[slot])[requested % slot_sizes[slot]];
            (void)observed;
        }
    }

    for (unsigned int slot = 0; slot < SLOT_COUNT; ++slot) {
        if (slots[slot] != NULL) {
            umm_free(slots[slot]);
        }
    }

    return 0;
}
