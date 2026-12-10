@echo off
setlocal

REM Ajusta esta ruta a tu instalacion de PDCurses
set PDCURSES_DIR=C:\pdcurses

if not exist build mkdir build

echo Compilando juego...
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc -I%PDCURSES_DIR% -I%PDCURSES_DIR%\wincon -L%PDCURSES_DIR%\wincon -o build\ajedrez.exe ^
  src\main.c src\board.c src\pieces.c src\moves.c src\game.c src\ai.c src\history.c src\interface.c -lpdcurses
if errorlevel 1 (
  echo Error compilando el juego.
  exit /b 1
)

echo Compilando pruebas...
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc -o build\tests.exe ^
  tests\test_main.c src\board.c src\pieces.c src\moves.c src\history.c src\game.c src\ai.c
if errorlevel 1 (
  echo Error compilando pruebas.
  exit /b 1
)

echo.
echo Compilacion completada.
echo Ejecutable: build\ajedrez.exe
echo Pruebas:    build\tests.exe
endlocal
