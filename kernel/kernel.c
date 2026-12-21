/*
 * MyOS kernel entry point.
 * Milestone 0.2: kernel diagnostics and serial output.
 */

#include "serial.h"

typedef unsigned short u16;

static volatile u16 *const VGA_TEXT = (volatile u16 *)0xB8000;

static void write_text(const char *text)
{
    const u16 attribute = 0x0F00;
    unsigned int i = 0;

    while (text[i] != '\0' && i < 80U) {
        VGA_TEXT[i] = (u16)(attribute | (u16)(unsigned char)text[i]);
        ++i;
    }
}

void kernel_main(void)
{
    serial_init();
    serial_write("MyOS 0.2: kernel entry reached.\r\n");
    write_text("MyOS 0.2 - x86_64 kernel started");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
