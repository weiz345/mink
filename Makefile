# Minimal kernel Makefile
ASM = nasm
CC = gcc
LD = ld

ASMFLAGS = -f elf32
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld

KERNEL = kernel.bin
ISO = kernel.iso

all: $(KERNEL)

$(KERNEL): boot.o kernel.o network.o
	$(LD) $(LDFLAGS) -o $(KERNEL) boot.o kernel.o network.o

boot.o: boot.asm
	$(ASM) $(ASMFLAGS) -o boot.o boot.asm

kernel.o: kernel.c network.h
	$(CC) $(CFLAGS) -c -o kernel.o kernel.c

network.o: network.c network.h
	$(CC) $(CFLAGS) -c -o network.o network.c

iso: $(KERNEL)
	mkdir -p iso/boot/grub
	cp $(KERNEL) iso/boot/
	echo 'set timeout=0' > iso/boot/grub/grub.cfg
	echo 'set default=0' >> iso/boot/grub/grub.cfg
	echo '' >> iso/boot/grub/grub.cfg
	echo 'menuentry "Minimal Kernel" {' >> iso/boot/grub/grub.cfg
	echo '  multiboot /boot/kernel.bin' >> iso/boot/grub/grub.cfg
	echo '  boot' >> iso/boot/grub/grub.cfg
	echo '}' >> iso/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) iso
	rm -rf iso

run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL)

run-net: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) \
		-netdev user,id=net0 \
		-device e1000,netdev=net0

run-iso: iso
	qemu-system-i386 -cdrom $(ISO)

clean:
	rm -f *.o $(KERNEL) $(ISO)
	rm -rf iso

