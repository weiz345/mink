# Minimal Kernel

A simple, minimal kernel that prints "Hello World" to the screen.

## Files

- `boot.asm` - Multiboot-compliant bootloader and entry point
- `kernel.c` - Main kernel code that prints to VGA text buffer
- `linker.ld` - Linker script
- `Makefile` - Build system

## Requirements

Install dependencies:
```bash
sudo apt-get install nasm gcc qemu-system-x86 grub-pc-bin xorriso
```

## Build and Run

```bash
make
make run
```

Or build an ISO:
```bash
make iso
make run-iso
```

## What It Does

- Boots using Multiboot protocol (QEMU supports this)
- Clears the VGA text buffer
- Prints "Hello World from Minimal Kernel!" in the center of the screen
- Loops forever using HLT instruction

## Exit QEMU

Press `Ctrl+Alt+G` to release the mouse, then `Ctrl+C` in the terminal or close the QEMU window.

