# Tarea 3: Simulador de Asignación de Archivos en Disco - Sistemas Operativos

## Integrante

* Nahuel Sánchez (Sección 04, Victor Reyes)

## Uso de IA

Por falta de tiempo (semana de solemnes), usé Inteligencia Artificial para estructurar el código. Conozco los contenidos que se aplican (asignación contigua, enlazada e indexada, punteros, bloques índice y fragmentación), comprendo cómo funciona el programa y puedo explicar cada parte.

## Compilación y Ejecución

El programa está escrito en C++17. Se compila con:

```
g++ -Wall -Wextra -std=c++17 -o simulador simulador.cpp -lpthread
```

Se ejecuta con `./simulador`. El programa pide el tamaño del disco (MB), el tamaño de bloque (KB), el mecanismo (1 contigua, 2 enlazada, 3 indexada) y el rango de tamaños de archivo (KB). Si un valor es inválido, avisa y lo vuelve a pedir. Con Ctrl+C la simulación termina y muestra las estadísticas.

También se pueden pasar los parámetros de una vez, por ejemplo:

```
printf "1\n4\n1\n10\n60\n" | ./simulador
```

## Diseño

El disco se divide en bloques. Por cada bloque se guarda a qué archivo pertenece (o si está libre), si es de datos o índice, y un puntero al siguiente. Cada archivo guarda la lista de sus bloques, así que siempre se sabe dónde está.

En la contigua, el archivo se ubica en el primer hueco donde caben todos sus bloques seguidos. En la enlazada se usa cualquier bloque libre y cada bloque reserva 4 bytes para el puntero al siguiente. En la indexada, un bloque índice guarda los punteros a los datos; si no alcanzan, se encadenan más bloques índice.

Un solo bucle avanza de a un segundo: cada 2 segundos crea un archivo de tamaño aleatorio, y desde los 30 segundos, cada 5, elimina un archivo y accede a una posición aleatoria de otro. Cada acceso muestra el bloque físico y cuántos accesos costó: 1 en la contigua, recorrer la cadena en la enlazada, y leer el índice más el dato en la indexada. La fragmentación externa se calcula como 1 − (mayor hueco libre / bloques libres).

La simulación termina cuando un archivo no cabe, ya sea por falta de espacio o, en la contigua, por fragmentación externa. Al final se muestran la utilización del disco, los archivos creados y eliminados, la fragmentación externa y el promedio de accesos. Código subido en un solo commit debido a que se realizo todo en poco tiempo.
