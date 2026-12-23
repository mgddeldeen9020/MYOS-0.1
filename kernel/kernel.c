/*
 * MyOS x86_64 kernel.
 * Milestone 0.9: validated memory map and physical page allocator.
 */
#include <stdint.h>
#include "limine.h"
#include "serial.h"
#include "desktop.h"
#include "memory.h"

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3)

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER

__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER

static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt" ::: "memory");
    }
}

static void allocator_self_test(void)
{
    struct page_allocator_stats before;
    struct page_allocator_stats after;
    void *page;

    page_allocator_get_stats(&before);
    page = page_alloc();
    if (page == 0) {
        serial_write("MyOS: page allocation self-test FAILED.\r\n");
        halt_forever();
    }

    page_allocator_get_stats(&after);
    if (after.allocated_pages != before.allocated_pages + 1U
        || after.free_pages + 1U != before.free_pages) {
        serial_write("MyOS: page allocation accounting FAILED.\r\n");
        halt_forever();
    }
    serial_write("MyOS: page allocation self-test passed.\r\n");

    if (page_free((void *)((uintptr_t)page + MYOS_PAGE_SIZE))) {
        serial_write("MyOS: unowned-page rejection FAILED.\r\n");
        halt_forever();
    }
    page_allocator_get_stats(&after);
    if (after.allocated_pages != before.allocated_pages + 1U
        || after.free_pages + 1U != before.free_pages) {
        serial_write("MyOS: unowned-page accounting FAILED.\r\n");
        halt_forever();
    }
    serial_write("MyOS: unowned-page rejection passed.\r\n");

    if (!page_free(page)) {
        serial_write("MyOS: page release self-test FAILED.\r\n");
        halt_forever();
    }
    if (page_free(page)) {
        serial_write("MyOS: double-free protection FAILED.\r\n");
        halt_forever();
    }

    page_allocator_get_stats(&after);
    if (after.free_pages != before.free_pages
        || after.allocated_pages != before.allocated_pages) {
        serial_write("MyOS: page release accounting FAILED.\r\n");
        halt_forever();
    }
    serial_write("MyOS: page release self-test passed.\r\n");
    serial_write("MyOS: double-free protection passed.\r\n");
}

void kernel_main(void)
{
    struct limine_framebuffer *fb;
    struct memory_stats memory;
    struct page_allocator_stats pages;
    uint64_t i;

    serial_init();
    serial_write("MyOS 0.9: Limine handoff reached.\r\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED) {
        serial_write("MyOS: unsupported Limine base revision.\r\n");
        halt_forever();
    }

    if (memmap_request.response == 0
        || memmap_request.response->entries == 0) {
        serial_write("MyOS: memory map response or entries pointer is NULL.\r\n");
        halt_forever();
    }

    serial_write("MyOS: memory map response received.\r\n");
    serial_write("MyOS: memory map entries pointer = ");
    serial_write_u64((uint64_t)(uintptr_t)memmap_request.response->entries);
    serial_write("\r\nMyOS: memory map entry count = ");
    serial_write_u64(memmap_request.response->entry_count);
    serial_write("\r\n");

    /* Emit the raw Limine map before validation so CI can identify the
     * exact entry that causes a rejected or malformed memory map.
     */
    for (i = 0; i < memmap_request.response->entry_count; ++i) {
        const struct limine_memmap_entry *entry =
            memmap_request.response->entries[i];

        serial_write("MyOS: memmap[");
        serial_write_u64(i);
        serial_write("] base=");
        serial_write_u64(entry != 0 ? entry->base : 0);
        serial_write(" length=");
        serial_write_u64(entry != 0 ? entry->length : 0);
        serial_write(" type=");
        serial_write_u64(entry != 0 ? entry->type : UINT64_MAX);
        serial_write("\r\n");
    }

    if (!memory_init(memmap_request.response, &memory)) {
        serial_write("MyOS: invalid or unavailable physical memory map.\r\n");
        halt_forever();
    }

    serial_write("MyOS: memory map validated.\r\n");
    serial_write("MyOS: memory map entries = ");
    serial_write_u64(memory.entry_count);
    serial_write("\r\nMyOS: usable regions = ");
    serial_write_u64(memory.usable_regions);
    serial_write("\r\nMyOS: usable memory bytes = ");
    serial_write_u64(memory.usable_bytes);
    serial_write("\r\n");

    if (hhdm_request.response == 0
        || !page_allocator_init(memmap_request.response,
                                hhdm_request.response->offset)) {
        serial_write("MyOS: physical page allocator initialization FAILED.\r\n");
        halt_forever();
    }

    page_allocator_get_stats(&pages);
    serial_write("MyOS: page allocator initialized. Free pages = ");
    serial_write_u64(pages.free_pages);
    serial_write("\r\n");
    allocator_self_test();

    if (framebuffer_request.response == 0
        || framebuffer_request.response->framebuffer_count == 0U) {
        serial_write("MyOS: no framebuffer supplied by bootloader.\r\n");
        halt_forever();
    }

    fb = framebuffer_request.response->framebuffers[0];
    if (fb == 0 || fb->address == 0
        || fb->memory_model != LIMINE_FRAMEBUFFER_RGB
        || fb->bpp != 32U || fb->pitch < fb->width * 4U) {
        serial_write("MyOS: unsupported framebuffer format.\r\n");
        halt_forever();
    }

    serial_write("MyOS: framebuffer initialized.\r\n");
    serial_write("MyOS 0.9: desktop starting.\r\n");
    desktop_run(fb);

    halt_forever();
}
