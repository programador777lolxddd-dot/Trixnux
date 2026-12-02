# Trixnux v0.7.2 — fuentes recuperadas

Este ZIP se ha reconstruido a partir de fuentes proporcionadas previamente por el autor.

- `kernel.c`: recuperado de `Texto pegado(20261110-162658).txt`, identificado explícitamente como **Trixnux v0.7.2 (Final Release Candidate)**.
- `boot.asm`, `cpu.asm`, `font8x8.h`, `user.asm`, `linker.ld`, `Makefile`: recuperados del paquete aportado `trixnux(10).zip`, que estaba identificado como **v0.5.2**.

**Aviso importante:** No es una copia comprobada del ZIP original v0.7.2: para los archivos auxiliares solo fue posible recuperar los de v0.5.2. No se alteró el código del kernel 0.7.2; la compilación completa y el arranque requieren validación.

## Archivos

- `kernel.c`: núcleo x86 32 bits (paging, PCI, AHCI, RTL8139, 3D por software, etc.).
- `boot.asm`: entrada Multiboot.
- `cpu.asm`: GDT/TSS/IDT, ISR e infraestructura de interrupciones.
- `user.asm`: binario de prueba de ring 3.
- `font8x8.h`: fuente del framebuffer.
- `linker.ld`: disposición de memoria del ejecutable.
- `Makefile`: compilación y creación de ISO con GRUB.

## Compilación

Requisitos: GCC con soporte `-m32`, GNU Make, NASM, GRUB `grub-mkrescue`, utilidades ISO, QEMU para pruebas.

    make
    make run

## Verificación realizada

`kernel.c` compila a objeto i386 usando las opciones de `Makefile`, con advertencias pero sin errores. No fue posible generar ni arrancar la ISO en este entorno por falta de NASM, GRUB y QEMU. Debes comprobar la compatibilidad del resto de archivos en tu entorno antes de considerar la versión lista.
