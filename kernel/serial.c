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
    outb(COM1 + 1, 0x00); /* Disable UART interrupts. */
    outb(COM1 + 3, 0x80); /* Enable divisor latch. */
    outb(COM1 + 0, 0x03); /* 38400 baud, divisor low. */
    outb(COM1 + 1, 0x00); /* Divisor high. */
    outb(COM1 + 3, 0x03); /* 8 data bits, no parity, one stop bit. */
    outb(COM1 + 2, 0xC7); /* Enable and clear FIFO. */
    outb(COM1 + 4, 0x0B); /* IRQs enabled, RTS/DSR set. */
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
