SISTEMA DE GESTION DE PRESTAMOS PARA VEHICULOS
Proyecto preparado para Code::Blocks (GCC/MinGW)

1. COMO ABRIR
- Extrae la carpeta completa del ZIP.
- Abre Code::Blocks.
- Selecciona File > Open.
- Abre el archivo SistemaPrestamos.cbp.
- En la barra superior selecciona el objetivo Debug.
- Pulsa Build and Run (F9).

2. REQUISITOS
- Code::Blocks con compilador GCC/MinGW instalado.
- No necesita instalar cJSON ni ninguna biblioteca externa adicional.
- El proyecto enlaza la biblioteca matematica del compilador (-lm).

3. ESTRUCTURA
- include/: archivos de cabecera (.h).
- src/: codigo fuente (.c).
- data/: archivos de datos que crea el programa al guardar.
- SistemaPrestamos.cbp: proyecto de Code::Blocks.

4. ALMACENAMIENTO
Los datos se guardan automaticamente al salir desde la opcion 8, en archivos .dat dentro de data/.
Tambien se guardan los cambios al registrar vehiculos, clientes, prestamos y pagos.
Los archivos .dat son binarios y estan pensados para ser usados con esta version del programa.
No borres la carpeta data si quieres conservar los registros.

5. NOTAS IMPORTANTES
- El saldo del prestamo se maneja como el total pendiente de las cuotas (capital mas intereses), no como capital insoluto.
- Los abonos extraordinarios reducen las cuotas futuras empezando por las mas lejanas.
- Si tienes datos antiguos en formato JSON, haz una copia antes de usar esta version: esta entrega utiliza archivos .dat y no importa automaticamente los JSON anteriores.

6. COMPILACION MANUAL (opcional)
Desde la carpeta del proyecto:
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/*.c -lm -o SistemaPrestamos.exe
