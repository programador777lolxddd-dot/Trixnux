CC=gcc
AS=nasm
CFLAGS=-m32 -ffreestanding -O2 -Wall -Wextra -fno-pie -fno-stack-protector \
       -fno-omit-frame-pointer -fno-asynchronous-unwind-tables -fno-builtin
LDFLAGS=-m32 -T linker.ld -nostdlib -no-pie -Wl,--build-id=none

all: trixnux.iso

boot.o: boot.asm
	$(AS) -f elf32 $< -o $@
cpu.o: cpu.asm
	$(AS) -f elf32 $< -o $@
kernel.o: kernel.c font8x8.h
	$(CC) $(CFLAGS) -c $< -o $@
user.bin: user.asm
	$(AS) -f bin $< -o $@

trixnux.bin: boot.o cpu.o kernel.o linker.ld
	$(CC) $(LDFLAGS) -o $@ boot.o cpu.o kernel.o

trixnux.iso: trixnux.bin user.bin
	mkdir -p iso/boot/grub
	cp trixnux.bin iso/boot/
	cp user.bin    iso/boot/
	printf 'set timeout=0\nset default=0\nmenuentry "Trixnux" {\n  multiboot /boot/trixnux.bin\n  module /boot/user.bin\n}\n' > iso/boot/grub/grub.cfg
	grub-mkrescue -o trixnux.iso iso 2>/dev/null

disk.img:
	qemu-img create -f raw disk.img 16M

run: trixnux.iso disk.img
	qemu-system-i386 \
	  -cdrom trixnux.iso \
	  -drive file=disk.img,format=raw,if=none,id=d0 \
	  -device ahci,id=ahci \
	  -device ide-hd,drive=d0,bus=ahci.0 \
	  -netdev user,id=n0 \
	  -device rtl8139,netdev=n0 \
	  -vga std

clean:
	rm -f *.o *.bin *.iso && rm -rf iso

.PHONY: all run clean
