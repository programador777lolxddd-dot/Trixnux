<div align="center">

# Trixnux OS

**Un sistema operativo experimental con kernel propio, escrito desde cero en C y Assembly.**

![Version](https://img.shields.io/badge/version-0.7.2-2563eb?style=for-the-badge)
![Architecture](https://img.shields.io/badge/architecture-x86__32-475569?style=for-the-badge)
![Status](https://img.shields.io/badge/status-Release%20Candidate-orange?style=for-the-badge)

</div>

## Acerca de Trixnux

Trixnux es un proyecto de desarrollo de sistemas operativos centrado en la arquitectura x86 de 32 bits. Su núcleo integra gestión de memoria, interrupciones, ejecución en espacio de usuario y gráficos por software.

## Características

- Paginación, IDT, GDT y TSS.
- Espacio de usuario (ring 3) de 64 KB.
- Validación de memoria de usuario en llamadas al sistema.
- Infraestructura PCI, AHCI y RTL8139.
- Renderizado 3D por software con texturas, iluminación Phong y doble búfer.
- Gestión de memoria física y lectura del mapa de memoria Multiboot.
- Liberación de memoria de usuario y recuperación ante errores de carga.

## Estructura del proyecto

| Archivo | Descripción |
| --- | --- |
| `kernel.c` | Núcleo principal |
| `boot.asm` | Entrada Multiboot |
| `cpu.asm` | Inicialización de CPU e interrupciones |
| `user.asm` | Programa experimental de usuario |
| `font8x8.h` | Fuente gráfica |
| `linker.ld` | Configuración del enlazador |
| `Makefile` | Compilación y generación de ISO |

## Compilación

Requisitos: GCC con soporte i386 (`-m32`), GNU Make, NASM, GRUB y xorriso. Para las pruebas, QEMU.

```bash
make
```

### Ejecutar en una máquina virtual

```bash
make run
```

## Estado del desarrollo

**v0.7.2 — Final Release Candidate**

El núcleo se ha compilado a objeto i386 con advertencias, sin errores, según la verificación previa. Los componentes auxiliares proceden de v0.5.2 y su compatibilidad con el núcleo actual todavía requiere validación. La generación de la ISO y el arranque completo están pendientes de comprobar.

Trixnux es experimental; se recomienda probarlo en máquinas virtuales, no en equipos de uso diario.

---

<div align="center">

**Trixnux OS · x86 · C / Assembly**

</div>
