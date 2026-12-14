// ARCHIVO GENERADO por generar_mapa.py - no editar a mano.
// Tablero estandar 3-4-5-4-3: 19 casillas, 54 vertices, 72 aristas.
#ifndef MAPA_DATOS_H
#define MAPA_DATOS_H
#include <stdint.h>
#include <avr/pgmspace.h>

#define NUM_CASILLAS 19
#define NUM_VERTICES 54
#define NUM_ARISTAS  72

// Los 6 vertices de cada casilla (sentido antihorario desde los 30 grados)
const uint8_t CASILLA_VERTICES[NUM_CASILLAS][6] PROGMEM = {
    {4, 0, 3, 7, 12, 8},  // casilla 0
    {5, 1, 4, 8, 13, 9},  // casilla 1
    {6, 2, 5, 9, 14, 10},  // casilla 2
    {12, 7, 11, 16, 22, 17},  // casilla 3
    {13, 8, 12, 17, 23, 18},  // casilla 4
    {14, 9, 13, 18, 24, 19},  // casilla 5
    {15, 10, 14, 19, 25, 20},  // casilla 6
    {22, 16, 21, 27, 33, 28},  // casilla 7
    {23, 17, 22, 28, 34, 29},  // casilla 8
    {24, 18, 23, 29, 35, 30},  // casilla 9
    {25, 19, 24, 30, 36, 31},  // casilla 10
    {26, 20, 25, 31, 37, 32},  // casilla 11
    {34, 28, 33, 38, 43, 39},  // casilla 12
    {35, 29, 34, 39, 44, 40},  // casilla 13
    {36, 30, 35, 40, 45, 41},  // casilla 14
    {37, 31, 36, 41, 46, 42},  // casilla 15
    {44, 39, 43, 47, 51, 48},  // casilla 16
    {45, 40, 44, 48, 52, 49},  // casilla 17
    {46, 41, 45, 49, 53, 50},  // casilla 18
};

// Extremos de cada arista
const uint8_t ARISTA_EXTREMOS[NUM_ARISTAS][2] PROGMEM = {
    {0, 3},  // arista 0
    {0, 4},  // arista 1
    {1, 4},  // arista 2
    {1, 5},  // arista 3
    {2, 5},  // arista 4
    {2, 6},  // arista 5
    {3, 7},  // arista 6
    {4, 8},  // arista 7
    {5, 9},  // arista 8
    {6, 10},  // arista 9
    {7, 11},  // arista 10
    {7, 12},  // arista 11
    {8, 12},  // arista 12
    {8, 13},  // arista 13
    {9, 13},  // arista 14
    {9, 14},  // arista 15
    {10, 14},  // arista 16
    {10, 15},  // arista 17
    {11, 16},  // arista 18
    {12, 17},  // arista 19
    {13, 18},  // arista 20
    {14, 19},  // arista 21
    {15, 20},  // arista 22
    {16, 21},  // arista 23
    {16, 22},  // arista 24
    {17, 22},  // arista 25
    {17, 23},  // arista 26
    {18, 23},  // arista 27
    {18, 24},  // arista 28
    {19, 24},  // arista 29
    {19, 25},  // arista 30
    {20, 25},  // arista 31
    {20, 26},  // arista 32
    {21, 27},  // arista 33
    {22, 28},  // arista 34
    {23, 29},  // arista 35
    {24, 30},  // arista 36
    {25, 31},  // arista 37
    {26, 32},  // arista 38
    {27, 33},  // arista 39
    {28, 33},  // arista 40
    {28, 34},  // arista 41
    {29, 34},  // arista 42
    {29, 35},  // arista 43
    {30, 35},  // arista 44
    {30, 36},  // arista 45
    {31, 36},  // arista 46
    {31, 37},  // arista 47
    {32, 37},  // arista 48
    {33, 38},  // arista 49
    {34, 39},  // arista 50
    {35, 40},  // arista 51
    {36, 41},  // arista 52
    {37, 42},  // arista 53
    {38, 43},  // arista 54
    {39, 43},  // arista 55
    {39, 44},  // arista 56
    {40, 44},  // arista 57
    {40, 45},  // arista 58
    {41, 45},  // arista 59
    {41, 46},  // arista 60
    {42, 46},  // arista 61
    {43, 47},  // arista 62
    {44, 48},  // arista 63
    {45, 49},  // arista 64
    {46, 50},  // arista 65
    {47, 51},  // arista 66
    {48, 51},  // arista 67
    {48, 52},  // arista 68
    {49, 52},  // arista 69
    {49, 53},  // arista 70
    {50, 53},  // arista 71
};

// Vecinos de cada vertice (255 = no existe), ordenados por angulo
const uint8_t VERTICE_VECINOS[NUM_VERTICES][3] PROGMEM = {
    {3, 4, 255},  // vertice 0
    {4, 5, 255},  // vertice 1
    {5, 6, 255},  // vertice 2
    {0, 7, 255},  // vertice 3
    {1, 0, 8},  // vertice 4
    {2, 1, 9},  // vertice 5
    {2, 10, 255},  // vertice 6
    {3, 11, 12},  // vertice 7
    {4, 12, 13},  // vertice 8
    {5, 13, 14},  // vertice 9
    {6, 14, 15},  // vertice 10
    {7, 16, 255},  // vertice 11
    {8, 7, 17},  // vertice 12
    {9, 8, 18},  // vertice 13
    {10, 9, 19},  // vertice 14
    {10, 20, 255},  // vertice 15
    {11, 21, 22},  // vertice 16
    {12, 22, 23},  // vertice 17
    {13, 23, 24},  // vertice 18
    {14, 24, 25},  // vertice 19
    {15, 25, 26},  // vertice 20
    {16, 27, 255},  // vertice 21
    {17, 16, 28},  // vertice 22
    {18, 17, 29},  // vertice 23
    {19, 18, 30},  // vertice 24
    {20, 19, 31},  // vertice 25
    {20, 32, 255},  // vertice 26
    {21, 33, 255},  // vertice 27
    {22, 33, 34},  // vertice 28
    {23, 34, 35},  // vertice 29
    {24, 35, 36},  // vertice 30
    {25, 36, 37},  // vertice 31
    {26, 37, 255},  // vertice 32
    {28, 27, 38},  // vertice 33
    {29, 28, 39},  // vertice 34
    {30, 29, 40},  // vertice 35
    {31, 30, 41},  // vertice 36
    {32, 31, 42},  // vertice 37
    {33, 43, 255},  // vertice 38
    {34, 43, 44},  // vertice 39
    {35, 44, 45},  // vertice 40
    {36, 45, 46},  // vertice 41
    {37, 46, 255},  // vertice 42
    {39, 38, 47},  // vertice 43
    {40, 39, 48},  // vertice 44
    {41, 40, 49},  // vertice 45
    {42, 41, 50},  // vertice 46
    {43, 51, 255},  // vertice 47
    {44, 51, 52},  // vertice 48
    {45, 52, 53},  // vertice 49
    {46, 53, 255},  // vertice 50
    {48, 47, 255},  // vertice 51
    {49, 48, 255},  // vertice 52
    {50, 49, 255},  // vertice 53
};

// Angulo (grados) hacia cada vecino, para la navegacion con joystick
const int16_t VERTICE_ANGULOS[NUM_VERTICES][3] PROGMEM = {
    {210, 330, 0},  // vertice 0
    {210, 330, 0},  // vertice 1
    {210, 330, 0},  // vertice 2
    {30, 270, 0},  // vertice 3
    {30, 150, 270},  // vertice 4
    {30, 150, 270},  // vertice 5
    {150, 270, 0},  // vertice 6
    {90, 210, 330},  // vertice 7
    {90, 210, 330},  // vertice 8
    {90, 210, 330},  // vertice 9
    {90, 210, 330},  // vertice 10
    {30, 270, 0},  // vertice 11
    {30, 150, 270},  // vertice 12
    {30, 150, 270},  // vertice 13
    {30, 150, 270},  // vertice 14
    {150, 270, 0},  // vertice 15
    {90, 210, 330},  // vertice 16
    {90, 210, 330},  // vertice 17
    {90, 210, 330},  // vertice 18
    {90, 210, 330},  // vertice 19
    {90, 210, 330},  // vertice 20
    {30, 270, 0},  // vertice 21
    {30, 150, 270},  // vertice 22
    {30, 150, 270},  // vertice 23
    {30, 150, 270},  // vertice 24
    {30, 150, 270},  // vertice 25
    {150, 270, 0},  // vertice 26
    {90, 330, 0},  // vertice 27
    {90, 210, 330},  // vertice 28
    {90, 210, 330},  // vertice 29
    {90, 210, 330},  // vertice 30
    {90, 210, 330},  // vertice 31
    {90, 210, 0},  // vertice 32
    {30, 150, 270},  // vertice 33
    {30, 150, 270},  // vertice 34
    {30, 150, 270},  // vertice 35
    {30, 150, 270},  // vertice 36
    {30, 150, 270},  // vertice 37
    {90, 330, 0},  // vertice 38
    {90, 210, 330},  // vertice 39
    {90, 210, 330},  // vertice 40
    {90, 210, 330},  // vertice 41
    {90, 210, 0},  // vertice 42
    {30, 150, 270},  // vertice 43
    {30, 150, 270},  // vertice 44
    {30, 150, 270},  // vertice 45
    {30, 150, 270},  // vertice 46
    {90, 330, 0},  // vertice 47
    {90, 210, 330},  // vertice 48
    {90, 210, 330},  // vertice 49
    {90, 210, 0},  // vertice 50
    {30, 150, 0},  // vertice 51
    {30, 150, 0},  // vertice 52
    {30, 150, 0},  // vertice 53
};

// Arista que une el vertice con cada vecino (255 = no existe)
const uint8_t VERTICE_ARISTAS[NUM_VERTICES][3] PROGMEM = {
    {0, 1, 255},  // vertice 0
    {2, 3, 255},  // vertice 1
    {4, 5, 255},  // vertice 2
    {0, 6, 255},  // vertice 3
    {2, 1, 7},  // vertice 4
    {4, 3, 8},  // vertice 5
    {5, 9, 255},  // vertice 6
    {6, 10, 11},  // vertice 7
    {7, 12, 13},  // vertice 8
    {8, 14, 15},  // vertice 9
    {9, 16, 17},  // vertice 10
    {10, 18, 255},  // vertice 11
    {12, 11, 19},  // vertice 12
    {14, 13, 20},  // vertice 13
    {16, 15, 21},  // vertice 14
    {17, 22, 255},  // vertice 15
    {18, 23, 24},  // vertice 16
    {19, 25, 26},  // vertice 17
    {20, 27, 28},  // vertice 18
    {21, 29, 30},  // vertice 19
    {22, 31, 32},  // vertice 20
    {23, 33, 255},  // vertice 21
    {25, 24, 34},  // vertice 22
    {27, 26, 35},  // vertice 23
    {29, 28, 36},  // vertice 24
    {31, 30, 37},  // vertice 25
    {32, 38, 255},  // vertice 26
    {33, 39, 255},  // vertice 27
    {34, 40, 41},  // vertice 28
    {35, 42, 43},  // vertice 29
    {36, 44, 45},  // vertice 30
    {37, 46, 47},  // vertice 31
    {38, 48, 255},  // vertice 32
    {40, 39, 49},  // vertice 33
    {42, 41, 50},  // vertice 34
    {44, 43, 51},  // vertice 35
    {46, 45, 52},  // vertice 36
    {48, 47, 53},  // vertice 37
    {49, 54, 255},  // vertice 38
    {50, 55, 56},  // vertice 39
    {51, 57, 58},  // vertice 40
    {52, 59, 60},  // vertice 41
    {53, 61, 255},  // vertice 42
    {55, 54, 62},  // vertice 43
    {57, 56, 63},  // vertice 44
    {59, 58, 64},  // vertice 45
    {61, 60, 65},  // vertice 46
    {62, 66, 255},  // vertice 47
    {63, 67, 68},  // vertice 48
    {64, 69, 70},  // vertice 49
    {65, 71, 255},  // vertice 50
    {67, 66, 255},  // vertice 51
    {69, 68, 255},  // vertice 52
    {71, 70, 255},  // vertice 53
};

// Centro de cada arista (x, y) en decimas de lado de hexagono; Y hacia arriba.
// Lo usa la navegacion de puentes con el joystick para saber hacia donde queda cada puente.
const int8_t ARISTA_CENTRO[NUM_ARISTAS][2] PROGMEM = {
    {-22, 8},  // arista 0
    {-13, 8},  // arista 1
    {-4, 8},  // arista 2
    {4, 8},  // arista 3
    {13, 8},  // arista 4
    {22, 8},  // arista 5
    {-26, 0},  // arista 6
    {-9, 0},  // arista 7
    {9, 0},  // arista 8
    {26, 0},  // arista 9
    {-30, -8},  // arista 10
    {-22, -8},  // arista 11
    {-13, -8},  // arista 12
    {-4, -8},  // arista 13
    {4, -8},  // arista 14
    {13, -8},  // arista 15
    {22, -8},  // arista 16
    {30, -8},  // arista 17
    {-35, -15},  // arista 18
    {-17, -15},  // arista 19
    {0, -15},  // arista 20
    {17, -15},  // arista 21
    {35, -15},  // arista 22
    {-39, -22},  // arista 23
    {-30, -22},  // arista 24
    {-22, -22},  // arista 25
    {-13, -22},  // arista 26
    {-4, -22},  // arista 27
    {4, -22},  // arista 28
    {13, -22},  // arista 29
    {22, -22},  // arista 30
    {30, -22},  // arista 31
    {39, -22},  // arista 32
    {-43, -30},  // arista 33
    {-26, -30},  // arista 34
    {-9, -30},  // arista 35
    {9, -30},  // arista 36
    {26, -30},  // arista 37
    {43, -30},  // arista 38
    {-39, -38},  // arista 39
    {-30, -38},  // arista 40
    {-22, -38},  // arista 41
    {-13, -38},  // arista 42
    {-4, -38},  // arista 43
    {4, -38},  // arista 44
    {13, -38},  // arista 45
    {22, -38},  // arista 46
    {30, -38},  // arista 47
    {39, -38},  // arista 48
    {-35, -45},  // arista 49
    {-17, -45},  // arista 50
    {0, -45},  // arista 51
    {17, -45},  // arista 52
    {35, -45},  // arista 53
    {-30, -52},  // arista 54
    {-22, -52},  // arista 55
    {-13, -52},  // arista 56
    {-4, -52},  // arista 57
    {4, -52},  // arista 58
    {13, -52},  // arista 59
    {22, -52},  // arista 60
    {30, -52},  // arista 61
    {-26, -60},  // arista 62
    {-9, -60},  // arista 63
    {9, -60},  // arista 64
    {26, -60},  // arista 65
    {-22, -68},  // arista 66
    {-13, -68},  // arista 67
    {-4, -68},  // arista 68
    {4, -68},  // arista 69
    {13, -68},  // arista 70
    {22, -68},  // arista 71
};

// Casilla vecina en cada direccion k (angulo 60*k grados: 0=derecha, 1=arriba-derecha,
// 2=arriba-izquierda, 3=izquierda, 4=abajo-izquierda, 5=abajo-derecha). 255 = borde
const uint8_t CASILLA_VECINOS[NUM_CASILLAS][6] PROGMEM = {
    {1, 255, 255, 255, 3, 4},  // casilla 0
    {2, 255, 255, 0, 4, 5},  // casilla 1
    {255, 255, 255, 1, 5, 6},  // casilla 2
    {4, 0, 255, 255, 7, 8},  // casilla 3
    {5, 1, 0, 3, 8, 9},  // casilla 4
    {6, 2, 1, 4, 9, 10},  // casilla 5
    {255, 255, 2, 5, 10, 11},  // casilla 6
    {8, 3, 255, 255, 255, 12},  // casilla 7
    {9, 4, 3, 7, 12, 13},  // casilla 8
    {10, 5, 4, 8, 13, 14},  // casilla 9
    {11, 6, 5, 9, 14, 15},  // casilla 10
    {255, 255, 6, 10, 15, 255},  // casilla 11
    {13, 8, 7, 255, 255, 16},  // casilla 12
    {14, 9, 8, 12, 16, 17},  // casilla 13
    {15, 10, 9, 13, 17, 18},  // casilla 14
    {255, 11, 10, 14, 18, 255},  // casilla 15
    {17, 13, 12, 255, 255, 255},  // casilla 16
    {18, 14, 13, 16, 255, 255},  // casilla 17
    {255, 15, 14, 17, 255, 255},  // casilla 18
};

// Espiral de las fichas: no se guardan las 12 posibles, generarTablero() la recorre con
// estas constantes y CASILLA_VECINOS. Sentido horario.
#define CASILLA_ANILLO_EXT_INICIO  0   // esquina desde donde se cuentan las 12 posiciones de inicio
#define CASILLA_ANILLO_INT_INICIO  4   // casilla interior vecina de la esquina anterior
#define CASILLA_CENTRO             9
// Direccion (k de CASILLA_VECINOS) de cada paso al recorrer cada anillo
const uint8_t PASOS_ANILLO_EXT[12] PROGMEM = {0, 0, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1};
const uint8_t PASOS_ANILLO_INT[6]  PROGMEM = {0, 5, 4, 3, 2, 1};

// Puertos: arista de la costa donde esta cada uno (sus 2 vertices dan acceso al puerto).
// Recorrido horario desde arriba a la izquierda. El tipo de cada uno esta en puertos.h.
#define NUM_PUERTOS 9
const uint8_t PUERTO_ARISTA[NUM_PUERTOS] PROGMEM = {0, 3, 9, 38, 61, 70, 66, 49, 23};

// Fichas de numero, de la A a la R
const uint8_t FICHAS_NUMEROS[18] PROGMEM = {5, 2, 6, 3, 8, 10, 9, 12, 11, 4, 8, 10, 9, 4, 5, 6, 3, 11};

#endif
