# ZoeOS v1.0

A lightweight, independently bootable 32-bit x86 teaching operating system for a university Operating Systems course. ZoeOS runs in QEMU with its own bootloader, kernel, VGA/keyboard drivers, interactive shell, and in-memory file system.

Inspired by Nick Blundell’s *Writing a Simple Operating System — from Scratch*.

## Features

- Bootloader: real mode → GDT → protected mode → C kernel
- VGA text-mode screen driver (print, scroll, clear, cursor)
- Polling keyboard driver (letters, digits, Shift, Enter, Backspace)
- Interactive shell with prompt `ZoeOS>`
- In-memory file system with path support (`docs/report.txt`)
- Ten shell commands: `list`, `create`, `mkdir`, `rename`, `move`, `delete`, `read`, `write`, `help`, `clear`

## Project Layout

```text
ZoeOS-v1.0/
├── boot/           # Boot sector, GDT, disk load, mode switch
├── kernel/         # Kernel entry (ASM) and kmain (C)
├── drivers/        # VGA screen, keyboard, I/O ports
├── fs/             # In-memory file system
├── shell/          # Command parser and shell loop
├── lib/            # Freestanding string/memory helpers
├── scripts/        # Automated QEMU demo / screenshots
├── screenshots/    # Captured QEMU screenshots
├── report/         # One-page project report
├── build/          # Generated virtual disk image (gitignored)
├── linker.ld
└── Makefile
```

## Dependencies (macOS)

Tested on Apple Silicon with Homebrew:

```bash
brew install nasm qemu llvm lld
```

The Makefile uses:

- `nasm` — assemble bootloader and kernel entry
- `clang -target i386-elf` — freestanding C (no host libc)
- `ld.lld` / `llvm-objcopy` — link and extract the raw kernel binary
- `qemu-system-i386` — run the OS

Optional (for `make demo` PNG conversion):

```bash
pip3 install pillow
```

## Build

```bash
make
```

This produces a **virtual** disk image only:

- `build/os-image.bin`

The build never writes to physical disks.

## Run

```bash
make run
```

Equivalent:

```bash
qemu-system-i386 \
  -drive format=raw,file=build/os-image.bin,if=ide,media=disk \
  -boot c -m 32M
```

Click the QEMU window, then type commands at `ZoeOS>`.

Other targets:

```bash
make clean    # remove build/
make count    # count source lines
make demo     # automated command demo + screenshots
```

## Command Examples

```text
ZoeOS> help
ZoeOS> list
ZoeOS> create homework.txt
ZoeOS> write homework.txt My OS project
ZoeOS> rename homework.txt report.txt
ZoeOS> move report.txt docs
ZoeOS> list docs
ZoeOS> read docs/report.txt
ZoeOS> delete docs/report.txt
ZoeOS> clear
```

Path syntax: bare names under root, or `dir/name` (and nested paths).

## Architecture (brief)

1. BIOS loads the 512-byte boot sector.
2. Bootloader loads the kernel with BIOS extended disk reads (LBA).
3. GDT is installed; CPU switches to 32-bit protected mode.
4. `kernel_entry.asm` clears BSS and calls `kmain`.
5. Drivers and the RAM file system initialize; the shell starts.

## Screenshots

See `screenshots/`:

| File | Contents |
|------|----------|
| `01_boot.png` | Welcome banner and prompt |
| `02_help_list.png` | `help` and `list` |
| `03_create_mkdir.png` | File/directory creation |
| `04_write_read.png` | Write and read |
| `05_rename_move.png` | Rename and move |
| `06_delete_errors.png` | Delete and error handling |
| `07_clear_list.png` | Clear then list |

## Known Limitations

- File system is entirely in RAM; contents are lost on reboot
- No multitasking, networking, users, or virtual memory
- Keyboard input is polling-based (no IRQs)
- Intended for QEMU / coursework, not bare-metal deployment

## Safety

ZoeOS development and `make run` operate only on the virtual image under `build/`. Do not point QEMU at a physical disk device.
