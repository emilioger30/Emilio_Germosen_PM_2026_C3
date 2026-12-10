==============================================================================
 PING PONG - PDCurses
==============================================================================
 Juego de ping pong para dos jugadores o contra la IA, ejecutado en una
 consola de Windows y escrito integramente en C con PDCurses.

 Plataforma : Windows 10 / 11
 Lenguaje   : C (C11)
 Compilador : GCC de MinGW (el incluido con Code::Blocks)
 Biblioteca : PDCurses 3.9, puerto wincon
 Interfaz   : consola / terminal (TUI)
==============================================================================


1. CONTENIDO DEL PROYECTO
------------------------------------------------------------------------------
 PingPong/
 |-- PingPong.cbp          Proyecto de Code::Blocks (target Release).
 |-- README.txt            Este archivo.
 |-- records/
 |   `-- records.txt       Marcador historico persistente.
 `-- src/
     `-- pong.c            Codigo fuente completo del juego.

 El juego cabe en un solo archivo fuente organizado por secciones:
 constantes, tipos, utilidades, PDCurses, records, dibujo, logica, IA,
 pausa, menu, victoria y main. No requiere recursos externos ni imagenes.

 La carpeta bin/ y obj/ se crean automaticamente al compilar con
 Code::Blocks. El ejecutable final es bin\PingPong.exe.


2. REQUISITOS
------------------------------------------------------------------------------
 - Windows 10 u 11 (consola clasica, Windows Terminal o ConEmu).
 - Code::Blocks con el compilador GNU GCC de MinGW.
   Se recomienda la version que incluye MinGW (codeblocks-20.03mingw-setup
   o posterior). El proyecto se probo con GCC 14.2.0.
 - PDCurses 3.9 compilado para el puerto wincon. Se explica abajo.

 IMPORTANTE: la consola debe tener al menos 80 columnas x 24 filas.
 Se recomienda 100 x 30 o mas. El juego avisa y espera si la ventana es
 demasiado pequena. Puedes redimensionarla en cualquier momento.


3. INSTALACION DE PDCURSES (UNA SOLA VEZ)
------------------------------------------------------------------------------
 PDCurses no viene con Code::Blocks. Hay que descargarlo y compilarlo con
 el mismo MinGW que usara el proyecto.

 3.1. Descargar el codigo fuente
 --------------------------------
 Opcion A (pagina oficial):
     https://github.com/wmcbrine/PDCurses
     Entrar en Releases y descargar la version 3.9 (Source code ZIP).

 Opcion B (descarga directa del tag 3.9):
     https://codeload.github.com/wmcbrine/PDCurses/zip/refs/tags/3.9

 3.2. Descomprimir en una ruta fija
 -----------------------------------
 Descomprime el ZIP y mueve el CONTENIDO de la carpeta PDCurses-3.9 a:
     C:\PDCurses

 La estructura debe quedar asi:
     C:\PDCurses\curses.h
     C:\PDCurses\curses.h.in        (opcional)
     C:\PDCurses\wincon\
     C:\PDCurses\wincon\Makefile
     ...

 Si prefieres otra ruta, por ejemplo D:\Librerias\PDCurses, funciona
 igual; solo tendras que ajustar las rutas del proyecto y del comando GCC
 que aparecen mas abajo.

 3.3. Comprobar que MinGW esta disponible
 -----------------------------------------
 Abre una consola de comandos (cmd) y ejecuta:
     gcc --version
     mingw32-make --version

 Si no se reconocen, agrega al PATH la carpeta bin de MinGW. En una
 instalacion tipica de Code::Blocks es:
     C:\Program Files\CodeBlocks\MinGW\bin
 Puedes hacerlo temporalmente en la sesion actual de cmd con:
     set PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%

 3.4. Compilar PDCurses (wincon)
 --------------------------------
 En la misma consola:
     cd /d C:\PDCurses\wincon
     mingw32-make

 Al terminar debe existir:
     C:\PDCurses\wincon\pdcurses.a

 Notas:
 - El archivo se llama pdcurses.a, NO libpdcurses.a. Por eso el proyecto
   enlaza con -l:pdcurses.a.
 - Si mingw32-make no esta en el PATH, usa la ruta completa, por ejemplo:
       "C:\Program Files\CodeBlocks\MinGW\bin\mingw32-make.exe"
 - Si aparece un error de compilacion, borra los archivos .o de
   C:\PDCurses\wincon y vuelve a ejecutar mingw32-make.
 - Para limpiar la compilacion: mingw32-make clean


4. ABRIR Y COMPILAR EN CODE::BLOCKS
------------------------------------------------------------------------------
 4.1. Abrir el proyecto
 ----------------------
     File > Open... > C:\Users\germo\PingPong\PingPong.cbp

 4.2. Comprobar el compilador
 ----------------------------
     Settings > Compiler... > Selected compiler: GNU GCC Compiler
     Toolchain executables: debe apuntar a la carpeta MinGW de Code::Blocks.

 4.3. Compilar y ejecutar
 ------------------------
     Build > Build (Ctrl+F9)       compila el target Release
     Build > Run   (Ctrl+F10)      ejecuta bin\PingPong.exe
     Build > Build and run (F9)    compila y ejecuta

 El proyecto ya trae configurado:
     Compilador : -std=c11 -Wall -Wextra -Wpedantic -O2
     Include    : C:/PDCurses
     Linker     : -static -l:pdcurses.a
     Librerias  : C:/PDCurses/wincon
     Salida     : bin\PingPong.exe
     Objetos    : obj\Release

 4.4. Si instalaste PDCurses en otra ruta
 -----------------------------------------
 En Code::Blocks:
     Project > Build options... > pestana Release
     > Search directories > Compiler : cambia C:/PDCurses
     > Search directories > Linker   : cambia C:/PDCurses/wincon
     > Linker settings               : conserva -l:pdcurses.a y -static

 Tambien puedes editar PingPong.cbp con un editor de texto y reemplazar
 C:/PDCurses por tu ruta.

 4.5. Enlace estatico
 --------------------
 -static y pdcurses.a producen un ejecutable que NO necesita ninguna DLL
 de PDCurses en tiempo de ejecucion. Puedes copiar bin\PingPong.exe a otra
 maquina Windows y funcionara (siempre que la consola soporte color).


5. COMPILACION MANUAL CON GCC
------------------------------------------------------------------------------
 Desde la carpeta raiz del proyecto (C:\Users\germo\PingPong):

     gcc -std=c11 -Wall -Wextra -Wpedantic -O2 ^
         -IC:\PDCurses ^
         src\pong.c ^
         -LC:\PDCurses\wincon -l:pdcurses.a -static ^
         -o PingPong.exe

 En una sola linea:
     gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -IC:\PDCurses src\pong.c -LC:\PDCurses\wincon -l:pdcurses.a -static -o PingPong.exe

 Ejecutar:
     PingPong.exe

 Si tu PDCurses esta en otra ruta, cambia -IC:\PDCurses y
 -LC:\PDCurses\wincon. Si renombraste pdcurses.a a libpdcurses.a, puedes
 usar -lpdcurses en lugar de -l:pdcurses.a.


6. CONTROLES
------------------------------------------------------------------------------
 Menu principal
     Flechas arriba/abajo o W/S   Navegar
     ENTER o ESPACIO              Elegir
     1..5                         Acceso directo a cada opcion
     ESC                          Salir del programa

 Durante la partida
     W / S                        Mover pala del Jugador 1 (izquierda)
     O / L                        Mover pala del Jugador 2 (derecha, modo 1v1)
     P o ESC                      Pausa
     (No hace falta pulsar ENTER: el movimiento es en tiempo real.)

 Pantalla de pausa
     P / ENTER / ESPACIO          Continuar
     R                            Reiniciar la partida actual
     M                            Volver al menu principal
     ESC                          Salir del programa

 Pantalla de victoria
     ENTER / R                    Revancha (misma modalidad y dificultad)
     M / ESC                      Volver al menu principal

 Pantalla de records / dificultad
     Flechas o W/S                Navegar (dificultad)
     ENTER / ESPACIO              Aceptar o volver
     1 / 2 / 3                    Elegir dificultad directamente
     ESC                          Cancelar o volver

 Ninguna tecla de juego requiere confirmacion con ENTER.


7. MODOS DE JUEGO Y REGLAS
------------------------------------------------------------------------------
 - 1 VS 1: dos jugadores en el mismo teclado.
 - JUGADOR VS IA: el jugador controla la pala izquierda y la IA la derecha.

 Reglas:
 - Gana quien llegue primero a 10 puntos.
 - Un punto se anota cuando el balon cruza completamente el borde lateral.
 - Tras cada punto el balon se reinicia en el centro y se sirve hacia el
   jugador que concedio el punto, con una breve pausa ("SAQUE").
 - La velocidad del balon aumenta con cada golpe de pala, hasta un limite.
 - El angulo de rebote depende del punto de impacto en la pala.
 - Las colisiones usan barrido temporal (swept collision), por lo que el
   balon no atraviesa las palas a alta velocidad.
 - La fisica usa pasos fijos de 1/240 s y el dibujo se limita a ~60 FPS.


8. DIFICULTAD DE LA IA
------------------------------------------------------------------------------
 La dificultad se elige en el menu principal y se aplica al siguiente
 combate contra la IA. Hay tres perfiles:

     FACIL    Reaccion lenta, errores amplios y despistes frecuentes.
     NORMAL   Precision y velocidad equilibradas.
     DIFICIL  Reaccion rapida, buena anticipacion y errores minimos.

 La IA calcula la trayectoria futura del balon, rebota su prediccion en las
 paredes y aplica un margen de error. Nunca sale de los limites de la pista.


9. ARCHIVO DE RECORDS
------------------------------------------------------------------------------
 Ruta normal:
     records\records.txt

 El programa busca el archivo en este orden:
     1. records\records.txt relativo al directorio de trabajo actual.
     2. <carpeta del exe>\records\records.txt.
     3. <carpeta del exe>\..\records\records.txt.
 Esto permite ejecutar desde la raiz del proyecto o desde bin\.

 Formato (texto plano, clave=valor):
     # PingPong records v1
     pvp_p1_wins=0
     pvp_p2_wins=0
     human_vs_ai_wins=0
     ai_wins=0
     matches_played=0
     total_points_p1=0
     total_points_p2=0

 Significado:
     pvp_p1_wins        Victorias del Jugador 1 en modo 1 VS 1.
     pvp_p2_wins        Victorias del Jugador 2 en modo 1 VS 1.
     human_vs_ai_wins   Victorias del jugador humano contra la IA.
     ai_wins            Victorias de la IA.
     matches_played     Partidas terminadas.
     total_points_p1    Puntos totales anotados por el lado izquierdo.
     total_points_p2    Puntos totales anotados por el lado derecho.

 Los records se actualizan solo al terminar una partida. El guardado es
 seguro: escribe primero un archivo .tmp, lo cierra y luego reemplaza el
 original. Si el reemplazo falla, intenta la escritura directa. Los valores
 invalidos o negativos se normalizan al cargar. Puedes borrar el archivo o
 poner todos los valores a 0 para reiniciar las estadisticas.

 La pantalla "VER RECORD DE VICTORIAS" y el menu principal muestran estas
 estadisticas.


10. ASPECTOS TECNICOS Y ESTRUCTURA
------------------------------------------------------------------------------
 - Campo logico normalizado de 1000 x 600 unidades, independiente del
   tamano real de la consola. La conversion a filas/columnas se hace al
   dibujar, por lo que el juego se adapta a distintos tamanos.
 - Tres ventanas PDCurses: cabecera (marcador), campo y pie (ayuda).
 - Doble buffer de PDCurses (wnoutrefresh + doupdate) para reducir parpadeo.
 - Entrada de juego mediante GetAsyncKeyState, lo que permite pulsaciones
   suaves y simultaneas sin esperar a los eventos de consola.
 - Entrada de menu/pausa mediante getch con timeout, sin bucles activos.
 - Reloj de alta resolucion (QueryPerformanceCounter) y napms para un
   ritmo estable sin consumir CPU innecesariamente.
 - Redimensionado en caliente con is_termresized/resize_term; si la ventana
   es menor de 80x24 se muestra un aviso.
 - Limpieza garantizada de ventanas, colores y modo terminal al salir.
 - Codigo en C11, sin C++, SDL, SFML, OpenGL ni ncurses.

 Funciones principales de pong.c:
     init_pdcurses, init_colors, shutdown_pdcurses, sync_terminal_size
     init_records_path, load_records, save_records, update_records
     show_main_menu, show_difficulty_screen, show_records_screen
     init_game, reset_ball, launch_ball, update_paddles, update_ai
     update_ball, handle_wall_collision, handle_paddle_collision
     award_point, game_update, run_match, handle_pause
     show_victory_screen, draw_game y sus funciones de dibujo, main


11. SOLUCION DE PROBLEMAS
------------------------------------------------------------------------------
 "curses.h: No such file or directory"
     - PDCurses no esta en C:\PDCurses o la ruta include del proyecto es
       incorrecta. Comprueba que exista C:\PDCurses\curses.h.
     - En Code::Blocks revisa Project > Build options > Search directories.

 "cannot find -l:pdcurses.a" o "cannot find -lpdcurses"
     - No existe C:\PDCurses\wincon\pdcurses.a. Compila PDCurses con
       mingw32-make dentro de wincon.
     - Verifica la ruta de librerias y que el archivo se llame exactamente
       pdcurses.a. Si lo renombraste a libpdcurses.a, usa -lpdcurses.

 "undefined reference to ..." en funciones de PDCurses
     - La libreria no se enlazo o se compilo con otro compilador/arquitectura.
       Recompila PDCurses con el mismo MinGW de 64 bits que usa el proyecto
       y vuelve a enlazar con -l:pdcurses.a -static.
     - Comprueba que no se este mezclando una instalacion de 32 bits con un
       GCC de 64 bits.

 La consola no muestra colores
     - Usa Windows Terminal, la consola clasica de Windows 10/11 o ConEmu.
       Evita terminales que no expongan atributos de color a PDCurses.

 "VENTANA DEMASIADO PEQUENA"
     - Amplia la ventana a por lo menos 80x24. Se recomienda 100x30.
     - En la consola clasica: clic derecho en la barra de titulo >
       Propiedades > Diseno, y ajusta el tamano de ventana.
     - Si usas Windows Terminal, reduce el tamano de fuente o maximiza.

 El juego va demasiado rapido o lento
     - El bucle usa un paso de fisica fijo y limita el tiempo por fotograma.
       Evita ejecutar dentro de maquinas virtuales muy lentas o con la
       consola bloqueada; el juego se recupera solo.

 No se guardan los records
     - Comprueba que la carpeta records exista o que el usuario tenga
       permisos de escritura en el directorio del juego. El juego intenta
       crearla automaticamente.
     - Si ejecutas desde una carpeta protegida (por ejemplo Archivos de
       programa), mueve el proyecto o el ejecutable a una carpeta de usuario.


12. COMPROBACION RAPIDA
------------------------------------------------------------------------------
 1. Compila PDCurses en C:\PDCurses\wincon.
 2. Abre PingPong.cbp en Code::Blocks.
 3. Pulsa F9.
 4. En el menu elige "JUGAR 1 VS 1" y mueve las palas con W/S y O/L.
 5. Prueba P para pausar, R para reiniciar y M para volver al menu.
 6. Juega una partida completa, comprueba la pantalla de victoria y verifica
    que records\records.txt cambia.
 7. Prueba "JUGAR CONTRA LA IA" con las tres dificultades.

==============================================================================
 Fin del README
==============================================================================
