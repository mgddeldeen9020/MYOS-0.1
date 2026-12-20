/*
 * MyOS kernel entry point.
 * Milestone 0.1: freestanding x86_64 build foundation.
 */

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
    write_text("MyOS 0.1 - independent x86_64 kernel");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
