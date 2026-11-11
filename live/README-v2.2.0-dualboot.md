# Trixnux v2.2.0 para v86 — Dual boot

**Dos arranques distintos, identificados de forma explícita:**

1. **Trixnux OS (kernel propio C/ASM, SIN Linux)**: inicia el kernel original `trixnux.bin`, sin Qt ni Linux. Esta es la ruta nativa de Trixnux y mantiene el código del proyecto.
2. **Trixnux UI QML (modo compatible Linux)**: inicia escritorio Qt Quick/QML sobre kernel Linux i386. No es todavía un puerto de Qt al kernel Trixnux.

Correcciones al modo QML: se intenta cargar PS/2 (psmouse, mousedev, evdev), se inicia udev, se añaden controladores de mouse para Xorg y se asigna cursor left_ptr.

**Aún no está garantizado** que v86 muestre el cursor: debe comprobarse el estado `Mouse: Yes` al iniciar la interfaz. Si sigue indicando No, revisar el registro de la consola serie y los mensajes de `/dev/input/mice`.

La compatibilidad de Qt con el kernel nativo de Trixnux requerirá portar/implementar memoria virtual, gestión de procesos, controladores, archivos, APIs POSIX o equivalentes y componentes de Qt. Cambiar el nombre del kernel Linux no sustituye ese trabajo.
