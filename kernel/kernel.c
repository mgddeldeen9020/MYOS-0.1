/*
 * MyOS x86_64 kernel.
 * Milestone 0.8: boot diagnostics and validated physical memory map.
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

void kernel_main(void)
{
    struct limine_framebuffer *fb;
    struct memory_stats memory;

    serial_init();
    serial_write("MyOS 0.8: Limine handoff reached.\r\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED) {
        serial_write("MyOS: unsupported Limine base revision.\r\n");
        halt_forever();
    }

    if (memmap_request.response == 0
        || !memory_init(memmap_request.response, &memory)) {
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
    serial_write("MyOS 0.8: desktop starting.\r\n");
    desktop_run(fb);

    halt_forever();
}
