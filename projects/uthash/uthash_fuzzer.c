#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "uthash.h"

#define INPUT_LIMIT 4096
#define ENTRY_CAPACITY 64
#define RECORD_SIZE 6

struct entry {
    uint32_t key;
    uint8_t value;
    UT_hash_handle hh;
};

static int compare_keys(struct entry *left, struct entry *right)
{
    if (left->key < right->key) {
        return -1;
    }
    if (left->key > right->key) {
        return 1;
    }
    return 0;
}

static uint32_t read_key(const uint8_t *bytes)
{
    return (uint32_t)bytes[0]
           | ((uint32_t)bytes[1] << 8)
           | ((uint32_t)bytes[2] << 16)
           | ((uint32_t)bytes[3] << 24);
}

static struct entry *find_unused_entry(struct entry *entries,
                                       const uint8_t *active)
{
    for (size_t i = 0; i < ENTRY_CAPACITY; ++i) {
        if (active[i] == 0) {
            return &entries[i];
        }
    }
    return NULL;
}

static int get_entry_index(const struct entry *entries,
                           const struct entry *entry,
                           size_t *index)
{
    uintptr_t base = (uintptr_t)(const void *)entries;
    uintptr_t address = (uintptr_t)(const void *)entry;
    uintptr_t end = base + sizeof(*entries) * ENTRY_CAPACITY;

    if (address < base || address >= end
        || (address - base) % sizeof(*entries) != 0) {
        return 0;
    }

    *index = (size_t)((address - base) / sizeof(*entries));
    return 1;
}

static void check_table(struct entry *table,
                        struct entry *entries,
                        const uint8_t *active,
                        size_t expected_count,
                        int check_sorted)
{
    struct entry *entry;
    struct entry *temporary;
    size_t count = 0;
    uint32_t previous_key = 0;
    int have_previous = 0;

    HASH_ITER(hh, table, entry, temporary) {
        size_t index;
        if (!get_entry_index(entries, entry, &index) || active[index] == 0) {
            abort();
        }
        if (check_sorted && have_previous && entry->key < previous_key) {
            abort();
        }
        previous_key = entry->key;
        have_previous = 1;
        ++count;
    }

    if (count != expected_count || HASH_COUNT(table) != expected_count) {
        abort();
    }

    for (size_t i = 0; i < ENTRY_CAPACITY; ++i) {
        if (active[i] != 0) {
            struct entry *found = NULL;
            HASH_FIND(hh, table, &entries[i].key, sizeof(entries[i].key), found);
            if (found != &entries[i]) {
                abort();
            }
        }
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct entry entries[ENTRY_CAPACITY] = {{0}};
    uint8_t active[ENTRY_CAPACITY] = {0};
    struct entry *table = NULL;
    size_t count = 0;

    if (size > INPUT_LIMIT) {
        return 0;
    }

    /* Records contain an opcode, a little-endian key, and a value byte. */
    for (size_t offset = 0; offset + RECORD_SIZE <= size;
         offset += RECORD_SIZE) {
        unsigned int opcode = data[offset] % 4;
        uint32_t key = read_key(&data[offset + 1]);
        uint8_t value = data[offset + 5];
        struct entry *found = NULL;

        HASH_FIND(hh, table, &key, sizeof(key), found);

        if (opcode == 0) {
            if (found != NULL) {
                found->value = value;
            } else {
                struct entry *entry = find_unused_entry(entries, active);
                if (entry != NULL) {
                    size_t index = (size_t)(entry - entries);
                    entry->key = key;
                    entry->value = value;
                    HASH_ADD(hh, table, key, sizeof(entry->key), entry);
                    active[index] = 1;
                    ++count;
                }
            }
        } else if (opcode == 1) {
            if (found != NULL) {
                volatile uint8_t observed = found->value;
                (void)observed;
            }
        } else if (opcode == 2) {
            if (found != NULL) {
                size_t index;
                if (!get_entry_index(entries, found, &index)) {
                    abort();
                }
                HASH_DEL(table, found);
                active[index] = 0;
                --count;
            }
        } else {
            HASH_SORT(table, compare_keys);
            check_table(table, entries, active, count, 1);
        }
    }

    check_table(table, entries, active, count, 0);

    struct entry *entry;
    struct entry *temporary;
    HASH_ITER(hh, table, entry, temporary) {
        size_t index;
        if (!get_entry_index(entries, entry, &index)) {
            abort();
        }
        HASH_DEL(table, entry);
        active[index] = 0;
    }

    return 0;
}
