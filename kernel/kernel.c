/*
 * MyOS x86_64 kernel.
 * Milestone 0.3: Limine handoff and framebuffer bring-up.
 */
#include <stdint.h>
#include "limine.h"
#include "serial.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt" ::: "memory");
    }
}

static uint32_t channel(uint8_t value, uint8_t size, uint8_t shift)
{
    uint64_t maximum;

    if (size == 0U) {
        return 0U;
    }

    maximum = ((uint64_t)1U << size) - 1U;
    return (uint32_t)(((uint64_t)value * maximum / 255U) << shift);
}

static uint32_t rgb(struct limine_framebuffer *fb,
                    uint8_t red, uint8_t green, uint8_t blue)
{
    return channel(red, fb->red_mask_size, fb->red_mask_shift)
         | channel(green, fb->green_mask_size, fb->green_mask_shift)
         | channel(blue, fb->blue_mask_size, fb->blue_mask_shift);
}

static void draw_startup_screen(struct limine_framebuffer *fb)
{
    volatile uint32_t *pixels = (volatile uint32_t *)fb->address;
    uint64_t y;
    uint64_t x;

    for (y = 0; y < fb->height; ++y) {
        for (x = 0; x < fb->width; ++x) {
            uint8_t blue = (uint8_t)(18U + (x * 24U / (fb->width ? fb->width : 1U)));
            uint8_t green = (uint8_t)(24U + (y * 18U / (fb->height ? fb->height : 1U)));
            pixels[y * (fb->pitch / 4U) + x] = rgb(fb, 8U, green, blue);
        }
    }

    /* A bright startup bar makes a successful graphical handoff obvious. */
    {
        uint64_t left = fb->width / 8U;
        uint64_t right = fb->width - left;
        uint64_t top = fb->height / 2U;
        uint64_t bottom = top + (fb->height / 32U) + 1U;

        if (bottom > fb->height) {
            bottom = fb->height;
        }

        for (y = top; y < bottom; ++y) {
            for (x = left; x < right; ++x) {
                pixels[y * (fb->pitch / 4U) + x] = rgb(fb, 40U, 190U, 255U);
            }
        }
    }
}

void kernel_main(void)
{
    struct limine_framebuffer *fb;

    serial_init();
    serial_write("MyOS 0.3: Limine handoff reached.\r\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED) {
        serial_write("MyOS: unsupported Limine base revision.\r\n");
        halt_forever();
    }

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

    serial_write("MyOS 0.3: framebuffer initialized.\r\n");
    draw_startup_screen(fb);
    serial_write("MyOS 0.3: startup screen rendered.\r\n");

    halt_forever();
}
