BUILD := build
CC := clang
LD := ld.lld
NASM := nasm

CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 \
          -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
          -mno-red-zone -mcmodel=kernel -Wall -Wextra -Werror
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -T linker.ld

.PHONY: all verify iso clean

all: $(BUILD)/kernel.elf

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel.o: kernel/kernel.c kernel/serial.h kernel/limine.h kernel/desktop.h kernel/memory.h | $(BUILD)
	$(CC) $(CFLAGS) -Ikernel -c $< -o $@

$(BUILD)/serial.o: kernel/serial.c kernel/serial.h | $(BUILD)
	$(CC) $(CFLAGS) -Ikernel -c $< -o $@

$(BUILD)/memory.o: kernel/memory.c kernel/memory.h kernel/limine.h | $(BUILD)
	$(CC) $(CFLAGS) -Ikernel -c $< -o $@

$(BUILD)/desktop.o: kernel/desktop.c kernel/desktop.h kernel/limine.h | $(BUILD)
	$(CC) $(CFLAGS) -Ikernel -c $< -o $@

$(BUILD)/entry.o: kernel/entry.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/kernel.elf: $(BUILD)/entry.o $(BUILD)/kernel.o $(BUILD)/serial.o $(BUILD)/memory.o $(BUILD)/desktop.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/entry.o $(BUILD)/kernel.o $(BUILD)/serial.o $(BUILD)/memory.o $(BUILD)/desktop.o

verify: $(BUILD)/kernel.elf
	bash scripts/verify-kernel.sh $(BUILD)/kernel.elf

iso: verify
	bash scripts/build-iso.sh

clean:
	rm -rf $(BUILD)
