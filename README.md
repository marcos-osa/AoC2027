# Advent of Code 2026 — PRA

Soluciones AoC 2026

**Grupo / integrantes:** Marcos Osa Escribano, José Nicolás Castaño

| Día | Técnica principal |
|---|---|
| 1 | Divide y vencerás |
| 5 | Tabla hash |
| 7 | Grafos |
| 12 | Programación dinámica |

### Día 1 — Dusty Shed
Hay que encontrar los tres IDs más repetidos de una lista y multiplicarlos.

Divide y vencerás, adaptando QuickSort. La partición separa los menores, los iguales y los mayores que el pivote, así que el tamaño del bloque central es directamente la frecuencia de ese ID. No llegamos a ordenar la lista: descartamos los bloques demasiado pequeños para superar al tercer ID más repetido. Coste esperado O(n log d), con d IDs distintos.

### Día 5 — Rhythmic Factory
Hay que sumar todos los números distintos que se pueden alcanzar con como mucho 3 pulsaciones de los botones del microondas.

Tabla hash propia con los números ya vistos, para no sumar ni explorar dos veces el mismo: con nuestra entrada, las 819 secuencias de botones se quedan en 83 números. La tabla también guarda el orden de inserción, y eso permite explorar por niveles (una pulsación por nivel) sin una cola aparte. Los números pueden desbordarse, así que los guardamos como cadenas de dígitos.

### Día 7 — Lava Flows
Cada instrucción da la posición de un lugar: absoluta, relativa a otro o en el punto medio de otros dos. Hay que hallar las coordenadas de `SHOVEL`.

Grafo dirigido de dependencias. Primero buscamos de qué lugares depende `SHOVEL` (158 de 920) y después los resolvemos en orden topológico. La dificultad está en que un lugar puede tener varias definiciones y podría haber ciclos; por eso contamos las dependencias pendientes de cada instrucción, y no de cada lugar. Descartamos la recursión con memoria porque con ciclos el coste era exponencial. Coste O(n).

### Día 12 — Unfathomable Workshop
Cada habitación se sustituye 8 veces por una cuadrícula de habitaciones, y hay que hallar el camino más corto de izquierda a derecha en el mapa final.

Programación dinámica: el mapa tendría unas 10^25 casillas, así que solo guardamos la distancia entre las 4 puertas de cada tipo de habitación y calculamos cada nivel a partir del anterior. Las distancias del primer nivel salen de un BFS y las de los demás, de Dijkstra. La dificultad es que dos bloques vecinos se tocan por muchas puertas, no solo por la central; el programa comprueba que esas otras puertas nunca sirven de atajo.

## Nota interna

Cada día es un único fichero `.cpp` sin dependencias. Hace falta `g++` con soporte de C++17:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic dia01/dia01.cpp -o dia01/dia01
./dia01/dia01 ruta_input.txt
```

Siguiendo las [normas del AoC](https://adventofcode.com/2026/about), el repositorio **no incluye las entradas del puzzle**. Cada usuario debe descargar la suya y pasar su ruta como argumento (por defecto se lee `input.txt`).

El uso de IA está detallado en [`declaracion_uso_IA.txt`](declaracion_uso_IA.txt).
