#include "memory.h"

#define MYOS_MAX_MEMMAP_ENTRIES 4096U
#define PAGE_STATE_BITS 2U
#define PAGE_STATE_MASK 3U
#define PAGE_STATE_RESERVED 0U
#define PAGE_STATE_FREE 1U
#define PAGE_STATE_ALLOCATED 2U

struct free_page {
    struct free_page *next;
};

static struct free_page *free_list;
static struct page_allocator_stats allocator_stats;
static uint64_t direct_map_offset;
static int allocator_ready;
static uint8_t *page_states;
static uint64_t page_state_bytes;
static uint64_t page_state_physical;
static uint64_t page_state_pages;

static int add_overflow_u64(uint64_t a, uint64_t b)
{
    return a > UINT64_MAX - b;
}

static int physical_to_virtual(uint64_t physical, void **result)
{
    uint64_t virtual_address;

    if (result == 0 || add_overflow_u64(direct_map_offset, physical)) {
        return 0;
    }

    virtual_address = direct_map_offset + physical;
    *result = (void *)(uintptr_t)virtual_address;
    return 1;
}

static uint8_t page_state_get(uint64_t pfn)
{
    uint64_t byte_index = pfn >> 2U;
    unsigned int shift = (unsigned int)((pfn & 3U) * PAGE_STATE_BITS);

    return (uint8_t)((page_states[byte_index] >> shift) & PAGE_STATE_MASK);
}

static void page_state_set(uint64_t pfn, uint8_t state)
{
    uint64_t byte_index = pfn >> 2U;
    unsigned int shift = (unsigned int)((pfn & 3U) * PAGE_STATE_BITS);
    uint8_t mask = (uint8_t)(PAGE_STATE_MASK << shift);

    page_states[byte_index] = (uint8_t)(
        (page_states[byte_index] & (uint8_t)~mask)
        | (uint8_t)((state & PAGE_STATE_MASK) << shift));
}

int memory_init(const struct limine_memmap_response *map,
                struct memory_stats *stats)
{
    uint64_t i;

    if (map == 0 || stats == 0 || map->entries == 0
        || map->entry_count == 0
        || map->entry_count > MYOS_MAX_MEMMAP_ENTRIES) {
        return 0;
    }

    stats->entry_count = map->entry_count;
    stats->usable_regions = 0;
    stats->usable_bytes = 0;

    for (i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];

        if (entry == 0 || entry->length == 0
            || add_overflow_u64(entry->base, entry->length)) {
            return 0;
        }

        if (entry->type == LIMINE_MEMMAP_USABLE) {
            if (add_overflow_u64(stats->usable_bytes, entry->length)) {
                return 0;
            }
            stats->usable_bytes += entry->length;
            ++stats->usable_regions;
        }
    }

    return stats->usable_regions != 0 && stats->usable_bytes != 0;
}

int page_allocator_init(const struct limine_memmap_response *map,
                        uint64_t hhdm_offset)
{
    uint64_t i;
    uint64_t max_pfn = 0;
    uint64_t metadata_bytes;
    uint64_t metadata_pages;
    uint64_t metadata_size;
    int metadata_found = 0;

    free_list = 0;
    allocator_stats.total_pages = 0;
    allocator_stats.free_pages = 0;
    allocator_stats.allocated_pages = 0;
    direct_map_offset = hhdm_offset;
    allocator_ready = 0;
    page_states = 0;
    page_state_bytes = 0;
    page_state_physical = 0;
    page_state_pages = 0;

    if (map == 0 || map->entries == 0 || map->entry_count == 0
        || map->entry_count > MYOS_MAX_MEMMAP_ENTRIES
        || hhdm_offset == 0) {
        return 0;
    }

    /* Size the 2-bit-per-frame ownership map for the highest physical
     * address described by Limine, including sparse memory-map layouts.
     */
    for (i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        uint64_t end;

        if (entry == 0 || entry->length == 0
            || add_overflow_u64(entry->base, entry->length)) {
            return 0;
        }

        end = entry->base + entry->length;
        if (end > max_pfn * MYOS_PAGE_SIZE) {
            max_pfn = end / MYOS_PAGE_SIZE;
            if ((end & (MYOS_PAGE_SIZE - 1U)) != 0U) {
                ++max_pfn;
            }
        }
    }

    if (max_pfn == 0 || max_pfn > UINT64_MAX - 3U) {
        return 0;
    }

    metadata_bytes = (max_pfn + 3U) / 4U;
    if (metadata_bytes > UINT64_MAX - (MYOS_PAGE_SIZE - 1U)) {
        return 0;
    }
    metadata_pages = (metadata_bytes + MYOS_PAGE_SIZE - 1U)
                     / MYOS_PAGE_SIZE;
    if (metadata_pages == 0
        || metadata_pages > UINT64_MAX / MYOS_PAGE_SIZE) {
        return 0;
    }
    metadata_size = metadata_pages * MYOS_PAGE_SIZE;

    /* Reserve the ownership bitmap inside a Limine-usable region. The
     * reserved pages are deliberately omitted from the free list.
     */
    for (i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        uint64_t start;
        uint64_t end;

        if (entry->type != LIMINE_MEMMAP_USABLE
            || add_overflow_u64(entry->base, MYOS_PAGE_SIZE - 1U)) {
            continue;
        }

        start = (entry->base + MYOS_PAGE_SIZE - 1U)
                & ~(MYOS_PAGE_SIZE - 1U);
        end = (entry->base + entry->length)
              & ~(MYOS_PAGE_SIZE - 1U);

        if (end >= start && end - start >= metadata_size) {
            page_state_physical = start;
            page_state_pages = metadata_pages;
            metadata_found = 1;
            break;
        }
    }

    if (!metadata_found
        || !physical_to_virtual(page_state_physical, (void **)&page_states)) {
        page_states = 0;
        return 0;
    }

    page_state_bytes = metadata_pages * MYOS_PAGE_SIZE;
    for (i = 0; i < page_state_bytes; ++i) {
        page_states[i] = 0;
    }

    for (i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        uint64_t start;
        uint64_t end;
        uint64_t physical;

        if (entry->type != LIMINE_MEMMAP_USABLE
            || add_overflow_u64(entry->base, MYOS_PAGE_SIZE - 1U)) {
            continue;
        }

        start = (entry->base + MYOS_PAGE_SIZE - 1U)
                & ~(MYOS_PAGE_SIZE - 1U);
        end = (entry->base + entry->length)
              & ~(MYOS_PAGE_SIZE - 1U);

        for (physical = start; physical < end; physical += MYOS_PAGE_SIZE) {
            struct free_page *node;
            uint64_t pfn = physical / MYOS_PAGE_SIZE;

            if (physical >= page_state_physical
                && physical - page_state_physical
                   < metadata_size) {
                if (physical > UINT64_MAX - MYOS_PAGE_SIZE) {
                    break;
                }
                continue;
            }

            if (!physical_to_virtual(physical, (void **)&node)) {
                free_list = 0;
                allocator_stats.total_pages = 0;
                allocator_stats.free_pages = 0;
                page_states = 0;
                return 0;
            }

            page_state_set(pfn, PAGE_STATE_FREE);
            node->next = free_list;
            free_list = node;
            ++allocator_stats.total_pages;
            ++allocator_stats.free_pages;

            if (physical > UINT64_MAX - MYOS_PAGE_SIZE) {
                break;
            }
        }
    }

    if (allocator_stats.free_pages == 0) {
        free_list = 0;
        page_states = 0;
        return 0;
    }

    allocator_ready = 1;
    return 1;
}

void *page_alloc(void)
{
    struct free_page *page;
    uint64_t physical;
    uint64_t pfn;

    if (!allocator_ready || free_list == 0) {
        return 0;
    }

    page = free_list;
    free_list = page->next;
    physical = (uint64_t)((uintptr_t)page - (uintptr_t)direct_map_offset);
    pfn = physical / MYOS_PAGE_SIZE;

    if (page_state_get(pfn) != PAGE_STATE_FREE) {
        return 0;
    }

    page_state_set(pfn, PAGE_STATE_ALLOCATED);
    --allocator_stats.free_pages;
    ++allocator_stats.allocated_pages;

    return page;
}

int page_free(void *page)
{
    uintptr_t address = (uintptr_t)page;
    uint64_t physical;
    uint64_t pfn;
    struct free_page *node;

    if (!allocator_ready || page == 0
        || address < (uintptr_t)direct_map_offset
        || (address & (MYOS_PAGE_SIZE - 1U)) != 0U) {
        return 0;
    }

    physical = (uint64_t)(address - (uintptr_t)direct_map_offset);
    if ((physical & (MYOS_PAGE_SIZE - 1U)) != 0U) {
        return 0;
    }

    pfn = physical / MYOS_PAGE_SIZE;
    if ((pfn >> 2U) >= page_state_bytes
        || page_state_get(pfn) != PAGE_STATE_ALLOCATED) {
        return 0;
    }

    node = (struct free_page *)page;
    node->next = free_list;
    free_list = node;
    page_state_set(pfn, PAGE_STATE_FREE);
    ++allocator_stats.free_pages;
    --allocator_stats.allocated_pages;
    return 1;
}

void page_allocator_get_stats(struct page_allocator_stats *stats)
{
    if (stats != 0) {
        *stats = allocator_stats;
    }
}
