# ZoeOS Makefile — builds a bootable virtual disk image for QEMU
# Compatible with Apple Silicon / Intel macOS using clang + LLVM LLD
#
# Safety: builds and runs only against the virtual image in build/.
# Never writes to physical disks.

CC      := clang
AS      := nasm
LD      := /opt/homebrew/opt/lld/bin/ld.lld
OBJCOPY := /opt/homebrew/opt/llvm/bin/llvm-objcopy
QEMU    := qemu-system-i386

BUILD   := build
KERNEL_OFFSET := 0x1000

CFLAGS := -target i386-elf \
          -ffreestanding \
          -fno-builtin \
          -fno-stack-protector \
          -fno-pic \
          -mno-red-zone \
          -mno-mmx \
          -mno-sse \
          -mno-sse2 \
          -msoft-float \
          -march=i386 \
          -Wall -Wextra \
          -O2 \
          -std=c11

ASFLAGS_BIN := -f bin
ASFLAGS_ELF := -f elf32

LDFLAGS := -m elf_i386 -T linker.ld --oformat elf

C_SOURCES := \
	kernel/kernel.c \
	drivers/ports.c \
	drivers/screen.c \
	drivers/keyboard.c \
	fs/fs.c \
	shell/shell.c \
	lib/string.c

ASM_OBJ := $(BUILD)/kernel_entry.o
C_OBJS  := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES))

.PHONY: all clean run debug demo count

all: $(BUILD)/os-image.bin

$(BUILD):
	mkdir -p $(BUILD)/kernel $(BUILD)/drivers $(BUILD)/fs $(BUILD)/shell $(BUILD)/lib $(BUILD)/boot

$(BUILD)/%.o: %.c | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel_entry.o: kernel/kernel_entry.asm | $(BUILD)
	$(AS) $(ASFLAGS_ELF) $< -o $@

$(BUILD)/kernel.elf: $(ASM_OBJ) $(C_OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(ASM_OBJ) $(C_OBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@

# Assemble boot sector after kernel size is known so we load enough sectors.
$(BUILD)/boot.bin: boot/boot.asm boot/print.asm boot/disk.asm boot/gdt.asm boot/switch_pm.asm $(BUILD)/kernel.bin
	@KERNEL_SIZE=$$(wc -c < $(BUILD)/kernel.bin | tr -d ' '); \
	SECTORS=$$(( (KERNEL_SIZE + 511) / 512 )); \
	if [ $$SECTORS -lt 1 ]; then SECTORS=1; fi; \
	echo "Kernel size: $$KERNEL_SIZE bytes ($$SECTORS sectors)"; \
	$(AS) $(ASFLAGS_BIN) -I boot/ -dKERNEL_SECTORS=$$SECTORS boot/boot.asm -o $@

# Virtual disk image only (IDE-friendly size). Never touches physical disks.
$(BUILD)/os-image.bin: $(BUILD)/boot.bin $(BUILD)/kernel.bin
	@KERNEL_SIZE=$$(wc -c < $(BUILD)/kernel.bin | tr -d ' '); \
	PAD=$$(( (512 - KERNEL_SIZE % 512) % 512 )); \
	cat $(BUILD)/boot.bin $(BUILD)/kernel.bin > $@; \
	if [ $$PAD -ne 0 ]; then dd if=/dev/zero bs=1 count=$$PAD >> $@ 2>/dev/null; fi; \
	dd if=/dev/zero of=$@ bs=1 count=0 seek=2097152 2>/dev/null; \
	echo "Built $@ ($$(wc -c < $@ | tr -d ' ') bytes virtual image)"

# Boot the VIRTUAL disk image in QEMU (no physical disk access).
# Runs against build/os-image.bin only (virtual image; not a physical disk).
run: $(BUILD)/os-image.bin
	$(QEMU) -drive format=raw,file=$(BUILD)/os-image.bin,if=ide,media=disk \
	        -boot c -m 32M

debug: $(BUILD)/os-image.bin
	$(QEMU) -drive format=raw,file=$(BUILD)/os-image.bin,if=ide,media=disk \
	        -boot c -m 32M -s -S

demo: $(BUILD)/os-image.bin
	python3 scripts/demo_screenshots.py

count:
	@echo "=== Lines of code ==="
	@wc -l boot/*.asm kernel/*.[ch] kernel/*.asm drivers/*.[ch] fs/*.[ch] shell/*.[ch] lib/*.[ch] linker.ld


clean:
	rm -rf $(BUILD)
