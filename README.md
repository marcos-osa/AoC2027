# Advent of Code 2026 — PRA

Soluciones AoC 2026

**Grupo / integrantes:** Marcos Osa Escribano, José Francisco Nicolás Castaño 


### Día 1 — Dusty Shed
Hay que encontrar los tres IDs más repetidos de una lista y multiplicarlos.
Usamos una tabla hash propia para contar y MergeSort (divide y vencerás) para ordenar; descartamos ordenar la lista entera porque contar primero es O(n).

### Día 2 — Fulminating Farmland
Los waypoints repiten el ciclo `r o y g b v`. Cada instrucción lleva al robot al siguiente waypoint de ese color, y hay que sumar la distancia recorrida.
Lo tratamos como un grafo cíclico con las 36 distancias precalculadas (memoización); la dificultad fue el caso de ir al mismo color, que cuesta una vuelta completa.

### Día 3 — Foggy Forest
Hay que contar los cuadrados alineados con la cuadrícula que tienen árboles en sus cuatro esquinas.
Fuerza bruta con poda: solo partimos de casillas con árbol y cortamos en cuanto falla una esquina.

### Día 4 — Perilous Pier
Para cada código de barras (donde `?` es un comodín) hay que hallar el periodo mínimo que permite generarlo repitiendo un patrón.

Búsqueda secuencial del periodo. Probamos con búsqueda binaria y la descartamos porque la propiedad no es monótona (con `rgbrgbrgbr`, p = 3 vale pero p = 4 no).


### Día 5 — Rhythmic Factory
Hay que sumar todos los números distintos que se pueden alcanzar con como mucho 3 pulsaciones de los botones del microondas.

BFS sobre un grafo implícito con una tabla hash de visitados. La dificultad fue el desbordamiento, así que guardamos los números como cadenas de dígitos.
## Nota interna

Cada día es un único fichero `.cpp` sin dependencias. Hace falta `g++` con soporte de C++17.


Siguiendo las [normas del AoC](https://adventofcode.com/2026/about), el repositorio **no incluye las entradas del puzzle**. Cada usuario debe descargar la suya y pasar su ruta como argumento (por defecto se lee `input.txt`).
