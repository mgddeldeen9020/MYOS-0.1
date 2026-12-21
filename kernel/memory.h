#ifndef MYOS_MEMORY_H
#define MYOS_MEMORY_H

#include "limine.h"
#include <stdint.h>

struct memory_stats {
    uint64_t entry_count;
    uint64_t usable_regions;
    uint64_t usable_bytes;
};

/* Validate Limine's memory map and summarize RAM available to the kernel.
 * This does not allocate or modify physical memory yet.
 */
int memory_init(const struct limine_memmap_response *map,
                struct memory_stats *stats);

#endif
