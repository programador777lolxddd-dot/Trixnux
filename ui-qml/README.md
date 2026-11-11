# Trixnux UI en QML (Qt Quick 6)

Esta carpeta contiene el prototipo de escritorio **nativo** en QML de Trixnux UI. Se añade sin tocar `kernel.c`, los ficheros ASM ni el cargador de arranque.

- Interfaz: ventanas arrastrables, terminal de demostración, archivos virtuales, ajustes y reloj.
- Requisitos: Qt >= 6.5 (Qt Quick / Quick Controls 2), CMake y compilador C++17.
- Compilar desde la raíz del repositorio:

```sh
cmake -S ui-qml -B ui-qml/build
cmake --build ui-qml/build
./ui-qml/build/trixnux-ui
```

**Nota:** QML no corre directamente en un kernel bare-metal ni en un navegador. Esta aplicación funciona sobre Fedora u otro sistema con Qt. El sitio de Vercel sigue usando HTML/JavaScript. La terminal y el explorador son demostrativos; no ejecutan comandos ni manipulan archivos reales.
