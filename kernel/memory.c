#include "memory.h"

#define MYOS_MAX_MEMMAP_ENTRIES 4096U

struct free_page {
    struct free_page *next;
};

static struct free_page *free_list;
static struct page_allocator_stats allocator_stats;
static uint64_t direct_map_offset;
static int allocator_ready;
static uint64_t allocator_map_count;
static struct limine_memmap_entry **allocator_map_entries;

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

    free_list = 0;
    allocator_stats.total_pages = 0;
    allocator_stats.free_pages = 0;
    allocator_stats.allocated_pages = 0;
    direct_map_offset = hhdm_offset;
    allocator_ready = 0;
    allocator_map_count = 0;
    allocator_map_entries = 0;

    if (map == 0 || map->entries == 0 || map->entry_count == 0
        || map->entry_count > MYOS_MAX_MEMMAP_ENTRIES
        || hhdm_offset == 0) {
        return 0;
    }

    allocator_map_count = map->entry_count;
    allocator_map_entries = map->entries;

    /* Build a singly linked list in the first word of each free page.
     * Non-usable regions (kernel, modules, firmware, framebuffer, etc.)
     * are deliberately never inserted into this list.
     */
    for (i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        uint64_t start;
        uint64_t end;
        uint64_t physical;

        if (entry == 0 || entry->length == 0
            || add_overflow_u64(entry->base, entry->length)) {
            free_list = 0;
            allocator_stats.total_pages = 0;
            allocator_stats.free_pages = 0;
            return 0;
        }

        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }

        if (add_overflow_u64(entry->base, MYOS_PAGE_SIZE - 1U)) {
            continue;
        }
        start = (entry->base + MYOS_PAGE_SIZE - 1U)
                & ~(MYOS_PAGE_SIZE - 1U);
        end = (entry->base + entry->length)
              & ~(MYOS_PAGE_SIZE - 1U);

        if (end <= start) {
            continue;
        }

        for (physical = start; physical < end; physical += MYOS_PAGE_SIZE) {
            struct free_page *node;

            if (!physical_to_virtual(physical, (void **)&node)) {
                free_list = 0;
                allocator_stats.total_pages = 0;
                allocator_stats.free_pages = 0;
                return 0;
            }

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
        return 0;
    }

    allocator_ready = 1;
    return 1;
}

void *page_alloc(void)
{
    struct free_page *page;

    if (!allocator_ready || free_list == 0) {
        return 0;
    }

    page = free_list;
    free_list = page->next;
    --allocator_stats.free_pages;
    ++allocator_stats.allocated_pages;

    return page;
}

int page_free(void *page)
{
    uintptr_t address = (uintptr_t)page;
    uint64_t physical;
    struct free_page *node;

    if (!allocator_ready || page == 0
        || address < (uintptr_t)direct_map_offset
        || (address & (MYOS_PAGE_SIZE - 1U)) != 0U) {
        return 0;
    }

    physical = (uint64_t)(address - (uintptr_t)direct_map_offset);
    if (physical == 0 || physical >= UINT64_MAX - MYOS_PAGE_SIZE) {
        return 0;
    }

    /* Reject pointers outside the original usable map. */
    {
        uint64_t i;
        int is_usable = 0;

        for (i = 0; i < allocator_map_count; ++i) {
            if (allocator_map_entries[i]->type == LIMINE_MEMMAP_USABLE) {
                uint64_t base = allocator_map_entries[i]->base;
                uint64_t length = allocator_map_entries[i]->length;
                if (physical >= base && physical - base < length) {
                    is_usable = 1;
                    break;
                }
            }
        }
        if (!is_usable) {
            return 0;
        }
    }

    /* Reject a double-free before linking the page again. */
    {
        struct free_page *cursor;
        for (cursor = free_list; cursor != 0; cursor = cursor->next) {
            if (cursor == page) {
                return 0;
            }
        }
    }

    node = (struct free_page *)page;
    node->next = free_list;
    free_list = node;
    ++allocator_stats.free_pages;
    if (allocator_stats.allocated_pages > 0) {
        --allocator_stats.allocated_pages;
    }
    return 1;
}

void page_allocator_get_stats(struct page_allocator_stats *stats)
{
    if (stats != 0) {
        *stats = allocator_stats;
    }
}
