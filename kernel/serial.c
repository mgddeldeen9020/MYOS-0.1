#include "serial.h"

#define COM1 0x3F8

static inline void outb(unsigned short port, unsigned char value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline unsigned char inb(unsigned short port)
{
    unsigned char value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static int serial_transmit_ready(void)
{
    return (inb(COM1 + 5) & 0x20U) != 0U;
}

void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

void serial_write(const char *text)
{
    unsigned int timeout;

    if (text == 0) {
        return;
    }

    while (*text != '\0') {
        timeout = 1000000U;
        while (!serial_transmit_ready() && timeout > 0U) {
            --timeout;
        }

        if (timeout == 0U) {
            return;
        }

        outb(COM1, (unsigned char)*text);
        ++text;
    }
}

void serial_write_u64(uint64_t value)
{
    char digits[20];
    unsigned int count = 0;

    do {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U && count < sizeof(digits));

    while (count > 0U) {
        char digit[2];
        digit[0] = digits[--count];
        digit[1] = '\0';
        serial_write(digit);
    }
}
