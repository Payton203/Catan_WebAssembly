#ifndef CABLEADO_H
#define CABLEADO_H

// ============================================================================
// CABLEADO - el UNICO archivo que hay que tocar para adaptar la lectura de
// sensores a tu montaje real: pines, polaridad y que sensor es de que vertice.
// ============================================================================
#include <Arduino.h>
#include "mapa_datos.h"      // NUM_VERTICES

// --- Tamano de la matriz ----------------------------------------------------
// Tablero completo: 7 filas x 8 columnas = 56 posiciones para 54 vertices.
// Para probar con el prototipo chico pone NUM_FILAS 2 y NUM_COLUMNAS 2.
#define NUM_FILAS      7
#define NUM_COLUMNAS   8
#define NUM_SENSORES   (NUM_FILAS * NUM_COLUMNAS)

// --- Pines del Mega ---------------------------------------------------------
// Fila f: va al Gate del 2N7000 de esa fila.   Columna c: une las salidas OUT de
// los A3144 de esa columna (se lee con pull-up interno).
const uint8_t PINES_FILAS[7]    = {22, 23, 24, 25, 26, 27, 28};
const uint8_t PINES_COLUMNAS[8] = {30, 31, 32, 33, 34, 35, 36, 37};

// --- Polaridad --------------------------------------------------------------
#define FILA_ACTIVA      HIGH   // 2N7000 (conmuta el GND): HIGH enciende la fila.
#define FILA_INACTIVA    LOW    //   Si usas BS250 (conmuta el +5V), invertilos.
#define NIVEL_PIEZA      LOW    // el A3144 tira la columna a LOW cuando detecta el iman

// --- Tiempos ----------------------------------------------------------------
#define ARRANQUE_FILA_US  100   // espera tras encender una fila, antes de leer
#define CICLOS_DEBOUNCE   3     // escaneos seguidos que tiene que durar un cambio

// --- Que sensor corresponde a cada vertice ----------------------------------
// Numero de sensor = fila * NUM_COLUMNAS + columna  (0..NUM_SENSORES-1).
// SENSOR_DE_VERTICE[v] = sensor que esta debajo del vertice v. Por ahora es la
// identidad (vertice v <-> sensor v); cambiala segun como cablees el tablero.
// No puede haber dos vertices con el mismo sensor (inicializarSensores() lo avisa).
// Un valor >= NUM_SENSORES significa "este vertice no tiene sensor" (util con 2x2).
const uint8_t SENSOR_DE_VERTICE[NUM_VERTICES] PROGMEM = {
     0,  1,  2,  3,  4,  5,  6,  7,   // vertices 0..7
     8,  9, 10, 11, 12, 13, 14, 15,   // vertices 8..15
    16, 17, 18, 19, 20, 21, 22, 23,   // vertices 16..23
    24, 25, 26, 27, 28, 29, 30, 31,   // vertices 24..31
    32, 33, 34, 35, 36, 37, 38, 39,   // vertices 32..39
    40, 41, 42, 43, 44, 45, 46, 47,   // vertices 40..47
    48, 49, 50, 51, 52, 53            // vertices 48..53
};

static_assert(NUM_FILAS <= 7 && NUM_COLUMNAS <= 8, "ampliar PINES_FILAS / PINES_COLUMNAS");

#endif
