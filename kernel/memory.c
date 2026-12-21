#include "memory.h"

#define MYOS_MAX_MEMMAP_ENTRIES 4096U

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
            || entry->base > UINT64_MAX - entry->length) {
            return 0;
        }

        if (entry->type == LIMINE_MEMMAP_USABLE) {
            if (stats->usable_bytes > UINT64_MAX - entry->length) {
                return 0;
            }
            stats->usable_bytes += entry->length;
            ++stats->usable_regions;
        }
    }

    return stats->usable_regions != 0 && stats->usable_bytes != 0;
}
