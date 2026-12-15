#ifndef LEDS_H
#define LEDS_H

// ============================================================================
// LEDS - dos tiras NeoPixel:
//   * CASILLAS: muestra el recurso de cada casilla con un color (11 LEDs por casilla,
//               una de 10; ver LEDS_DEL_GRUPO).
//   * PUENTES:  un LED por arista; se enciende con el color del jugador que construyo ahi.
// Requiere la libreria "Adafruit NeoPixel" (ver platformio.ini).
// ============================================================================
#include <Adafruit_NeoPixel.h>
#include "mapa.h"
#include "jugador.h"

// --- Tira de las casillas ---------------------------------------------------
// Una sola tira que pasa por las 19 casillas. Cada casilla es un "grupo" de LEDs seguidos;
// el grupo 0 es el primero de la tira, el 1 el siguiente, etc. (que casilla es cada grupo
// lo dice GRUPO_DE_CASILLA, mas abajo).
#define PIN_LEDS       13
#define ORDEN_CASILLAS NEO_GRB

// Cantidad de LEDs de cada grupo, EN EL ORDEN DE LA TIRA (grupo 0, 1, 2, ...).
// Casi todos tienen 11; el 7mo y el 12vo grupo de la tira (indices 6 y 11) tienen 10.
// Si cambias algun numero, actualiza NUM_LEDS (la suma).
const uint8_t LEDS_DEL_GRUPO[NUM_CASILLAS] PROGMEM = {
//  1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19   (grupo en la tira)
   11, 11, 11, 11, 11, 11, 10, 11, 11, 11, 11, 10, 11, 11, 11, 11, 11, 11, 11
};
#define NUM_LEDS       207   // suma de LEDS_DEL_GRUPO

// Colores (R, G, B), los mismos de tu prueba
#define COLOR_ROCA      32, 30, 30      // mineral
#define COLOR_BOSQUE    10, 69, 0       // madera
#define COLOR_LADRILLO  195, 19, 2
#define COLOR_OVEJA     0, 255, 100
#define COLOR_TRIGO     200, 100, 0
#define COLOR_DESIERTO  10, 9, 0

// --- Tira de los puentes (caminos) -----------------------------------------
// CAMINOS_DOS_TIRAS:
//   0 = los 72 LEDs de los caminos son UNA sola tira, en PIN_LEDS_PUENTES (como en la prueba
//       del UNO, que anduvo).
//   1 = repartidos en dos tiras: los primeros LEDS_TIRA_1 en PIN_LEDS_PUENTES y el resto
//       en PIN_LEDS_PUENTES_2.
#ifndef CAMINOS_DOS_TIRAS
#define CAMINOS_DOS_TIRAS  0
#endif
#define PIN_LEDS_PUENTES   12      // tira de caminos (o la tira 1, si son dos)
#define PIN_LEDS_PUENTES_2 3       // tira 2 (solo con CAMINOS_DOS_TIRAS = 1)
#define LEDS_TIRA_1        50      // LEDs de la tira 1 (solo con CAMINOS_DOS_TIRAS = 1)
// Orden de colores de los caminos: en la prueba el rojo salia verde y el verde rojo,
// asi que esta tira es RGB (las casillas siguen GRB).
#define ORDEN_PUENTES      NEO_RGB
#define ORDEN_PUENTES_2    NEO_RGB
#define VELOCIDAD_PUENTES  NEO_KHZ800
#define LEDS_POR_PUENTE    1                                  // si usas mas de 1 por puente, cambialo
#define NUM_LEDS_PUENTES   (NUM_ARISTAS * LEDS_POR_PUENTE)    // 72 en total (las dos tiras)

// Color de cada jugador al arrancar: los mismos de la pagina web. Indice = numero de jugador.
// La pagina los puede cambiar con el mensaje "Tablero" (campo "Colores"), ver receptor.h.
//                                        R    G    B
const uint8_t COLOR_JUGADOR[MAX_JUGADORES][3] PROGMEM = {
    {  0, 255,   0},    // jugador 0: verde    (#00FF00)
    {255, 165,   0},    // jugador 1: naranja  (#FFA500)
    {255,   0,   0},    // jugador 2: rojo     (#FF0000)
    {255,   0, 255},    // jugador 3: magenta  (#FF00FF)
};

// Casilla del ladron: sus LEDs se ven con el brillo dividido por este numero
#define DIVISOR_LADRON  6

// LEDS_ANTIHORARIO: las dos tiras (casillas y caminos) arrancan donde muestra
// orden_leds_caminos.png pero recorren cada anillo en sentido ANTIHORARIO (bajando):
//   casillas: 0, 11, 10, ..., 1, despues 12, 17, 16, ..., 13 y al final el centro (18).
//   caminos:  empiezan en el agujero que en el dibujo es el 29 y bajan (29, 28, ..., 0);
//             cada anillo de adentro igual, empezando por su ultimo numero del dibujo.
//   1 = cableado antihorario (el que tenemos)   0 = cableado como orden_leds_caminos.png
#ifndef LEDS_ANTIHORARIO
#define LEDS_ANTIHORARIO  1
#endif

// Grupo de LEDs de cada casilla (indice = casilla en espiral, 0 = arriba a la izquierda,
// 18 = centro). Con el cableado antihorario el grupo 1 esta en la casilla 11 (abajo de la 0).
const uint8_t GRUPO_DE_CASILLA[NUM_CASILLAS] PROGMEM = {
#if LEDS_ANTIHORARIO
     0, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1, 12, 17, 16, 15, 14, 13, 18
#else
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18
#endif
};

// Posicion en la tira de cada camino: LED_DE_ARISTA[Id] = numero de LED (o de grupo, si
// LEDS_POR_PUENTE > 1) que esta debajo del camino con ese Id de la PAGINA (0..71).
// Recorrido de la tira (ver orden_leds_caminos.png): anillos de afuera hacia adentro, cada uno
// en sentido horario empezando por el de mas arriba a la izquierda:
//   0-29 borde de afuera, 30-41 rayos de afuera, 42-59 anillo del medio, 60-65 rayos de adentro,
//   66-71 alrededor de la casilla del centro.   255 = camino sin LED.
//   Con LEDS_ANTIHORARIO = 1 cada anillo va al reves: el LED 0 es el agujero que en el
//   dibujo es el 29 (a la izquierda de la casilla 0) y bajan en sentido antihorario.
//   El dibujo que vale es Arduino/mapa_conexiones.png. Corregido el 15/12 con prueba_orden:
//   el anillo del medio (42-59) arranca entre la casilla 0 y la 12, y el de alrededor del
//   centro (66-71) entre la casilla 12 y la 18 (los dos, un lugar antes).
const uint8_t LED_DE_ARISTA[NUM_ARISTAS] PROGMEM = {
#if LEDS_ANTIHORARIO
    28, 41, 42, 30,  0, 29, 26, 40, 58, 59, 27, 24,
    23, 39, 57, 25, 43, 44, 31,  2,  1, 65, 66, 60,
    56, 64, 71, 22, 21, 38, 55, 45, 32,  5,  4,  3,
    67, 61, 46, 70, 69, 68, 54, 53, 63, 20, 19, 18,
    37, 47, 33,  7,  6, 62, 49, 48, 52, 51, 50, 17,
    16, 36, 34, 10,  9,  8, 35, 12, 11, 15, 14, 13
#else
     1, 30, 42, 41, 29,  0,  3, 31, 44, 43,  2,  5,
     6, 32, 45,  4, 59, 58, 40, 27, 28, 60, 66, 65,
    46, 61, 67,  7,  8, 33, 47, 57, 39, 24, 25, 26,
    71, 64, 56, 68, 69, 70, 48, 49, 62,  9, 10, 11,
    34, 55, 38, 22, 23, 63, 53, 54, 50, 51, 52, 12,
    13, 35, 37, 19, 20, 21, 36, 17, 18, 14, 15, 16
#endif
};

void inicializarLeds();            // llamar una vez en setup(): arranca las dos tiras apagadas
void mostrarTablero();             // pinta los LEDs de las 19 casillas segun su recurso
// Igual, pero deja APAGADAS las casillas con ese numero (menos la del ladron, que no produce).
// numero = 0: ninguna. Se usa para que titilen las casillas del numero que salio en los dados.
void mostrarTableroSin(uint8_t numero);

// Para la animacion de cuando se genera el tablero (receptor.cpp):
void     apagarCasillas();                          // borra el buffer de la tira de casillas
void     pintarCasillaColor(uint8_t c, uint32_t color); // una casilla entera de un color (en el buffer)
void     mostrarCasillas();                         // manda el buffer a la tira
uint32_t colorAlAzar();                             // color saturado al azar
void mostrarPuente(uint8_t arista);// enciende (o apaga, si esta libre) el LED de ese puente
void mostrarPuentes();             // repinta todos los puentes segun aristas[]

// Para la navegacion (cursor y opciones): cambian el buffer SIN mandarlo a la tira;
// despues de tocar varios, un solo refrescarPuentes().
void pintarPuenteRGB(uint8_t arista, uint8_t r, uint8_t g, uint8_t b);
void restaurarPuente(uint8_t arista);   // vuelve al color normal (dueno o apagado)
void refrescarPuentes();                // manda el buffer a la tira

// Cambia el color de un jugador (para los puentes que se pinten despues)
void setColorJugador(int8_t jugador, uint8_t r, uint8_t g, uint8_t b);

// Las casillas titilan 3 veces con el color del ganador y despues vuelven a la normalidad
void festejarGanador(int8_t jugador);

#endif
