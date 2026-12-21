#ifndef MYOS_MEMORY_H
#define MYOS_MEMORY_H

#include "limine.h"
#include <stdint.h>

#define MYOS_PAGE_SIZE 4096ULL

struct memory_stats {
    uint64_t entry_count;
    uint64_t usable_regions;
    uint64_t usable_bytes;
};

struct page_allocator_stats {
    uint64_t total_pages;
    uint64_t free_pages;
    uint64_t allocated_pages;
};

/* Validate and summarize the bootloader memory map. */
int memory_init(const struct limine_memmap_response *map,
                struct memory_stats *stats);

/* Initialize a free-list allocator using only Limine-usable RAM.
 * HHDM maps physical addresses into the kernel's virtual address space.
 */
int page_allocator_init(const struct limine_memmap_response *map,
                        uint64_t hhdm_offset);
void *page_alloc(void);
int page_free(void *page);
void page_allocator_get_stats(struct page_allocator_stats *stats);

#endif
