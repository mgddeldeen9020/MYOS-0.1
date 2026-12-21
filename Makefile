BUILD := build
CC := clang
LD := ld.lld
NASM := nasm

CFLAGS := --target=x86_64-unknown-none-elf -std=c11 -O2 \
          -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
          -mno-red-zone -mcmodel=kernel -Wall -Wextra -Werror
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -T linker.ld

.PHONY: all verify clean

all: $(BUILD)/kernel.elf

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel.o: kernel/kernel.c kernel/serial.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/serial.o: kernel/serial.c kernel/serial.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/entry.o: kernel/entry.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/kernel.elf: $(BUILD)/entry.o $(BUILD)/kernel.o $(BUILD)/serial.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/entry.o $(BUILD)/kernel.o $(BUILD)/serial.o

verify: $(BUILD)/kernel.elf
	bash scripts/verify-kernel.sh $(BUILD)/kernel.elf

clean:
	rm -rf $(BUILD)
