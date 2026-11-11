# Trixnux UI QML 2.1.0 — ISO i386 para v86

Edición Linux Live de 32 bits, independiente de la ISO de Trixnux kernel original y de la edición QML amd64.

- Kernel de Debian GNU/Linux 12 i386 (686 sin PAE).
- Interfaz Qt Quick 6 + PyQt6 sobre Xorg/VESA.
- Terminal, archivos, editor, ajustes y pantalla de redes.
- No instala nada en el disco, ejecuta todo desde memoria en modo Live.
- Utiliza GRUB BIOS, ISO híbrida.
- Recomendado para v86: CD image, RAM 1024 MB o más, VRAM 32 MB.

## Compilación

GitLab CI usa el contenedor `i386/debian:bookworm`, no el contenedor amd64. Construye el initramfs sin chroot ni privilegios especiales y empaqueta la ISO con grub-mkrescue.

## Limitaciones

- Esta edición usa un **kernel Linux i386**, no el kernel propio de Trixnux.
- El Wi-Fi virtual depende de la tarjeta emulada, de v86 y de NetworkManager. No es un controlador de Wi-Fi propio.
- Qt Quick puede rendir lentamente en v86. Al usar VESA sin aceleración 3D, se emplea renderizado de software.
- Una compilación correcta no garantiza que el navegador pueda dibujar el escritorio; hay que probar el arranque en v86.
