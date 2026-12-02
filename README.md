<div align="center">

<img width="100%" alt="Trixnux — Kernel x86" src="https://capsule-render.vercel.app/api?type=waving&color=0:0f172a,50:1d4ed8,100:06b6d4&height=220&section=header&text=Trixnux&fontSize=76&fontColor=ffffff&animation=fadeIn&desc=Kernel%20x86%20%7C%200.7.4&descSize=18&descAlignY=72"/>

**Un kernel experimental escrito desde cero en C y Assembly.**

![Versión](https://img.shields.io/badge/VERSIÓN-0.7.4-2563eb?style=for-the-badge)
![Arquitectura](https://img.shields.io/badge/x86-32%20bits-0891b2?style=for-the-badge)
![Estado](https://img.shields.io/badge/ESTADO-Experimental-f59e0b?style=for-the-badge)

![C](https://img.shields.io/badge/C-00599C?style=flat-square&logo=c&logoColor=white)
![Assembly](https://img.shields.io/badge/Assembly-334155?style=flat-square)
![Make](https://img.shields.io/badge/GNU-Make-a42e2b?style=flat-square)
![GitHub stars](https://img.shields.io/github/stars/programador777lolxddd-dot/Trixnux?style=flat-square&color=2563eb)
![GitHub forks](https://img.shields.io/github/forks/programador777lolxddd-dot/Trixnux?style=flat-square&color=0891b2)

[Características](#-características) · [Estructura](#-estructura) · [Compilación](#-compilación) · [Estado](#-estado)

</div>

---

## 🌐 Acerca de Trixnux

Trixnux es un kernel experimental para la arquitectura x86 de 32 bits. Integra gestión de memoria, interrupciones, ejecución en espacio de usuario y gráficos por software.

## ⚡ Características

| Subsistema | Capacidades |
| :--- | :--- |
| 🧠 **Memoria** | Paginación, gestión de memoria física y mapa Multiboot |
| ⚙️ **CPU** | IDT, GDT, TSS e interrupciones |
| 🛡️ **Userland** | Ring 3, 64 KB y validación de memoria en syscalls |
| 💾 **Hardware** | Infraestructura PCI, AHCI y RTL8139 |
| 🎨 **Gráficos** | Renderizado 3D por software, texturas, Phong y doble búfer |
| 🔄 **Recuperación** | Liberación de memoria de usuario y manejo de errores de carga |

## 📂 Estructura

```text
Trixnux/
├── kernel.c       # Núcleo principal
├── boot.asm       # Entrada Multiboot
├── cpu.asm        # CPU e interrupciones
├── user.asm       # Programa de usuario
├── font8x8.h      # Fuente gráfica
├── linker.ld      # Configuración del enlazador
├── Makefile       # Sistema de compilación
└── README.md
```

## 🛠️ Compilación

**Requisitos**

| Herramienta | Función |
| :--- | :--- |
| GCC con soporte i386 | Compilar C con `-m32` |
| NASM | Ensamblar código x86 |
| GNU Make | Automatizar la compilación |
| GRUB y xorriso | Generar la ISO |
| QEMU | Ejecutar pruebas virtuales |

**1. Compilar**

```bash
make
```

**2. Ejecutar en una máquina virtual**

```bash
make run
```

## 📊 Estado

![Versión actual](https://img.shields.io/badge/Versión%20actual-0.7.4-2563eb?style=flat-square)

- [x] Compilación del núcleo a objeto i386 (con advertencias).
- [ ] Validación de compatibilidad de los componentes auxiliares procedentes de v0.5.2.
- [ ] Generación y verificación de la ISO.
- [ ] Validación del arranque completo.

> [!NOTE]
> Trixnux es experimental. Se recomienda probarlo en máquinas virtuales, no en equipos de uso diario.

---

<div align="center">

**Trixnux · 0.7.4 · x86 · C / Assembly**

[Repositorio](https://github.com/programador777lolxddd-dot/Trixnux) · [Issues](https://github.com/programador777lolxddd-dot/Trixnux/issues) · [Commits](https://github.com/programador777lolxddd-dot/Trixnux/commits/main/)

<img width="100%" alt="" src="https://capsule-render.vercel.app/api?type=waving&color=0:0f172a,50:1d4ed8,100:06b6d4&height=100&section=footer"/>

</div>


## Wi-Fi experimental
PCI detection and MT7921 firmware packaging only; radio initialization and network connectivity are not implemented.
