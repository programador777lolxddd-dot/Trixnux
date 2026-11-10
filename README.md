# Trixnux v0.5.2

Código fuente de un kernel experimental x86 de 32 bits escrito en C y Assembly.

## Contenido

- `kernel.c`: núcleo x86 de 32 bits, shell, interrupciones, memoria, PCI, AHCI, RTL8139 y demostración 3D por software.
- `boot.asm`: entrada Multiboot y pila de arranque.
- `cpu.asm`: GDT, TSS, IDT y manejadores de interrupciones.
- `font8x8.h`: fuente para texto en framebuffer. La versión v0.5.2 corrige el orden de bits en el dibujo de caracteres.
- `user.asm`: programa experimental de prueba en ring 3.
- `linker.ld`: script de enlazado.
- `Makefile`: reglas para compilar y preparar la ISO con GRUB.
- `.gitlab-ci.yml`: generación automática de `trixnux.iso`.

## Compilación

Con GCC para i386, NASM, GNU Make, GRUB y xorriso:

```sh
make
```

Para probar con QEMU en una máquina virtual:

```sh
make run
```

O compila en GitLab CI y descarga `trixnux.iso` desde **Build > Pipelines > build_iso > Artifacts**. También puedes probarla en el emulador x86 del navegador v86.

## Estado

**Experimental.** Una versión anterior de Trixnux arrancó en v86 y llegó al shell. Cada revisión necesita sus propias pruebas. La presencia de código para PCI, AHCI, RTL8139 y renderizado no implica que todas esas funciones estén listas ni sean seguras para equipos reales. Usa máquinas virtuales y discos de prueba.

La versión incluida en el archivo entregado por el autor se identifica como **v0.5.2**, aunque el repositorio anteriormente mostraba v0.6. Se conserva esa numeración como parte de esta revisión.

## Licencia

Apache License 2.0 — consulta [LICENSE](LICENSE).

Copyright 2026 Xevrion Dev.
