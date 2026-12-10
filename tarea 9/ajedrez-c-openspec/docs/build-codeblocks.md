# Compilación en Code::Blocks (Windows + MinGW + PDCurses)

## 1. Requisitos previos

- Code::Blocks con MinGW (o MinGW-w64 instalado y configurado en Code::Blocks).
- Código fuente de PDCurses (https://github.com/wmcbrine/PDCurses).

## 2. Compilar PDCurses (wincon)

1. Abre una terminal de MinGW en la carpeta de PDCurses:
   ```bat
   cd C:\pdcurses\wincon
   mingw32-make -f Makefile
   ```
2. Verifica que se generó `pdcurses.a` (o similar) en `wincon`.

> Si usas otro directorio, ajusta las rutas en los pasos siguientes.

## 3. Abrir el proyecto

1. Abre Code::Blocks.
2. `File > Open...` y selecciona `ajedrez.cbp`.
3. Verifica que los archivos de `src/` aparecen en el proyecto.

## 4. Configurar rutas de PDCurses

Ve a `Project > Build options...` y selecciona el proyecto (o ambos targets Debug/Release).

### Compiler (Search directories > Compiler)
Agregar la carpeta donde está `curses.h`, por ejemplo:
- `C:\pdcurses`
- `C:\pdcurses\wincon` (según la distribución)

### Linker (Search directories > Linker)
Agregar la carpeta donde está la librería:
- `C:\pdcurses\wincon`
- `C:\pdcurses\lib` (si aplica)

### Linker settings
Asegurar que se enlaza la librería:
- `pdcurses` (Code::Blocks la convierte a `-lpdcurses`)

## 5. Opciones de compilador recomendadas

En `Compiler settings > Other compiler options`:
- `-std=c11`
- `-Wall`
- `-Wextra`
- `-pedantic`

(El `.cbp` incluido ya propone estas opciones.)

## 6. Compilar y ejecutar

- `Build > Build` (Ctrl+F9)
- `Build > Run` (Ctrl+F10)

El ejecutable se generará en:
- `bin/Debug/ajedrez.exe` o
- `bin/Release/ajedrez.exe`

## 7. Problemas comunes

### `curses.h: No such file or directory`
Falta la ruta del header en *Search directories > Compiler*.

### `undefined reference to ...` (funciones de curses)
Falta la ruta de la librería en *Search directories > Linker* o falta `pdcurses` en *Linker settings*.

### La consola no muestra colores correctamente
Asegúrate de ejecutar en una consola de Windows estándar y con tamaño suficiente (recomendado 100x30 o más).

### Compila pero no abre bien en Code::Blocks
Ejecuta el `.exe` desde una consola (`cmd.exe`) en la carpeta del binario para ver mensajes.

## 8. Compilación de pruebas (opcional)

Las pruebas de lógica no usan PDCurses. Puedes crear un target de consola aparte en Code::Blocks o compilarlas manualmente:

```bat
gcc -std=c11 -Wall -Wextra -pedantic -Isrc -o build\tests.exe tests\test_main.c src\board.c src\pieces.c src\moves.c src\history.c src\game.c src\ai.c
build\tests.exe
```
