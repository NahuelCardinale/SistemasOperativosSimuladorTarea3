# Tarea 3 – Sistemas Operativos: Simulador de asignación de archivos en disco

Integrantes: _(completar)_

Simulador en C++17 de los métodos de asignación **contigua**, **enlazada** e **indexada**.

## Compilar (UNIX)

```bash
make
```
o bien:
```bash
g++ -Wall -Wextra -std=c++17 -o simulador simulador.cpp -lpthread
```

## Ejecutar

```bash
./simulador
```

El programa pide:

1. Tamaño del disco en MB.
2. Tamaño de bloque en KB. Debe dividir exactamente al disco.
3. Mecanismo: `1` contigua, `2` enlazada, `3` indexada.
4. Tamaño mínimo de archivo en KB.
5. Tamaño máximo de archivo en KB.

Si un valor no es válido, el programa vuelve a pedirlo. `Ctrl+C` termina la simulación y muestra las estadísticas.

Ejemplo rápido (1 MB, bloques de 4 KB, archivos de 10 a 60 KB; dura unos 70 s):
```bash
printf "1\n4\n1\n10\n60\n" | ./simulador   # contigua
printf "1\n4\n2\n10\n60\n" | ./simulador   # enlazada
printf "1\n4\n3\n10\n60\n" | ./simulador   # indexada
```

## Funcionamiento

**Disco.** Se divide en `N = disco / bloque` bloques. Por cada bloque se guarda:
- `dueno`: el archivo que lo usa, o -1 si está libre;
- `tipo`: datos o índice;
- `sig`: el puntero al siguiente bloque.

Cada archivo guarda la lista de sus bloques de datos y de sus bloques índice. Si el disco tiene 512 bloques o menos, cada 10 s se imprime un mapa: `.` es un bloque libre, cada letra es un archivo y `#` es un bloque índice.

**Asignación.** Un puntero ocupa 4 bytes.
- **Contigua:** necesita `⌈tamaño/B⌉` bloques seguidos y usa el primer hueco donde quepan (*first fit*).
- **Enlazada:** cada bloque reserva 4 bytes para el puntero al siguiente, así que se necesitan `⌈tamaño/(B−4)⌉` bloques, que pueden estar dispersos.
- **Indexada:** necesita `⌈tamaño/B⌉` bloques de datos más bloques índice. Cada bloque índice tiene `B/4` punteros. Si no alcanzan, los bloques índice se encadenan: cada uno guarda `B/4−1` punteros a datos y un puntero al siguiente índice.

**Eventos.**
- Cada 2 s se crea un archivo de tamaño aleatorio dentro del rango.
- Desde los 30 s, cada 5 s se elimina un archivo al azar y se accede a una posición aleatoria de otro.
- Cada 1 s se registra la fragmentación externa.

**Acceso.** El bloque lógico es `posición / bytes_de_datos_por_bloque`. Para encontrar el bloque físico:
- **Contigua:** `inicio + bloque lógico`, con 1 acceso.
- **Enlazada:** se recorre la cadena de punteros, con `bloque lógico + 1` accesos.
- **Indexada:** se leen los bloques índice necesarios y luego el bloque de datos.

**Fragmentación externa.** Se calcula como `1 − mayor hueco libre / bloques libres`. Solo en la contigua impide asignar un archivo.

**Término.** La simulación termina cuando un archivo no cabe. En la contigua puede ser porque falta espacio o por fragmentación externa; en los otros dos métodos, solo por falta de espacio. Se muestran estas estadísticas:
- uso del disco;
- bloques índice y bytes usados en punteros;
- archivos creados, eliminados y en disco;
- fragmentación externa actual, promedio y máxima;
- promedio de accesos.

## Decisiones de diseño
- Hay un solo bucle que avanza de a 1 segundo y ejecuta todos los eventos. Así no hay hilos compitiendo ni necesidad de mutex.
- El tamaño de bloque debe dividir al disco, para que no queden bloques incompletos.
- En la enlazada y la indexada se usan los primeros bloques libres. Después de las eliminaciones, los archivos nuevos quedan dispersos por el disco.
